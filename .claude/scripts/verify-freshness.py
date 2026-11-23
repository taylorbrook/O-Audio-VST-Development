#!/usr/bin/env python3
"""
Research Document Freshness Verification Utility

Checks and optionally updates last_verified and juce_version fields in research
document frontmatter. Supports two modes:

  --check          List stale documents (last_verified > 180 days)
  file [file ...]  Stamp specific files you actually verified

The JUCE version stamped into juce_version is the repo pin in
.github/juce-version.txt (the same file CI and scripts/check-juce-overrides.sh
read). A missing, empty or non-MAJOR.MINOR.PATCH pin is an error: nothing is
stamped. --juce-version overrides the pin for one run.

--all is disabled. It stamped every doc as verified today whether or not
anyone verified it (Z5), so it now refuses with exit 1 before touching a file.

Uses regex-based line replacement to preserve frontmatter formatting, confined
to the leading frontmatter block: a body line (a fenced YAML example, say) is
never read or rewritten, and an empty value never reaches into the next line.

Usage:
    python3 .claude/scripts/verify-freshness.py --check
    python3 .claude/scripts/verify-freshness.py research/fft-best-practices.md
"""

import argparse
import re
import sys
from datetime import date
from pathlib import Path

# Paths (follows project conventions)
SCRIPT_DIR = Path(__file__).parent
CLAUDE_DIR = SCRIPT_DIR.parent
PROJECT_ROOT = CLAUDE_DIR.parent
RESEARCH_DIR = PROJECT_ROOT / "research"

sys.path.insert(0, str(SCRIPT_DIR.resolve()))
import research_frontmatter  # noqa: E402

# Freshness thresholds
STALENESS_THRESHOLD_DAYS = 180  # the lint's age-stale threshold and the README (D-10; 27 IN-05)

# JUCE pin source (repo-relative; also used in messages)
JUCE_PIN_REL = ".github/juce-version.txt"
JUCE_PIN_PATTERN = re.compile(r"^\d+\.\d+\.\d+$")

ALL_DISABLED_MESSAGE = (
    "Error: --all is disabled: blind batch stamping marks unverified docs as "
    "verified (Z5). Stamp only docs you actually verified: "
    "verify-freshness.py research/<doc>.md"
)


def _argv_requests_all(argv):
    """True when argv spells --all (or an argparse abbreviation of it) before any bare --.

    Checked on the raw argv so that no other flag, including a bad one that
    would make argparse exit 2 first, can change the --all refusal.
    """
    for token in argv:
        if token == "--":
            return False
        if len(token) >= 3 and "--all".startswith(token):
            return True
    return False


def read_juce_pin(project_root=PROJECT_ROOT):
    """Return the JUCE version pinned in <project_root>/.github/juce-version.txt.

    The file contents are stripped of surrounding whitespace and must be a
    MAJOR.MINOR.PATCH version. A missing, unreadable, empty or malformed pin
    prints an error naming the file and exits 1.
    """
    pin_path = Path(project_root) / JUCE_PIN_REL
    try:
        pin = pin_path.read_text(encoding="utf-8").strip()
    except FileNotFoundError:
        reason = "file not found"
    except (OSError, UnicodeDecodeError) as e:
        reason = f"{type(e).__name__}: {e}"
    else:
        if not pin:
            reason = "file is empty"
        elif not JUCE_PIN_PATTERN.match(pin):
            reason = f"{pin!r} is not a MAJOR.MINOR.PATCH version"
        else:
            return pin
    print(f"Error: cannot read JUCE pin from {JUCE_PIN_REL}: {reason}", file=sys.stderr)
    sys.exit(1)


def _set_threshold(days):
    """Update the module-level staleness threshold."""
    global STALENESS_THRESHOLD_DAYS
    STALENESS_THRESHOLD_DAYS = days


def frontmatter_span(content):
    """Match of the leading frontmatter block (group 1 = its body), or None."""
    return research_frontmatter.FRONTMATTER_PATTERN.match(content)


