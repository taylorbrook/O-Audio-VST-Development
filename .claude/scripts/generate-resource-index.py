#!/usr/bin/env python3
"""
Resource Index Generator

Reads YAML frontmatter from all research documents and produces
.claude/resource-index.json, the manifest used by the discovery script.

Each document is validated on its own against $defs.DocumentEntry in
.claude/resource-index.schema.json (through research_frontmatter, the same
code the validator hook uses). A failing document is skipped and named, with
its reasons, on stderr and in .claude/frontmatter-issues.txt. It never blocks
the rest of the index.

Usage:
    python3 .claude/scripts/generate-resource-index.py
"""

import json
import os
import sys
import tempfile
from datetime import date, datetime, timezone
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPT_DIR))
import research_frontmatter  # noqa: E402

# Paths
CLAUDE_DIR = SCRIPT_DIR.parent
PROJECT_ROOT = CLAUDE_DIR.parent
RESEARCH_DIR = PROJECT_ROOT / "research"
SCHEMA_PATH = CLAUDE_DIR / "resource-index.schema.json"
OUTPUT_PATH = CLAUDE_DIR / "resource-index.json"
ISSUES_PATH = CLAUDE_DIR / "frontmatter-issues.txt"


def load_schema():
    """Load the schema, or exit 1 when it or jsonschema is unavailable."""
    try:
        import jsonschema  # noqa: F401
    except ImportError:
        print("Error: jsonschema is required to validate research frontmatter "
              "against .claude/resource-index.schema.json", file=sys.stderr)
        sys.exit(1)
    try:
        return research_frontmatter.load_schema(SCHEMA_PATH)
    except (OSError, ValueError) as e:
        print(f"Error: Cannot load schema at {SCHEMA_PATH}: {e}", file=sys.stderr)
        sys.exit(1)


def read_entry(md_file, rel_path, schema):
    """Return (entry, reason). reason is None when the doc is indexable."""
    try:
        content = md_file.read_text(encoding="utf-8")
    except (OSError, UnicodeDecodeError) as e:
        return None, f"read error: {e}"

    frontmatter, reason = research_frontmatter.parse_frontmatter_text(content)
    if frontmatter is None:
        return None, reason

    entry, errors = research_frontmatter.build_entry(rel_path, frontmatter, schema)
    if errors:
        return None, "; ".join(errors)
    return entry, None


def generate_manifest():
    """Generate the resource-index.json manifest from research document frontmatter."""
    schema = load_schema()

    if not RESEARCH_DIR.is_dir():
        print(f"Error: Research directory not found at {RESEARCH_DIR}", file=sys.stderr)
        sys.exit(1)

    md_files = sorted(f for f in RESEARCH_DIR.rglob("*.md") if f.name != "README.md")

    documents = []
    skipped = []  # (rel_path, reason)

    for md_file in md_files:
        rel_path = md_file.relative_to(PROJECT_ROOT).as_posix()
        entry, reason = read_entry(md_file, rel_path, schema)
        if reason:
            skipped.append((rel_path, reason))
            print(f"Warning: skipped {rel_path}: {reason}", file=sys.stderr)
            continue
        documents.append(entry)

    # Sort by path string for deterministic output
    documents.sort(key=lambda d: d["path"])
    skipped.sort()

    manifest = {
        "$schema": "./resource-index.schema.json",
        "version": research_frontmatter.schema_version(schema),
        "generated": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "documents": documents,
    }

    # Atomic write: write to temp file then rename
    temp_path = None
    try:
        fd, temp_path = tempfile.mkstemp(
            dir=str(OUTPUT_PATH.parent), suffix='.tmp', prefix='.resource-index-'
        )
        with os.fdopen(fd, 'w', encoding='utf-8') as f:
            json.dump(manifest, f, indent=2, ensure_ascii=False)
            f.write("\n")
        os.replace(temp_path, str(OUTPUT_PATH))
    except OSError as e:
        if temp_path:
            try:
                os.unlink(temp_path)
            except OSError:
                pass
        print(f"Error: Failed to write manifest: {e}", file=sys.stderr)
        sys.exit(1)

    # Write or clean up frontmatter issues file
    today = date.today().isoformat()
    if skipped:
        with open(ISSUES_PATH, 'w', encoding='utf-8') as f:
            for rel_path, reason in skipped:
                f.write(f"[{today}] {rel_path}: {reason}\n")
    else:
        ISSUES_PATH.unlink(missing_ok=True)

    # Report
    print(f"Resource index generated: {OUTPUT_PATH.relative_to(PROJECT_ROOT)}")
    print(f"  Documents indexed: {len(documents)}")
    print(f"  Files skipped (invalid frontmatter): {len(skipped)}")

    return manifest


if __name__ == "__main__":
    generate_manifest()
