#!/usr/bin/env python3
"""
Resource Discovery Script

Queries the resource-index.json manifest and returns ranked relevant resources
based on pipeline stage, agent role, and optional keyword matching.

Docs whose status is needs-fix or superseded are excluded before scoring
(Phase 26 D-03). A doc with no status counts as current (D-02).

Failures are loud but non-fatal (D-12): a missing, unparseable or
wrong-version manifest prints "Error: Resource discovery failed: ..." on
stderr and yields no results; an index entry that fails the DocumentEntry
schema prints "Warning: Resource discovery failed for index entry ..." and is
skipped. The CLI still exits 0.

Usage:
    # As a library
    from discover_resources import discover
    results = discover(stage=2, agent_role="dsp", keywords=["fft", "spectral"])

    # CLI for testing
    python3 .claude/scripts/discover-resources.py --stage 2 --role dsp --keywords fft spectral
    python3 .claude/scripts/discover-resources.py --stage 2 --role dsp --manifest /tmp/x/.claude/resource-index.json
"""

import argparse
import json
import sys
from datetime import date
from pathlib import Path

try:
    import jsonschema  # noqa: F401  (presence check; validation runs in research_frontmatter)
    HAS_JSONSCHEMA = True
except ImportError:
    HAS_JSONSCHEMA = False

# Paths
SCRIPT_DIR = Path(__file__).parent
CLAUDE_DIR = SCRIPT_DIR.parent
PROJECT_ROOT = CLAUDE_DIR.parent
MANIFEST_PATH = CLAUDE_DIR / "resource-index.json"
SCHEMA_PATH = CLAUDE_DIR / "resource-index.schema.json"

if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))
import research_frontmatter  # noqa: E402

# Agent name-to-role mapping
AGENT_ROLE_MAP = {
    "dsp-agent": "dsp",
    "gui-agent": "ui",
    "ui-design-agent": "ui",
    "ui-finalization-agent": "ui",
    "foundation-shell-agent": "build",
    "research-planning-agent": "research",
    "polish-agent": "dsp",
    "validation-agent": "build",
    "troubleshoot-agent": "dsp",
}

# Valid roles (for pass-through)
VALID_ROLES = {"dsp", "ui", "build", "research"}

# Scoring weights
WEIGHT_STAGE = 0.4
WEIGHT_ROLE = 0.35
WEIGHT_KEYWORD = 0.25
KEYWORD_NORM_DIVISOR = 3.0
WEIGHT_PLUGIN = 0.3

# Status handling (D-02 .. D-05)
STATUS_EXCLUDE = frozenset({"needs-fix", "superseded"})
STATUS_DEMOTE = frozenset({"stale", "historical", "snapshot", "plan-unbuilt"})
STATUS_DEMOTE_FACTOR = 0.5

# Tier thresholds
TIER_PRIMARY = 0.75


def resolve_role(agent_name_or_role):
    """Resolve an agent name to its role, or return the input if already a valid role.

    Examples:
        resolve_role("dsp-agent") -> "dsp"
        resolve_role("dsp") -> "dsp"
        resolve_role("gui-agent") -> "ui"
    """
    if agent_name_or_role in VALID_ROLES:
        return agent_name_or_role
    return AGENT_ROLE_MAP.get(agent_name_or_role, agent_name_or_role)


def effective_status(doc):
    """Return the doc's status; a missing or empty status counts as current (D-02)."""
    return doc.get("status") or "current"


def is_excluded(doc):
    """True when the doc must never appear in discovery output (D-03)."""
    return effective_status(doc) in STATUS_EXCLUDE


def status_factor(doc):
    """Score multiplier for the doc's status (D-04, D-05).

    stale, historical, snapshot and plan-unbuilt are demoted x0.5; every other
    status, as-built-noted and an absent status included, ranks like current.
    """
    return STATUS_DEMOTE_FACTOR if effective_status(doc) in STATUS_DEMOTE else 1.0


def normalize_plugin(name):
    """Normalize a plugin name for matching: strip, lowercase, drop one leading 'o-'.

    O-ParametricEQ, o-parametriceq and ParametricEQ all normalize to 'parametriceq'.
    """
    name = str(name).strip().lower()
    if name.startswith("o-"):
        name = name[2:]
    return name


def _fail(reason, path):
    print(f"Error: Resource discovery failed: {reason} ({path})", file=sys.stderr)
    return None


def _entry_label(entry):
    if isinstance(entry, dict) and isinstance(entry.get("path"), str):
        return entry["path"]
    return "<no path>"