def parse_last_verified(filepath):
    """Extract last_verified date from a markdown file's frontmatter.

    Only the leading frontmatter block is read. A missing block, a missing
    key or an empty value gives (None, None).

    Args:
        filepath: Path object to the markdown file.

    Returns:
        (date_str, date_obj) tuple. date_obj is None if unparseable.
    """
    try:
        content = filepath.read_text(encoding="utf-8")
    except (OSError, UnicodeDecodeError):
        return None, None

    span = frontmatter_span(content)
    if not span:
        return None, None
    match = re.search(r"^last_verified:[ \t]*(\S.*)$", span.group(1), re.MULTILINE)
    if not match:
        return None, None

    date_str = match.group(1).strip().strip("'\"")
    try:
        return date_str, date.fromisoformat(date_str)
    except (ValueError, TypeError):
        return date_str, None


def check_freshness(files=None):
    """Check freshness of research documents and report stale ones.

    Args:
        files: Optional list of specific file paths. If None, checks all research docs.

    Returns:
        List of (filepath, date_str, days_old) tuples for stale documents.
    """
    if files is None:
        md_files = sorted(RESEARCH_DIR.rglob("*.md"))
        md_files = [f for f in md_files if f.name != "README.md"]
    else:
        md_files = [Path(f) if Path(f).is_absolute() else PROJECT_ROOT / f for f in files]

    stale = []
    fresh = []
    unknown = []
    today = date.today()

    for filepath in md_files:
        if not filepath.exists():
            print(f"  Warning: File not found: {filepath}", file=sys.stderr)
            continue

        date_str, verified_date = parse_last_verified(filepath)
        rel_path = filepath.relative_to(PROJECT_ROOT) if filepath.is_relative_to(PROJECT_ROOT) else filepath

        if verified_date is None:
            unknown.append((str(rel_path), date_str or "missing"))
            continue

        days_old = (today - verified_date).days

        if days_old > STALENESS_THRESHOLD_DAYS:
            stale.append((str(rel_path), date_str, days_old))
        else:
            fresh.append((str(rel_path), date_str, days_old))

    # Report
    print(f"Freshness check ({today.isoformat()}, threshold: {STALENESS_THRESHOLD_DAYS} days)")
    print(f"  Total documents: {len(md_files)}")
    print(f"  Fresh: {len(fresh)}")
    print(f"  Stale: {len(stale)}")
    if unknown:
        print(f"  Unknown/missing date: {len(unknown)}")

    if stale:
        print("\nStale documents:")
        for rel_path, date_str, days_old in sorted(stale, key=lambda x: -x[2]):
            print(f"  {rel_path} (verified: {date_str}, {days_old} days ago)")

    if unknown:
        print("\nDocuments with missing/invalid last_verified:")
        for rel_path, date_str in sorted(unknown):
            print(f"  {rel_path} ({date_str})")

    return stale


def update_verified(filepath, juce_version):
    """Update last_verified and juce_version in a file's frontmatter.

    Uses regex-based line replacement to preserve formatting. Only the leading
    frontmatter block is edited; the rest of the file is spliced back unchanged.
    Each key keeps its own line: the line becomes `key: value`.

    Args:
        filepath: Path object to the markdown file.
        juce_version: JUCE version string to set.

    Returns:
        True if file was updated, False otherwise.
    """
    try:
        content = filepath.read_text(encoding="utf-8")
    except (OSError, UnicodeDecodeError) as e:
        print(f"  Warning: Could not read {filepath}: {e}", file=sys.stderr)
        return False

    span = frontmatter_span(content)
    if not span:
        return False

    today_str = date.today().isoformat()
    original = content
    fm = span.group(1)

    # Update last_verified line (frontmatter only; [ \t]* never crosses a newline)
    fm = re.sub(
        r"^last_verified:[ \t]*.*$",
        lambda _m: f"last_verified: {today_str}",
        fm,
        count=1,
        flags=re.MULTILINE,
    )

    # Update juce_version line
    fm = re.sub(
        r"^juce_version:[ \t]*.*$",
        lambda _m: f'juce_version: "{juce_version}"',
        fm,
        count=1,
        flags=re.MULTILINE,
    )

    content = content[:span.start(1)] + fm + content[span.end(1):]

    if content == original:
        return False

    try:
        filepath.write_text(content, encoding="utf-8")
    except OSError as e:
        print(f"  Warning: Could not write {filepath}: {e}", file=sys.stderr)
        return False

    return True


