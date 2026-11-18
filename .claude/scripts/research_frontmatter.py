#!/usr/bin/env python3
"""
Shared research-frontmatter contract.

`.claude/resource-index.schema.json` ($defs.DocumentEntry) is the only
frontmatter contract. The validator hook and the index generator both go
through this module, so they cannot disagree about fields, enums, limits or
required keys.

Top-level imports are stdlib only. PyYAML is imported inside
parse_frontmatter_text() and jsonschema inside entry_errors(), so a caller
that only needs is_research_doc_path() (the hook path guard) pays nothing.
"""

import copy
import json
import re
from datetime import date
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parents[2]
SCHEMA_PATH = PROJECT_ROOT / ".claude" / "resource-index.schema.json"

FRONTMATTER_PATTERN = re.compile(r"^---\n(.*?)\n---", re.DOTALL)
_QUOTED_PROPERTY = re.compile(r"^'([^']+)'")
_MESSAGE_LIMIT = 160


def load_schema(path=SCHEMA_PATH):
    """Load the resource-index schema. Raises on a missing or invalid file."""
    with open(path, encoding="utf-8") as f:
        schema = json.load(f)
    if "DocumentEntry" not in schema.get("$defs", {}):
        raise ValueError(f"{path}: $defs.DocumentEntry missing")
    return schema


def schema_version(schema):
    """Return the manifest version the schema pins (properties.version.const)."""
    return schema["properties"]["version"]["const"]


def parse_frontmatter_text(content):
    """Parse the leading YAML frontmatter block of a markdown document.

    Returns (mapping, None) on success, or (None, reason) where reason is one of
    'no frontmatter', 'invalid YAML: <first line>',
    'invalid YAML value: <ExceptionType>: <first line>',
    'frontmatter is not a YAML mapping'.

    PyYAML's timestamp constructor raises ValueError (not yaml.YAMLError) for an
    impossible calendar date such as 2026-02-30 or 2026-13-01, so that and the
    other constructor failures are reported as an invalid YAML value.
    """
    match = FRONTMATTER_PATTERN.match(content)
    if not match:
        return None, "no frontmatter"

    import yaml

    try:
        data = yaml.safe_load(match.group(1))
    except yaml.YAMLError as e:
        first = (str(e).strip().splitlines() or ["unknown error"])[0]
        return None, f"invalid YAML: {first}"
    except (ValueError, TypeError, RecursionError) as e:
        first = (str(e).strip().splitlines() or ["unknown error"])[0]
        return None, f"invalid YAML value: {type(e).__name__}: {first}"

    if not isinstance(data, dict):
        return None, "frontmatter is not a YAML mapping"
    return data, None


def _document_entry(schema):
    return schema["$defs"]["DocumentEntry"]


def entry_fields(frontmatter, schema):
    """Copy every DocumentEntry property except `path`, in schema property order.

    Keys the schema does not define are never copied. Dates become ISO strings
    and juce_version becomes a string, the form the schema expects.
    """
    entry = {}
    for name in _document_entry(schema)["properties"]:
        if name == "path" or name not in frontmatter:
            continue
        value = frontmatter[name]
        if isinstance(value, date):
            value = value.isoformat()
        elif name == "juce_version" and value is not None:
            value = str(value)
        entry[name] = value
    return entry


def _field_name(error):
    parts = list(error.absolute_path)
    if error.validator == "required":
        match = _QUOTED_PROPERTY.match(error.message)
        if match:
            parts.append(match.group(1))
    if not parts:
        return "(entry)"
    out = str(parts[0])
    for part in parts[1:]:
        out += f"[{part}]" if isinstance(part, int) else f".{part}"
    return out


def _format_error(error):
    field = _field_name(error)
    kind = error.validator
    value = error.instance
    if kind == "required":
        return f"{field}: missing required field"
    if kind == "maxLength":
        return f"{field}: {len(value)} chars exceeds maxLength {error.validator_value}"
    if kind == "minLength":
        return f"{field}: {len(value)} chars below minLength {error.validator_value}"
    if kind == "pattern":
        return f"{field}: '{value}' does not match {error.validator_value}"
    if kind == "enum":
        return f"{field}: '{value}' is not one of: {', '.join(str(v) for v in error.validator_value)}"
    if kind in ("minItems", "maxItems"):
        low = error.schema.get("minItems", 0)
        high = error.schema.get("maxItems", "")
        return f"{field}: {len(value)} items outside {low}..{high}"
    return f"{field}: {error.message[:_MESSAGE_LIMIT]}"


def entry_errors(entry, schema, require_path=True):
    """Validate an entry against $defs.DocumentEntry. Returns sorted messages.

    Length limits are Python code-point counts (len()), here and nowhere else.
    With require_path=False, `path` is dropped from properties and required,
    for validating a document by itself rather than as an index entry.

    The validator is rooted at a document holding the schema's $defs (with
    DocumentEntry replaced by the definition above) and a $ref to it.
    Local '#/$defs/<name>' references inside DocumentEntry resolve.
    """
    try:
        import jsonschema
    except ImportError as e:
        raise RuntimeError(
            "jsonschema is required to validate research frontmatter against "
            ".claude/resource-index.schema.json"
        ) from e

    definition = _document_entry(schema)
    if not require_path:
        definition = copy.deepcopy(definition)
        definition["properties"].pop("path", None)
        definition["required"] = [r for r in definition.get("required", []) if r != "path"]

    root = {"$defs": {**schema["$defs"], "DocumentEntry": definition}, "$ref": "#/$defs/DocumentEntry"}
    validator = jsonschema.Draft202012Validator(root)
    return sorted(_format_error(e) for e in validator.iter_errors(entry))


def build_entry(rel_path, frontmatter, schema):
    """Build an index entry for one doc. Returns (entry, errors)."""
    entry = {"path": rel_path, **entry_fields(frontmatter, schema)}
    return entry, entry_errors(entry, schema, require_path=True)


def is_research_doc_path(path, root=PROJECT_ROOT):
    """True only for a non-README .md file under <root>/research/.

    The path is resolved first, so `..` segments and symlinks cannot reach
    planning trees such as .planning/research/ or plugins/*/.planning/research/.
    """
    try:
        resolved = Path(path).resolve()
        research_root = (Path(root) / "research").resolve()
    except (OSError, RuntimeError, ValueError):
        return False
    return (
        resolved.suffix == ".md"
        and resolved.name != "README.md"
        and resolved.is_relative_to(research_root)
        and resolved != research_root
    )