def load_and_validate_manifest(manifest_path=MANIFEST_PATH):
    """Load the resource index manifest and validate it against the schema.

    Returns the manifest dict (with invalid entries dropped), or None when the
    manifest cannot be used. Every failure prints a line containing
    "Resource discovery failed" to stderr; nothing is dropped silently.
    Degrades gracefully when jsonschema is not available (loads without
    per-entry validation, with a warning).
    """
    manifest_path = Path(manifest_path)
    if not manifest_path.exists():
        return _fail("manifest not found", manifest_path)

    try:
        with open(manifest_path, encoding="utf-8") as f:
            manifest = json.load(f)
    except json.JSONDecodeError as e:
        return _fail(f"manifest is not valid JSON: {e.msg} at line {e.lineno}", manifest_path)
    except OSError as e:
        return _fail(f"cannot read manifest: {e.strerror or e}", manifest_path)

    if not isinstance(manifest, dict):
        return _fail("manifest is not a JSON object", manifest_path)
    if not isinstance(manifest.get("documents"), list):
        return _fail("manifest 'documents' is not a list", manifest_path)

    kept = []
    if HAS_JSONSCHEMA:
        try:
            schema = research_frontmatter.load_schema(SCHEMA_PATH)
            expected = research_frontmatter.schema_version(schema)
        except (OSError, ValueError, KeyError, TypeError) as e:
            return _fail(f"cannot load schema: {type(e).__name__}: {e}", SCHEMA_PATH)

        version = manifest.get("version")
        if version != expected:
            print(
                f"Error: Resource discovery failed: index version {version} != schema {expected}; "
                f"regenerate with generate-resource-index.py",
                file=sys.stderr,
            )
            return None

        for entry in manifest["documents"]:
            errors = research_frontmatter.entry_errors(entry, schema, require_path=True)
            if errors:
                print(
                    f"Warning: Resource discovery failed for index entry {_entry_label(entry)}: "
                    f"{errors[0]} — entry skipped",
                    file=sys.stderr,
                )
                continue
            kept.append(entry)
    else:
        print("Warning: jsonschema not available, skipping manifest validation", file=sys.stderr)
        for entry in manifest["documents"]:
            if not isinstance(entry, dict) or not isinstance(entry.get("path"), str):
                print(
                    f"Warning: Resource discovery failed for index entry {_entry_label(entry)}: "
                    f"entry is not an object with a string path — entry skipped",
                    file=sys.stderr,
                )
                continue
            kept.append(entry)

    manifest["documents"] = kept
    return manifest


def score_document(doc, stage, agent_role, keywords, plugin_name=None):
    """Score a document against the query parameters.

    Scoring weights:
        - Stage match: 0.4 (document covers this pipeline stage)
        - Agent role match: 0.35 (document targets this agent role)
        - Keyword overlap: 0.25 (normalized by KEYWORD_NORM_DIVISOR)
        - Plugin match: +0.3 when the doc's plugins list names plugin_name (D-06)
    The sum is then multiplied by status_factor(doc) (D-04), so a score can
    exceed 1.0 (a current full match for the target plugin is 1.05).
    Ranking uses only stage, role, keyword, plugin and status (D-08).

    Optional fields default to empty, so a doc without stages, agents or
    keywords scores 0.0 instead of raising.

    Returns (score, match_reasons) tuple.
    """
    score = 0.0
    match_reasons = []

    # Stage match: 0.4 weight
    if stage in doc.get("stages", []):
        score += WEIGHT_STAGE
        match_reasons.append("stage_match")

    # Agent role match: 0.35 weight
    if agent_role in doc.get("agents", []):
        score += WEIGHT_ROLE
        match_reasons.append("role_match")

    # Keyword overlap: 0.25 weight (normalized)
    if keywords:
        doc_keywords = set(doc.get("keywords", []))
        query_keywords = set(k.lower() for k in keywords)
        overlap = doc_keywords & query_keywords
        if overlap:
            keyword_score = min(len(overlap) / KEYWORD_NORM_DIVISOR, 1.0) * WEIGHT_KEYWORD
            score += keyword_score
            for kw in sorted(overlap):
                match_reasons.append(f"keyword:{kw}")

    # Plugin boost: +0.3, applied before the status multiplier (D-06)
    if plugin_name:
        target = normalize_plugin(plugin_name)
        if target and target in {normalize_plugin(p) for p in doc.get("plugins", [])}:
            score += WEIGHT_PLUGIN
            match_reasons.append("plugin_match")

    # Status demotion: x0.5 for stale/historical/snapshot/plan-unbuilt (D-04)
    factor = status_factor(doc)
    if factor < 1.0:
        score *= factor
        match_reasons.append(f"status_demoted:{effective_status(doc)}")

    return score, match_reasons


def determine_tier(score, match_reasons):
    """Determine the result tier based on score and match dimensions.

    primary: matches BOTH stage AND agent role (score >= 0.75)
    supplementary: above threshold but doesn't match both dimensions
    """
    has_stage = "stage_match" in match_reasons
    has_role = "role_match" in match_reasons

    if has_stage and has_role and score >= TIER_PRIMARY:
        return "primary"
    return "supplementary"


