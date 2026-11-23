#!/usr/bin/env python3
"""
Validate YAML frontmatter in research documents.

The contract is `.claude/resource-index.schema.json` ($defs.DocumentEntry),
read through `.claude/scripts/research_frontmatter.py`. This file holds no
field, enum or limit list of its own. The schema requires `status` (Phase 33,
D-09): a doc without it fails like one missing any other required field.

Modes:
  Hook mode (PostToolUse, stdin JSON `tool_input.file_path`, no argv):
    validates the file only when it is a non-README .md under <root>/research/.
    Any other path exits 0 silently (other sessions' .planning/research/ trees
    and plugins/*/.planning/research/ are never touched).
  CLI mode (one or more argv paths):
    validates every .md path given (README.md skipped). A missing file is an error.

Exit codes:
  0 - Valid frontmatter, or the file is out of scope
  1 - Usage error (no path given)
  2 - Invalid or missing frontmatter (stderr is fed back to Claude), or a
      required dependency (PyYAML, jsonschema) is not installed

Usage:
  python3 validate-research-frontmatter.py <file_path> [<file_path> ...]
"""
import importlib.util
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "scripts"))
import research_frontmatter  # noqa: E402

EXIT_OK = 0
EXIT_USAGE = 1
EXIT_INVALID = 2


class ValidationResult:
    """Result of validating one document."""

    def __init__(self, file_path, errors=None):
        self.file_path = file_path
        self.errors = list(errors or [])

    @property
    def passed(self):
        return not self.errors

    def report(self):
        """Print errors to stderr and return the exit code."""
        if self.passed:
            return EXIT_OK
        for error in self.errors:
            print(f"FRONTMATTER ERROR [{self.file_path}]: {error}", file=sys.stderr)
        return EXIT_INVALID


def missing_dependencies():
    """Names of required third-party modules that are not importable."""
    needed = (("yaml", "PyYAML"), ("jsonschema", "jsonschema"))
    return [label for module, label in needed if importlib.util.find_spec(module) is None]


def validate_file(path_given, schema):
    """Validate one document against the schema. Returns a ValidationResult."""
    filepath = Path(path_given)
    try:
        content = filepath.read_text(encoding="utf-8")
    except (OSError, UnicodeDecodeError) as e:
        return ValidationResult(path_given, [f"cannot read file: {e}"])

    frontmatter, reason = research_frontmatter.parse_frontmatter_text(content)
    if frontmatter is None:
        return ValidationResult(path_given, [reason])

    entry = research_frontmatter.entry_fields(frontmatter, schema)
    errors = research_frontmatter.entry_errors(entry, schema, require_path=False)
    return ValidationResult(path_given, errors)


def validate_paths(paths):
    """Validate a list of in-scope paths. Returns EXIT_OK or EXIT_INVALID."""
    missing = missing_dependencies()
    if missing:
        for label in missing:
            print(f"FRONTMATTER ERROR [validator]: {label} not installed", file=sys.stderr)
        return EXIT_INVALID

    try:
        schema = research_frontmatter.load_schema()
    except (OSError, ValueError) as e:
        print(f"FRONTMATTER ERROR [validator]: cannot load schema: {e}", file=sys.stderr)
        return EXIT_INVALID

    code = EXIT_OK
    for path_given in paths:
        if validate_file(path_given, schema).report() != EXIT_OK:
            code = EXIT_INVALID
    return code


def hook_mode(raw_input):
    """PostToolUse hook: validate only <root>/research/ docs. Returns an exit code."""
    try:
        data = json.loads(raw_input)
    except (json.JSONDecodeError, ValueError):
        return None
    if not isinstance(data, dict):
        return None
    tool_input = data.get("tool_input") or {}
    file_path = tool_input.get("file_path", "") if isinstance(tool_input, dict) else ""
    if not file_path:
        return EXIT_OK

    # Root guard first, before any PyYAML / jsonschema work.
    if not research_frontmatter.is_research_doc_path(file_path):
        return EXIT_OK
    if not Path(file_path).is_file():
        return EXIT_OK
    return validate_paths([file_path])


def cli_mode(args):
    """Explicit argv validation of any .md path. Returns an exit code."""
    targets = []
    code = EXIT_OK
    for path_given in args:
        filepath = Path(path_given)
        if filepath.suffix != ".md" or filepath.name == "README.md":
            continue
        if not filepath.is_file():
            print(f"FRONTMATTER ERROR [{path_given}]: file not found", file=sys.stderr)
            code = EXIT_INVALID
            continue
        targets.append(path_given)

    if targets and validate_paths(targets) != EXIT_OK:
        code = EXIT_INVALID
    return code


def main():
    """Entry point: argv paths select CLI mode, otherwise stdin JSON hook mode."""
    if len(sys.argv) >= 2:
        return cli_mode(sys.argv[1:])

    if not sys.stdin.isatty():
        code = hook_mode(sys.stdin.read())
        if code is not None:
            return code

    print("Usage: validate-research-frontmatter.py <file_path> [<file_path> ...]", file=sys.stderr)
    return EXIT_USAGE


if __name__ == "__main__":
    sys.exit(main())
