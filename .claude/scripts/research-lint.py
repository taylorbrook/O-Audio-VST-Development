#!/usr/bin/env python3
"""
research-lint: report-only drift-guard lint for the research corpus.

Rules are data. Every rule (id, kind, severity, message, memory, hub,
patterns, samples) lives in research-lint-rules.yaml beside this script
(D-03); this script holds no rule of its own. It loads the registry with
yaml.safe_load, validates it, and runs each rule over the body lines of every
non-README .md file under research/ (frontmatter is never linted).

The lint never writes, rewrites or auto-fixes a research doc. Its only write
is the file named by --json.

Exit codes:
    0  report mode: the run completed, whatever it found (strict mode is
       Phase 33's, not this script's)
    1  configuration or usage error: missing/invalid rules file, empty rules
       list, unknown --only id, --root without research/, bad arguments

Output contract (stdout):
    <path>:<line>: <severity> <rule-id> <message>[ (memory: <slug>)]
    ...
    research-lint: report mode (warn-only, exit 0)
      Documents linted: N
      Findings: T (error E, warn W, info I)
      Suppressed: S
      rule <id>: <reported>        (one per active rule, registry order)

Findings sort by (path as UTF-8 bytes, line, rule id); two findings of one
rule on one line are one finding. --json FILE writes
{version, documents, findings, suppressed, counts, summary} with
repo-relative paths.

Usage:
    python3 .claude/scripts/research-lint.py [paths...] [--root DIR]
        [--rules FILE] [--only IDS] [--json FILE]
        [--self-test] [--list-rules] [--list-anchors]
"""

import argparse
import html
import json
import re
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPT_DIR))
import research_frontmatter  # noqa: E402

DEFAULT_RULES = SCRIPT_DIR / "research-lint-rules.yaml"

EXIT_OK = 0
EXIT_CONFIG = 1

RULE_ID = re.compile(r"^[a-z0-9]+(-[a-z0-9]+)*$")
SEVERITIES = ("error", "warn", "info")
KINDS = ("pattern",)
FENCE_OPEN = re.compile(r"^ {0,3}(`{3,}|~{3,})")


class ConfigError(Exception):
    """A registry or usage problem: one 'Error:' line, exit 1."""


def first_line(err):
    """First line of an exception's message, or 'unknown error' when it is empty."""
    return (str(err).strip().splitlines() or ["unknown error"])[0]


def fail(message):
    print(f"Error: {message}", file=sys.stderr)
    sys.exit(EXIT_CONFIG)


# --------------------------------------------------------------------------
# Registry
# --------------------------------------------------------------------------

def _compile(pattern, where):
    if not isinstance(pattern, str) or not pattern:
        raise ConfigError(f"{where}: pattern must be a non-empty string")
    try:
        return re.compile(pattern, re.ASCII)
    except re.error as err:
        raise ConfigError(f"{where}: pattern does not compile: {first_line(err)}")


def _samples(rule, where):
    samples = rule.get("samples")
    if not isinstance(samples, dict):
        raise ConfigError(f"{where}: samples must be a mapping with bad and good lists")
    out = {}
    for side in ("bad", "good"):
        items = samples.get(side)
        if not isinstance(items, list) or not items or not all(isinstance(s, str) for s in items):
            raise ConfigError(f"{where}: needs at least one {side} sample (list of strings)")
        out[side] = items
    return out