def _verified_ordinal(value):
    """Return the date ordinal of an ISO last_verified value, or None when undated/unparseable."""
    if not value:
        return None
    try:
        return date.fromisoformat(str(value)).toordinal()
    except ValueError:
        return None


def result_sort_key(r):
    """D-07 sort key: relevance desc, then last_verified desc (undated after dated), then path asc."""
    ordinal = _verified_ordinal(r["last_verified"])
    return (
        -r["relevance"],
        0 if ordinal is not None else 1,
        -ordinal if ordinal is not None else 0,
        r["path"],
    )


def discover(
    stage,
    agent_role,
    keywords=None,
    plugin_name=None,
    max_results=10,
    threshold=0.3,
    manifest_path=None,
):
    """Discover relevant research resources for a given task context.

    Args:
        stage: Current pipeline stage (0-4)
        agent_role: Agent role ("dsp", "ui", "build", "research") or agent name
        keywords: Optional list of task-specific keywords
        plugin_name: Optional plugin name; docs whose plugins list names it get
            +0.3 (matching ignores case and one leading "O-")
        max_results: Maximum number of results to return (safety cap)
        threshold: Minimum relevance score to include (inclusive)
        manifest_path: Optional manifest path (default: .claude/resource-index.json)

    Returns:
        List of result dicts in D-07 order (relevance desc, last_verified desc
        with undated last, path asc), each containing:
        - path: Relative path to the research document
        - title: Document title
        - summary: Document summary ('' when absent)
        - last_verified: ISO date or ''
        - status: effective status (absent -> 'current')
        - plugins: the doc's plugins list ([] when absent)
        - created: ISO creation date ('' when absent)
        - relevance: Relevance score, rounded to 4 decimals; can exceed 1.0
          with the plugin boost
        - tier: "primary" or "supplementary"
        - match_reasons: List of match reason strings
    """
    # Resolve agent name to role
    role = resolve_role(agent_role)

    # Load and validate manifest
    manifest = load_and_validate_manifest(manifest_path or MANIFEST_PATH)
    if manifest is None:
        return []

    results = []
    for doc in manifest["documents"]:
        # D-03: excluded statuses never reach scoring or output
        if is_excluded(doc):
            continue

        score, reasons = score_document(doc, stage, role, keywords, plugin_name)
        # Round before the threshold test and the sort, so float noise
        # (0.4 + 0.35 + 0.3) can neither drop a boundary doc nor split a tie
        relevance = round(score, 4)

        # Inclusive boundary: a score equal to the threshold is kept
        if relevance < threshold:
            continue

        tier = determine_tier(relevance, reasons)

        results.append({
            "path": doc["path"],
            "title": doc.get("title", ""),
            "summary": doc.get("summary", ""),
            "last_verified": doc.get("last_verified", ""),
            "status": effective_status(doc),
            "plugins": doc.get("plugins", []),
            "created": doc.get("created", ""),
            "relevance": relevance,
            "tier": tier,
            "match_reasons": reasons,
        })

    # D-07: relevance desc, last_verified desc (undated after dated), path asc
    results.sort(key=result_sort_key)

    # Apply safety cap
    return results[:max_results]


def main():
    """CLI interface for testing discovery queries."""
    parser = argparse.ArgumentParser(
        description="Discover relevant research resources for a task context"
    )
    parser.add_argument(
        "--stage", type=int, required=True, choices=range(5),
        help="Pipeline stage (0-4)"
    )
    parser.add_argument(
        "--role", type=str, required=True,
        help="Agent role (dsp, ui, build, research) or agent name (e.g., dsp-agent)"
    )
    parser.add_argument(
        "--keywords", nargs="*", default=None,
        help="Optional task-specific keywords"
    )
    parser.add_argument(
        "--max-results", type=int, default=10,
        help="Maximum results to return (default: 10)"
    )
    parser.add_argument(
        "--threshold", type=float, default=0.3,
        help="Minimum relevance score (default: 0.3)"
    )
    parser.add_argument(
        "--plugin", type=str, default=None, metavar="NAME",
        help="Target plugin (e.g. O-ParametricEQ); docs tagged with it get +0.3"
    )
    parser.add_argument(
        "--manifest", type=str, default=None, metavar="PATH",
        help="Manifest to query (default: .claude/resource-index.json)"
    )

    args = parser.parse_args()

    results = discover(
        stage=args.stage,
        agent_role=args.role,
        keywords=args.keywords,
        plugin_name=args.plugin,
        max_results=args.max_results,
        threshold=args.threshold,
        manifest_path=args.manifest,
    )

    print(json.dumps(results, indent=2))


if __name__ == "__main__":
    main()
