#!/usr/bin/env python3
"""
Resource Index Generator

Reads YAML frontmatter from all research documents and produces
.claude/resource-index.json, the manifest used by the discovery script.

Each document is validated on its own against $defs.DocumentEntry in
.claude/resource-index.schema.json (through research_frontmatter, the same
code the validator hook uses). A failing document is skipped and named, with
its reasons, on stderr and in .claude/frontmatter-issues.txt. It never blocks
the rest of the index: an unexpected per-doc exception is reported the same
way, as 'unexpected error: <ExceptionType>: <message>'. A failure that is not
a property of one doc (PyYAML missing, a schema that fails the metaschema
check, or a subschema the pre-flight probe cannot pass, such as a dangling
'#/$defs/...' reference) stops the run in the pre-flight with exit 1 before any
doc is read, so the existing index is kept and the regen hook reports it. The
probe (PREFLIGHT_PROBE) carries a valid value for every DocumentEntry property,
so the pre-flight walks every DocumentEntry subschema, $ref targets included. If no doc is indexed
and at least one was skipped with 'unexpected error:', the generator exits 1
and leaves the index and the issues file as they were; a run where every skip
is a per-doc defect still writes its (possibly empty) index with exit 0.

A no-op regeneration rewrites nothing: when the documents are unchanged the
index (and its `generated` timestamp) and the issues file stay byte-identical.

Usage:
    python3 .claude/scripts/generate-resource-index.py [--root DIR]

    --root DIR   read DIR/research, write DIR/.claude/resource-index.json and
                 DIR/.claude/frontmatter-issues.txt (default: this repo).
                 The schema always comes from this script's own .claude/.
"""

import argparse
import json
import os
import re
import sys
import tempfile
from datetime import date, datetime, timezone
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPT_DIR))
import research_frontmatter  # noqa: E402

# The schema is always this checkout's, whatever --root points at.
SCHEMA_PATH = SCRIPT_DIR.parent / "resource-index.schema.json"
SCHEMA_REF = "./resource-index.schema.json"
ISSUES_DATE_PREFIX = re.compile(r"^\[\d{4}-\d{2}-\d{2}\] ")

# One schema-valid value per DocumentEntry property (fixtures/research/
# valid-reference.md's field set). preflight() validates it, so every
# subschema is walked once before any doc is read, $ref targets included.
PREFLIGHT_PROBE = {
    "path": "research/preflight.md",
    "title": "Pre-flight probe",
    "created": "2026-01-01",
    "last_verified": "2026-01-01",
    "juce_version": "0.0.0",
    "summary": "Pre-flight probe entry covering every DocumentEntry property.",
    "domain": "dsp",
    "type": "reference",
    "keywords": ["preflight", "probe", "schema"],
    "stages": [2],
    "agents": ["dsp"],
    "status": "current",
    "superseded_by": ["research/preflight-target.md"],
    "stale_reason": "Pre-flight probe value, never written to the index.",
    "plugins": ["O-ParametricEQ"],
    "promoted_from": "research/preflight.md@0000000",
}


def first_line(err):
    """First line of an exception's message, or 'unknown error' when it is empty."""
    return (str(err).strip().splitlines() or ["unknown error"])[0]


def preflight(schema):
    """Exit 1 before any doc is read when PyYAML is missing or the schema is unusable.

    The schema is unusable when it fails the metaschema check, or when
    PREFLIGHT_PROBE misses a DocumentEntry property or does not validate.
    Validating the full probe walks every DocumentEntry subschema, $ref targets
    included, so a reference that cannot resolve stops the run here.
    """
    try:
        import yaml  # noqa: F401
    except ImportError as err:
        print("Error: PyYAML is required to build the research index: "
              f"{type(err).__name__}: {first_line(err)}", file=sys.stderr)
        sys.exit(1)
    try:
        import jsonschema
        jsonschema.Draft202012Validator.check_schema(schema)
        properties = schema["$defs"]["DocumentEntry"]["properties"]
        missing = [name for name in properties if name not in PREFLIGHT_PROBE]
        if missing:
            raise ValueError(f"preflight probe does not cover property {missing[0]}")
        errors = research_frontmatter.entry_errors(PREFLIGHT_PROBE, schema)
        if errors:
            raise ValueError(f"preflight probe rejected: {errors[0]}")
    except Exception as err:
        print(f"Error: Cannot use schema at {SCHEMA_PATH}: "
              f"{type(err).__name__}: {first_line(err)}", file=sys.stderr)
        sys.exit(1)
    return schema


def load_schema():
    """Load the schema and run the pre-flight, or exit 1 when the schema file,
    jsonschema or PyYAML is unavailable, or the schema is unusable."""
    try:
        import jsonschema  # noqa: F401
    except ImportError:
        print("Error: jsonschema is required to validate research frontmatter "
              "against .claude/resource-index.schema.json", file=sys.stderr)
        sys.exit(1)
    try:
        schema = research_frontmatter.load_schema(SCHEMA_PATH)
    except (OSError, ValueError) as e:
        print(f"Error: Cannot load schema at {SCHEMA_PATH}: {e}", file=sys.stderr)
        sys.exit(1)
    return preflight(schema)