def _validate_rule(raw, index):
    if not isinstance(raw, dict):
        raise ConfigError(f"rules[{index}]: not a mapping")
    rule_id = raw.get("id")
    if not isinstance(rule_id, str) or not RULE_ID.match(rule_id):
        raise ConfigError(f"rules[{index}]: id {rule_id!r} is not a lowercase hyphenated slug")
    where = f"rule {rule_id}"
    kind = raw.get("kind")
    if kind not in KINDS:
        raise ConfigError(f"{where}: unknown kind {kind!r} (known: {', '.join(KINDS)})")
    severity = raw.get("severity")
    if severity not in SEVERITIES:
        raise ConfigError(f"{where}: unknown severity {severity!r} (known: {', '.join(SEVERITIES)})")
    message = raw.get("message")
    if not isinstance(message, str) or not message.strip():
        raise ConfigError(f"{where}: message must be a non-empty string")
    memory = raw.get("memory")
    if memory is not None and (not isinstance(memory, str) or not memory.strip()):
        raise ConfigError(f"{where}: memory must be a non-empty string when present")
    hub = raw.get("hub")
    if hub is not None and (not isinstance(hub, str) or not hub):
        raise ConfigError(f"{where}: hub must be a non-empty string when present")
    rule = {
        "id": rule_id,
        "kind": kind,
        "severity": severity,
        "message": message,
        "memory": memory,
        "hub": hub,
        "samples": _samples(raw, where),
    }
    if kind == "pattern":
        patterns = raw.get("patterns")
        if not isinstance(patterns, list) or not patterns:
            raise ConfigError(f"{where}: kind pattern needs a non-empty patterns list")
        rule["compiled"] = [_compile(p, f"{where} patterns[{i}]") for i, p in enumerate(patterns)]
    return rule


def load_registry(path):
    """Load and validate the rules registry. Raises ConfigError on any defect."""
    try:
        import yaml
    except ImportError as err:
        print("Error: PyYAML is required to load the research-lint rules: "
              f"{type(err).__name__}: {first_line(err)}", file=sys.stderr)
        sys.exit(EXIT_CONFIG)
    try:
        text = Path(path).read_text(encoding="utf-8")
    except (OSError, UnicodeDecodeError) as err:
        raise ConfigError(f"cannot read rules file {path}: {first_line(err)}")
    try:
        data = yaml.safe_load(text)
    except yaml.YAMLError as err:
        raise ConfigError(f"invalid YAML in rules file {path}: {first_line(err)}")
    except (ValueError, TypeError, RecursionError) as err:
        raise ConfigError(f"invalid YAML value in rules file {path}: {first_line(err)}")
    if not isinstance(data, dict):
        raise ConfigError(f"rules file {path}: top level is not a mapping")
    raw_rules = data.get("rules")
    if not isinstance(raw_rules, list) or not raw_rules:
        raise ConfigError(f"rules file {path}: 'rules:' is missing or empty (no vacuous run)")

    rules = []
    seen = set()
    for index, raw in enumerate(raw_rules):
        rule = _validate_rule(raw, index)
        if rule["id"] in seen:
            raise ConfigError(f"duplicate rule id {rule['id']}")
        seen.add(rule["id"])
        rules.append(rule)

    return {"version": data.get("version"), "rules": rules}


# --------------------------------------------------------------------------
# Doc model
# --------------------------------------------------------------------------

class DocModel:
    """One doc split into 1-based lines, with its body start and fence map.

    body_start  first body line: the line after the closing '---' of the
                frontmatter block, else 1
    fence_close {opening line: closing line} (an unclosed fence runs to EOF)
    in_fence    set of line numbers inside a fence, fence lines included
    frontmatter parsed mapping, or None when absent or invalid
    """

    def __init__(self, display, text):
        self.display = display
        lines = text.split("\n")
        if lines and lines[-1] == "":
            lines.pop()
        self.lines = lines
        match = research_frontmatter.FRONTMATTER_PATTERN.match(text)
        self.body_start = match.group(0).count("\n") + 2 if match else 1
        self.frontmatter = None
        if match:
            self.frontmatter, _ = research_frontmatter.parse_frontmatter_text(text)
        self.fence_close = {}
        self.in_fence = set()
        self._map_fences()

    def _map_fences(self):
        n = len(self.lines)
        lineno = self.body_start
        while lineno <= n:
            m = FENCE_OPEN.match(self.lines[lineno - 1])
            if not m:
                lineno += 1
                continue
            run = m.group(1)
            closer = re.compile(r"^ {0,3}" + re.escape(run[0]) + "{" + str(len(run)) + ",}")
            close = n
            for j in range(lineno + 1, n + 1):
                if closer.match(self.lines[j - 1]):
                    close = j
                    break
            self.fence_close[lineno] = close
            self.in_fence.update(range(lineno, close + 1))
            lineno = close + 1

    def body(self):
        """(line number, text) for every body line."""
        for lineno in range(self.body_start, len(self.lines) + 1):
            yield lineno, self.lines[lineno - 1]