def batch_update(files, juce_version):
    """Update last_verified and juce_version for the given research documents.

    There is no "all docs" mode: an empty or None file list is refused, so a
    call without files can never stamp the whole corpus (Z5).

    Args:
        files: List of specific file paths the caller actually verified.
        juce_version: JUCE version string to set.

    Returns:
        Number of files updated.
    """
    if not files:
        print("Error: no files given; refusing to stamp. Name each doc you verified.",
              file=sys.stderr)
        return 0
    md_files = [Path(f) if Path(f).is_absolute() else PROJECT_ROOT / f for f in files]

    today_str = date.today().isoformat()
    updated = 0
    skipped = 0

    for filepath in md_files:
        if not filepath.exists():
            print(f"  Warning: File not found: {filepath}", file=sys.stderr)
            skipped += 1
            continue

        # Only update files that have frontmatter
        content = filepath.read_text(encoding="utf-8")
        if not content.startswith("---\n"):
            skipped += 1
            continue

        if update_verified(filepath, juce_version):
            rel_path = filepath.relative_to(PROJECT_ROOT) if filepath.is_relative_to(PROJECT_ROOT) else filepath
            print(f"  Updated: {rel_path} -> {today_str} (JUCE {juce_version})")
            updated += 1
        else:
            skipped += 1

    print(f"\nBatch update complete: {updated} updated, {skipped} skipped")
    return updated


def main():
    """CLI interface for freshness verification."""
    parser = argparse.ArgumentParser(
        description="Verify and update freshness of research document frontmatter"
    )

    parser.add_argument(
        "--check", action="store_true",
        help="List stale documents (last_verified > 180 days)"
    )
    # Kept so old callers get a clear refusal. Outside any mutually exclusive
    # group, so no flag combination turns it into an argparse usage error.
    parser.add_argument(
        "--all", action="store_true",
        help="Disabled: refuses with exit 1 (blind batch stamping, Z5)"
    )

    parser.add_argument(
        "files", nargs="*", default=[],
        help="Specific files you verified, to stamp with today's date and the JUCE pin"
    )
    parser.add_argument(
        "--juce-version", type=str, default=None,
        help=f"JUCE version to stamp (default: the pin in {JUCE_PIN_REL})"
    )
    parser.add_argument(
        "--threshold", type=int, default=STALENESS_THRESHOLD_DAYS,
        help=f"Staleness threshold in days (default: {STALENESS_THRESHOLD_DAYS})"
    )

    # Refuse --all before parsing, any other dispatch or file I/O, whatever
    # else was passed. The post-parse check is a second line of defence.
    if _argv_requests_all(sys.argv[1:]):
        print(ALL_DISABLED_MESSAGE, file=sys.stderr)
        sys.exit(1)

    args = parser.parse_args()

    if args.all:
        print(ALL_DISABLED_MESSAGE, file=sys.stderr)
        sys.exit(1)

    # Apply threshold override via module-level variable
    _set_threshold(args.threshold)

    if args.check:
        print(f"JUCE pin: {read_juce_pin()} ({JUCE_PIN_REL})")
        stale = check_freshness()
        sys.exit(1 if stale else 0)
    elif args.files:
        juce_version = args.juce_version or read_juce_pin()
        batch_update(files=args.files, juce_version=juce_version)
    else:
        parser.print_help()
        sys.exit(1)


if __name__ == "__main__":
    main()