def read_entry(md_file, rel_path, schema):
    """Return (entry, reason). reason is None when the doc is indexable."""
    try:
        content = md_file.read_text(encoding="utf-8")
    except (OSError, UnicodeDecodeError) as e:
        return None, f"read error: {e}"

    try:
        frontmatter, reason = research_frontmatter.parse_frontmatter_text(content)
        if frontmatter is None:
            return None, reason

        entry, errors = research_frontmatter.build_entry(rel_path, frontmatter, schema)
    except Exception as e:
        first = (str(e).strip().splitlines() or ["unknown error"])[0]
        return None, f"unexpected error: {type(e).__name__}: {first}"
    if errors:
        return None, "; ".join(errors)
    return entry, None


def index_unchanged(output_path, manifest):
    """True only when the existing index has the same $schema, version and documents."""
    try:
        with open(output_path, encoding="utf-8") as f:
            existing = json.load(f)
    except (OSError, ValueError):
        return False
    if not isinstance(existing, dict):
        return False
    return all(existing.get(key) == manifest[key] for key in ("$schema", "version", "documents"))


def issues_unchanged(issues_path, lines):
    """True when the existing issues file lists the same lines, ignoring the date prefix."""
    try:
        existing = issues_path.read_text(encoding="utf-8").splitlines()
    except (OSError, UnicodeDecodeError):
        return False
    return [ISSUES_DATE_PREFIX.sub("", line, count=1) for line in existing] == lines


def write_index(output_path, manifest):
    """Atomic write: temp file in the target directory, then rename."""
    temp_path = None
    try:
        fd, temp_path = tempfile.mkstemp(
            dir=str(output_path.parent), suffix='.tmp', prefix='.resource-index-'
        )
        with os.fdopen(fd, 'w', encoding='utf-8') as f:
            json.dump(manifest, f, indent=2, ensure_ascii=False)
            f.write("\n")
        os.replace(temp_path, str(output_path))
    except OSError as e:
        if temp_path:
            try:
                os.unlink(temp_path)
            except OSError:
                pass
        print(f"Error: Failed to write manifest: {e}", file=sys.stderr)
        sys.exit(1)


def generate_manifest(root):
    """Generate <root>/.claude/resource-index.json from <root>/research frontmatter."""
    schema = load_schema()

    research_dir = root / "research"
    claude_dir = root / ".claude"
    output_path = claude_dir / "resource-index.json"
    issues_path = claude_dir / "frontmatter-issues.txt"

    if not research_dir.is_dir():
        print(f"Error: Research directory not found at {research_dir}", file=sys.stderr)
        sys.exit(1)
    claude_dir.mkdir(parents=True, exist_ok=True)

    md_files = sorted(f for f in research_dir.rglob("*.md") if f.name != "README.md")

    documents = []
    skipped = []  # (rel_path, reason)

    for md_file in md_files:
        rel_path = md_file.relative_to(root).as_posix()
        entry, reason = read_entry(md_file, rel_path, schema)
        if reason:
            skipped.append((rel_path, reason))
            print(f"Warning: skipped {rel_path}: {reason}", file=sys.stderr)
            continue
        documents.append(entry)

    # A failure that hits every doc must not replace a good index with an empty
    # one. Per-doc defects alone still write an empty index (impossible-date-only root).
    unexpected = [path for path, why in skipped if why.startswith("unexpected error:")]
    if not documents and unexpected:
        print(f"Error: no doc indexed and {len(unexpected)} of {len(md_files)} skipped "
              "with an unexpected error; index not written", file=sys.stderr)
        sys.exit(1)

    # Sort by path string for deterministic output
    documents.sort(key=lambda d: d["path"])
    skipped.sort()

    manifest = {
        "$schema": SCHEMA_REF,
        "version": research_frontmatter.schema_version(schema),
        "generated": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "documents": documents,
    }

    if index_unchanged(output_path, manifest):
        print(f"Resource index unchanged: {output_path}")
    else:
        write_index(output_path, manifest)
        print(f"Resource index generated: {output_path}")

    # Write, keep or clean up the frontmatter issues file
    lines = [f"{rel_path}: {reason}" for rel_path, reason in skipped]
    if not skipped:
        issues_path.unlink(missing_ok=True)
    elif not issues_unchanged(issues_path, lines):
        today = date.today().isoformat()
        with open(issues_path, 'w', encoding='utf-8') as f:
            for line in lines:
                f.write(f"[{today}] {line}\n")

    # Report
    print(f"  Documents indexed: {len(documents)}")
    print(f"  Files skipped: {len(skipped)}")

    return manifest


def parse_args(argv=None):
    parser = argparse.ArgumentParser(description="Generate the research resource index.")
    parser.add_argument(
        "--root",
        type=Path,
        default=research_frontmatter.PROJECT_ROOT,
        help="Project root holding research/ and .claude/ (default: this repo)",
    )
    return parser.parse_args(argv)


if __name__ == "__main__":
    args = parse_args()
    generate_manifest(args.root.resolve())