# --------------------------------------------------------------------------
# Lint
# --------------------------------------------------------------------------

def _finding(doc, lineno, rule):
    return {
        "path": doc.display,
        "line": lineno,
        "severity": rule["severity"],
        "rule": rule["id"],
        "message": rule["message"],
        "memory": rule["memory"],
    }


def run_pattern(doc, rule):
    found = []
    for lineno, text in doc.body():
        plain = html.unescape(text)
        if any(p.search(plain) for p in rule["compiled"]):
            found.append(_finding(doc, lineno, rule))
    return found


RUNNERS = {"pattern": run_pattern}


def lint_doc(doc, active):
    """Return (findings, suppressed) for one doc over the active rules."""
    findings = []
    for rule in active:
        findings.extend(RUNNERS[rule["kind"]](doc, rule))
    return findings, []


def sort_key(finding):
    return (finding["path"].encode("utf-8"), finding["line"], finding["rule"])


# --------------------------------------------------------------------------
# Output
# --------------------------------------------------------------------------

def format_finding(f):
    line = f"{f['path']}:{f['line']}: {f['severity']} {f['rule']} {f['message']}"
    if f["memory"]:
        line += f" (memory: {f['memory']})"
    return line


def report(registry, active, documents, unreadable, findings, suppressed, json_path):
    findings = sorted(findings, key=sort_key)
    suppressed = sorted(suppressed, key=sort_key)
    counts = {}
    for rule in active:
        reported = sum(1 for f in findings if f["rule"] == rule["id"])
        hidden = sum(1 for s in suppressed if s["rule"] == rule["id"])
        counts[rule["id"]] = {"matched": reported + hidden, "suppressed": hidden, "reported": reported}
    by_sev = {sev: sum(1 for f in findings if f["severity"] == sev) for sev in SEVERITIES}

    out = [format_finding(f) for f in findings]
    out.append("research-lint: report mode (warn-only, exit 0)")
    out.append(f"  Documents linted: {documents}")
    if unreadable:
        out.append(f"  Documents unreadable: {unreadable}")
    out.append(f"  Findings: {len(findings)} (error {by_sev['error']}, "
               f"warn {by_sev['warn']}, info {by_sev['info']})")
    out.append(f"  Suppressed: {len(suppressed)}")
    for rule in active:
        out.append(f"  rule {rule['id']}: {counts[rule['id']]['reported']}")
    print("\n".join(out))

    if json_path:
        payload = {
            "version": registry["version"],
            "documents": documents,
            "findings": findings,
            "suppressed": suppressed,
            "counts": counts,
            "summary": {
                "errors": by_sev["error"],
                "warnings": by_sev["warn"],
                "infos": by_sev["info"],
                "suppressed": len(suppressed),
            },
        }
        try:
            with open(json_path, "w", encoding="utf-8") as f:
                json.dump(payload, f, indent=2, sort_keys=True, ensure_ascii=False)
                f.write("\n")
        except OSError as err:
            fail(f"cannot write --json file {json_path}: {first_line(err)}")


# --------------------------------------------------------------------------
# Modes
# --------------------------------------------------------------------------

def self_test(registry):
    """Run every rule's samples as in-memory docs with all rules active."""
    rules = registry["rules"]
    failures = []
    bad_caught = 0
    good_clean = 0
    for rule in rules:
        for side in ("bad", "good"):
            for n, text in enumerate(rule["samples"][side], 1):
                name = f"{side}-{n}"
                doc = DocModel(f"selftest/{rule['id']}/{name}.md", text)
                findings, _ = lint_doc(doc, rules)
                hits = [f for f in findings if f["rule"] == rule["id"]]
                if side == "bad" and not hits:
                    failures.append(f"FAIL {rule['id']} {name}: no {rule['id']} finding")
                elif side == "good" and hits:
                    lines = ", ".join(str(f["line"]) for f in hits)
                    failures.append(f"FAIL {rule['id']} {name}: unexpected finding at line {lines}")
                elif side == "bad":
                    bad_caught += 1
                else:
                    good_clean += 1
    form_count = 0
    for line in failures:
        print(line)
    print(f"Self-test: {len(rules)} rules, {bad_caught} bad caught, "
          f"{good_clean} good clean, {form_count} form samples")
    return EXIT_CONFIG if failures else EXIT_OK


def list_rules(registry):
    for rule in registry["rules"]:
        print(f"{rule['id']} {rule['kind']} {rule['severity']} - {rule['memory'] or '-'}")
    return EXIT_OK


def corpus_files(root):
    research_dir = root / "research"
    if not research_dir.is_dir():
        raise ConfigError(f"research directory not found at {research_dir}")
    return sorted(f for f in research_dir.rglob("*.md") if f.name != "README.md")


def display_path(path, root, given):
    try:
        return path.resolve().relative_to(root.resolve()).as_posix()
    except ValueError:
        return given


def lint_run(registry, active, root, paths, json_path):
    if paths:
        targets = [(Path(p).resolve(), p) for p in paths]
    else:
        targets = [(f, None) for f in corpus_files(root)]
    documents = 0
    unreadable = 0
    findings = []
    suppressed = []
    for path, given in targets:
        shown = display_path(path, root, given if given is not None else str(path))
        try:
            text = path.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError) as err:
            print(f"Warning: cannot read {shown}: {first_line(err)}", file=sys.stderr)
            unreadable += 1
            continue
        documents += 1
        doc_findings, doc_suppressed = lint_doc(DocModel(shown, text), active)
        findings.extend(doc_findings)
        suppressed.extend(doc_suppressed)
    report(registry, active, documents, unreadable, findings, suppressed, json_path)
    return EXIT_OK


class _Parser(argparse.ArgumentParser):
    def error(self, message):
        self.print_usage(sys.stderr)
        fail(message)


def main(argv=None):
    parser = _Parser(description="Report-only lint for research/ docs (rules in research-lint-rules.yaml).")
    parser.add_argument("paths", nargs="*", help="docs to lint (default: every non-README .md under ROOT/research)")
    parser.add_argument("--root", default=str(research_frontmatter.PROJECT_ROOT),
                        help="repo root holding research/ (default: this repo)")
    parser.add_argument("--rules", default=str(DEFAULT_RULES), help="rules registry YAML")
    parser.add_argument("--only", help="comma-separated rule ids to run")
    parser.add_argument("--json", dest="json_path", metavar="FILE", help="also write the JSON report to FILE")
    parser.add_argument("--self-test", action="store_true", help="run every rule's bad/good samples")
    parser.add_argument("--list-rules", action="store_true", help="print the registered rules")
    args = parser.parse_args(argv)

    try:
        registry = load_registry(args.rules)
        if args.self_test:
            return self_test(registry)
        if args.list_rules:
            return list_rules(registry)
        active = registry["rules"]
        if args.only:
            wanted = [i.strip() for i in args.only.split(",") if i.strip()]
            known = {r["id"] for r in active}
            unknown = [i for i in wanted if i not in known]
            if unknown or not wanted:
                raise ConfigError(f"--only names unknown rule id {unknown[0] if unknown else '(none)'}")
            active = [r for r in active if r["id"] in wanted]
        return lint_run(registry, active, Path(args.root), args.paths, args.json_path)
    except ConfigError as err:
        fail(str(err))


if __name__ == "__main__":
    sys.exit(main())
