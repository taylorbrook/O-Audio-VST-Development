#!/usr/bin/env python3
"""
research-lint: drift-guard lint for the research corpus (report or strict).

Rules are data. Every rule (id, kind, severity, strict, message, memory, hub,
patterns, samples), every contract form (suppression, banner, callout,
anchor, memory citation) and every reserved hub anchor lives in
research-lint-rules.yaml beside this script (D-03); this script holds no rule
of its own. It loads the registry with yaml.safe_load, validates it, and runs
each rule over the body lines of every non-README .md file under research/
(frontmatter is never linted). Suppressions follow D-01/D-02; banner and
callout lines are never matched by pattern rules (D-07), but the banner
exemption covers only the banner candidate line, never a banner-shaped line
elsewhere (27 IN-02). A pattern rule may carry a `caveat` ({pattern, window})
or `enclosing` ({pattern, ok}) check; a hit it clears is downgraded to info
with " (caveat nearby)" appended, never dropped, and still counts in matched
and reported. A fenced hit's caveat reach is its own fence plus the prose run
directly beside it, within the window (27 WR-07 residual).

Citation rules (kind citation, D-08 / D-09) run a built-in check named by the
rule's `check:` field against a LintContext built once per run:
    memory-slug  a D-08 citation (forms.memory_citation) outside fences whose
                 slug is not among the memory directory's file names (exact
                 case); skipped silently when the directory is absent
    memory-path  a body line naming the auto-memory directory by path (the
                 rule's patterns)
    repo-path    a backticked token under one of the registry's
                 repo_path_roots (and matching no repo_path_skip pattern)
                 that does not resolve under --root (exact case, component
                 by component; a path leaving --root is missing and never
                 probed)
    dep-version  a version literal attributed to a pinned dependency (its
                 name on the line or within dep_window previous body lines of
                 the same paragraph) that differs from the pin read from the
                 repo at run start

Staleness rules (kind staleness, LINT-03 / D-10 / D-11) run a built-in check
named by `check:` over the doc's frontmatter, skipping a doc whose status is
in the rule's `skip_status` (an absent status reads as current):
    juce-version  juce_version (str(), quotes stripped) differs from the JUCE
                  pin read from <root>/.github/juce-version.txt as an exact
                  string; skipped when the doc has no juce_version or the pin
                  is unresolved
    age           last_verified (a YAML date or a YYYY-MM-DD string) is more
                  than the rule's params.max_age_days whole calendar days
                  before the run date, or after it (a future date is reported
                  with params.future_message, 27 IN-04); skipped when
                  last_verified is absent or unparseable (never-verified owns
                  those)
    never-verified  one finding (never two) when the frontmatter is absent or
                  invalid, last_verified is absent or unparseable, or
                  juce_version is absent
The run date is --today YYYY-MM-DD, else the system date.

File rules (kind file, D-05 / D-06) run a built-in check over the whole doc
and report once, at the H1 line (line 1 when there is no H1):
    banner             the first non-blank body line after the H1 (before
                       any '## ' line) is the status banner (forms.banner):
                       required, with its Word lowercased equal to a present
                       non-current status and a markdown link pointer;
                       forbidden when status is absent or current
    superseded-target  every superseded_by entry names an existing file
                       under --root (exact case) that is not the doc itself

The memory directory is --memory-dir, else env RESEARCH_LINT_MEMORY_DIR, else
~/.claude/projects/<PROJECT_ROOT with every non-alphanumeric character
replaced by '-'>/memory, derived at run time. Only its file names are read
(os.listdir); no memory file is opened, and its path is never printed or
written (the summary says present or absent).

Strict mode (--strict, LINT-04 / D-05 / PD-7) lints exactly as report mode
and prints the same finding lines; it only decides the exit. Every rule
carries a required boolean `strict:` in the registry (no default: a missing
or non-boolean flag is a config error, and so is `severity: error` with
`strict: false`); the engine holds no strict rule list of its own. A strict
failure is a reported finding (never a suppressed one) whose rule is strict
and whose reported severity is error or warn, so a caveat-downgraded hit
(info, " (caveat nearby)") never fails. A doc that cannot be read in strict
mode is a usage error (exit 1): an unlintable doc must not pass silently.

The lint never writes, rewrites or auto-fixes a research doc. Its only write
is the file named by --json.

Exit codes:
    0  report mode: the run completed, whatever it found; strict mode: no
       strict failure
    1  configuration or usage error: missing/invalid rules file, empty rules
       list, a rule without a boolean strict (or an error rule with strict
       false), unknown --only id, --root without research/, bad arguments,
       an unreadable doc in strict mode
    2  strict mode (EXIT_STRICT): at least one strict failure

Output contract (stdout):
    <path>:<line>: <severity> <rule-id> <message>[ (memory: <slug>)]
    ...
    research-lint: report mode (warn-only, exit 0)
      Documents linted: N
      Findings: T (error E, warn W, info I)
      Suppressed: S
      Memory dir: present|absent
      Pins unresolved: P
      JUCE pin: <x.y.z>|unresolved
      rule <id>: <reported>        (one per active rule, registry order)

In strict mode the mode line is
    research-lint: strict mode (<k> strict failure(s), exit <rc>)
every other summary line is unchanged, and two lines follow "JUCE pin":
      Strict failures: <k>
      Caveat-downgraded: <d>       (reported info findings a caveat or
                                    enclosing check downgraded)

Findings sort by (path as UTF-8 bytes, line, rule id); two findings of one
rule on one line are one finding. --json FILE writes
{version, documents, findings, suppressed, counts, summary} with
repo-relative paths; in strict mode the summary also holds strict_failures
and caveat_downgraded.

--list-rules prints one line per rule: id kind severity anchor|- memory|-
strict|report (the 6th column is the rule's strict flag).

Usage:
    python3 .claude/scripts/research-lint.py [paths...] [--root DIR]
        [--rules FILE] [--only IDS] [--json FILE] [--memory-dir DIR]
        [--today YYYY-MM-DD] [--strict]
        [--self-test] [--list-rules] [--list-anchors]
"""

import argparse
import html
import json
import os
import re
import sys
from datetime import date
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPT_DIR))
import research_frontmatter  # noqa: E402

DEFAULT_RULES = SCRIPT_DIR / "research-lint-rules.yaml"

EXIT_OK = 0
EXIT_CONFIG = 1
EXIT_STRICT = 2
STRICT_SEVERITIES = ("error", "warn")

RULE_ID = re.compile(r"^[a-z0-9]+(-[a-z0-9]+)*$")
SEVERITIES = ("error", "warn", "info")
KINDS = ("pattern", "suppression", "citation", "staleness", "file")
SUPPRESSION_CHECKS = ("missing-reason", "malformed", "unknown-rule", "unused")
CITATION_CHECKS = ("repo-path", "memory-slug", "memory-path", "dep-version")
STALENESS_CHECKS = ("juce-version", "age", "never-verified")
FILE_CHECKS = ("banner", "superseded-target")
H1_LINE = re.compile(r"^# ")
H2_LINE = re.compile(r"^## ")
MARKDOWN_LINK = re.compile(r"\[[^\]]+\]\([^)\s]+\)")
CONTEXT_KEYS = ("memory", "pins", "files", "today", "juce_pin")
JUCE_PIN_REL = ".github/juce-version.txt"
JUCE_PIN_PATTERN = re.compile(r"^\d+\.\d+\.\d+$")
FRONTMATTER_KEY = "^{}:"
ISO_DATE = re.compile(r"^\d{4}-\d{2}-\d{2}$")
REPO_ROOT_ENTRY = re.compile(r"^[A-Za-z0-9._-]+/$")
PIN_FILE = re.compile(r"^[A-Za-z0-9._-]+(/[A-Za-z0-9._-]+)*$")
BACKTICK_TOKEN = re.compile(r"`([^`\s]+)`")
PATH_PLACEHOLDER = set("*?{<$")
PATH_LINE_SUFFIX = re.compile(r":\d+([-\u2013]\d+)?$")
# Lines that start a markdown block: a version on one is attributed from its
# own line only, and the look-back stops after one (or at a blank line).
BLOCK_START = re.compile(r"^\s{0,3}(#{1,6}\s|[-*+]\s|\d+[.)]\s|\|)")
VERSION_LITERAL = re.compile(r"(?<![\w.])v?(\d+\.\d+\.\d+)(?!\w|\.\d)")
MEMORY_DIR_ENV = "RESEARCH_LINT_MEMORY_DIR"
SUPPRESSION_REGEXES = ("valid", "bare", "like")
# Forms whose lines (outside fences) no pattern rule may match (D-07); a
# banner-shaped line is exempt only as the banner candidate (27 IN-02).
EXCLUDED_FORMS = ("banner", "callout")
HUB_FILE = re.compile(r"^research/[^\s]+\.md$")
FENCE_OPEN = re.compile(r"^ {0,3}(`{3,}|~{3,})")
ATX_HEADING = re.compile(r"^ {0,3}#{1,6}(\s|$)")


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

def _compile(pattern, where, flags=0):
    if not isinstance(pattern, str) or not pattern:
        raise ConfigError(f"{where}: pattern must be a non-empty string")
    try:
        return re.compile(pattern, re.ASCII | flags)
    except re.error as err:
        raise ConfigError(f"{where}: pattern does not compile: {first_line(err)}")


def _sample_context(raw, where):
    """Validate a sample's context mapping (hermetic self-test data).

    memory  list of slugs standing in for the memory directory, or null for
            an absent directory
    pins    mapping {dependency name: pinned version}
    files   list of repo-relative file paths standing in for the tree
    today   the run date (YAML date or YYYY-MM-DD string)
    juce_pin  the JUCE pin (x.y.z), or null for an unresolved pin
    """
    if not isinstance(raw, dict):
        raise ConfigError(f"{where}: context must be a mapping")
    unknown = [k for k in raw if k not in CONTEXT_KEYS]
    if unknown:
        raise ConfigError(f"{where}: unknown context key {unknown[0]!r} (known: {', '.join(CONTEXT_KEYS)})")
    out = {}
    if "memory" in raw:
        memory = raw["memory"]
        if memory is not None and (not isinstance(memory, list)
                                   or not all(isinstance(s, str) and s for s in memory)):
            raise ConfigError(f"{where}: context.memory must be a list of slugs or null")
        out["memory"] = None if memory is None else set(memory)
    if "pins" in raw:
        pins = raw["pins"]
        if not isinstance(pins, dict) or not all(isinstance(k, str) and k and isinstance(v, str)
                                                 and VERSION_LITERAL.fullmatch(v) for k, v in pins.items()):
            raise ConfigError(f"{where}: context.pins must map dependency names to x.y.z versions")
        out["pins"] = dict(pins)
    if "files" in raw:
        files = raw["files"]
        if not isinstance(files, list) or not all(isinstance(f, str) and PIN_FILE.match(f) for f in files):
            raise ConfigError(f"{where}: context.files must be a list of repo-relative paths")
        out["files"] = list(files)
    if "today" in raw:
        today = _as_date(raw["today"])
        if today is None:
            raise ConfigError(f"{where}: context.today must be a YYYY-MM-DD date")
        out["today"] = today
    if "juce_pin" in raw:
        pin = raw["juce_pin"]
        if pin is not None and (not isinstance(pin, str) or not JUCE_PIN_PATTERN.match(pin)):
            raise ConfigError(f"{where}: context.juce_pin must be an x.y.z version or null")
        out["juce_pin"] = pin
    return out


def _as_date(value):
    """A date from a YAML date or a YYYY-MM-DD string, else None (never raises)."""
    if isinstance(value, date) and not hasattr(value, "hour"):
        return value
    if isinstance(value, str) and ISO_DATE.match(value.strip()):
        try:
            return date.fromisoformat(value.strip())
        except ValueError:
            return None
    return None


def _sample_items(items, where, side, contexts):
    """Normalise a sample list to [{text, context}]; a sample is a string or
    a mapping {text, context} (context only where contexts is True)."""
    out = []
    for n, item in enumerate(items if isinstance(items, list) else [], 1):
        if isinstance(item, str):
            out.append({"text": item, "context": None})
        elif contexts and isinstance(item, dict) and isinstance(item.get("text"), str):
            extra = [k for k in item if k not in ("text", "context")]
            if extra:
                raise ConfigError(f"{where}: {side} sample {n} has unknown key {extra[0]!r}")
            context = item.get("context")
            out.append({"text": item["text"],
                        "context": None if context is None
                        else _sample_context(context, f"{where} {side} sample {n}")})
        else:
            shape = "strings or {text, context} mappings" if contexts else "strings"
            raise ConfigError(f"{where}: {side} samples must be a list of {shape}")
    return out


def _samples(rule, where, contexts=True):
    samples = rule.get("samples")
    if not isinstance(samples, dict):
        raise ConfigError(f"{where}: samples must be a mapping with bad and good lists")
    out = {}
    for side in ("bad", "good"):
        items = samples.get(side)
        if not isinstance(items, list) or not items:
            raise ConfigError(f"{where}: needs at least one {side} sample (list of strings)")
        out[side] = _sample_items(items, where, side, contexts)
    caveat = samples.get("caveat")
    if caveat is not None:
        if not isinstance(caveat, list) or not caveat:
            raise ConfigError(f"{where}: caveat samples must be a non-empty list of strings")
        out["caveat"] = _sample_items(caveat, where, "caveat", contexts)
    return out


def _downgrade_fields(raw, where):
    """Compile the optional caveat / enclosing fields of a pattern rule."""
    out = {"caveat": None, "enclosing": None}
    caveat = raw.get("caveat")
    if caveat is not None:
        if not isinstance(caveat, dict):
            raise ConfigError(f"{where}: caveat must be a mapping with pattern and window")
        window = caveat.get("window")
        if isinstance(window, bool) or not isinstance(window, int) or window < 1:
            raise ConfigError(f"{where}: caveat window must be a positive integer (got {window!r})")
        out["caveat"] = {"pattern": _compile(caveat.get("pattern"), f"{where} caveat.pattern"),
                         "window": window}
    enclosing = raw.get("enclosing")
    if enclosing is not None:
        if not isinstance(enclosing, dict):
            raise ConfigError(f"{where}: enclosing must be a mapping with pattern and ok")
        out["enclosing"] = {"pattern": _compile(enclosing.get("pattern"), f"{where} enclosing.pattern"),
                            "ok": _compile(enclosing.get("ok"), f"{where} enclosing.ok")}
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
    # D-05 / PD-7: strict is required data, never defaulted, so a forgotten
    # flag fails the load instead of silently not failing strict mode.
    strict = raw.get("strict")
    if not isinstance(strict, bool):
        raise ConfigError(f"{where}: strict must be true or false (got {strict!r})")
    if severity == "error" and strict is False:
        raise ConfigError(f"{where}: severity error must be strict (strict: false is for warn or info rules)")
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
        "strict": strict,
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
        rule.update(_downgrade_fields(raw, where))
    else:
        for field in ("caveat", "enclosing"):
            if raw.get(field) is not None:
                raise ConfigError(f"{where}: {field} applies to kind pattern only")
        known = {"suppression": SUPPRESSION_CHECKS, "citation": CITATION_CHECKS,
                 "staleness": STALENESS_CHECKS, "file": FILE_CHECKS}[kind]
        check = raw.get("check")
        if check not in known:
            raise ConfigError(f"{where}: unknown {kind} check {check!r} (known: {', '.join(known)})")
        rule["check"] = check
        if kind == "citation":
            patterns = raw.get("patterns")
            if check == "memory-path":
                if not isinstance(patterns, list) or not patterns:
                    raise ConfigError(f"{where}: check memory-path needs a non-empty patterns list")
                rule["compiled"] = [_compile(p, f"{where} patterns[{i}]") for i, p in enumerate(patterns)]
            elif patterns is not None:
                raise ConfigError(f"{where}: patterns apply to check memory-path only")
        elif raw.get("patterns") is not None:
            raise ConfigError(f"{where}: patterns do not apply to kind {kind}")
        if kind == "staleness":
            skip = raw.get("skip_status") or []
            if not isinstance(skip, list) or not all(isinstance(x, str) and RULE_ID.match(x) for x in skip):
                raise ConfigError(f"{where}: skip_status must be a list of status values")
            rule["skip_status"] = set(skip)
            params = raw.get("params") or {}
            if not isinstance(params, dict):
                raise ConfigError(f"{where}: params must be a mapping")
            if check == "age":
                limit = params.get("max_age_days")
                if isinstance(limit, bool) or not isinstance(limit, int) or limit < 0:
                    raise ConfigError(f"{where}: check age needs params.max_age_days, "
                                      f"a non-negative integer (got {limit!r})")
                if not isinstance(params.get("future_message"), str) or not params["future_message"]:
                    raise ConfigError(f"{where}: check age needs params.future_message, a non-empty string")
            rule["params"] = dict(params)
    for field in ("skip_status", "params"):
        if kind != "staleness" and raw.get(field) is not None:
            raise ConfigError(f"{where}: {field} applies to kind staleness only")
    return rule


def _load_forms(data, path):
    """Compile the forms block. Returns {name: {...}}; absent forms are omitted.

    forms.suppression holds the valid / bare / like regexes; every other form
    holds one `pattern`. Every form carries good and bad samples.
    """
    raw = data.get("forms")
    if raw is None:
        return {}
    if not isinstance(raw, dict):
        raise ConfigError(f"rules file {path}: 'forms:' is not a mapping")
    forms = {}
    for name, spec in raw.items():
        where = f"forms.{name}"
        if not isinstance(spec, dict):
            raise ConfigError(f"{where} is not a mapping")
        if name == "suppression":
            compiled = {}
            for key in SUPPRESSION_REGEXES:
                if key not in spec:
                    raise ConfigError(f"{where}: missing '{key}' regex")
                compiled[key] = _compile(spec[key], f"{where}.{key}")
            for group in ("rule", "reason"):
                if group not in compiled["valid"].groupindex:
                    raise ConfigError(f"{where}.valid: needs a (?P<{group}>...) group")
            if "rule" not in compiled["bare"].groupindex:
                raise ConfigError(f"{where}.bare: needs a (?P<rule>...) group")
        else:
            compiled = {"pattern": _compile(spec.get("pattern"), f"{where}.pattern")}
        compiled["samples"] = _samples(spec, where, contexts=False)
        forms[name] = compiled
    return forms


def _load_hubs(data, forms):
    """Validate the hubs block (D-03, D-04). Returns (hubs, {anchor: hub file})."""
    raw = data.get("hubs")
    if raw is None:
        return [], {}
    if not isinstance(raw, list):
        raise ConfigError("'hubs:' is not a list")
    anchor_form = forms.get("anchor", {}).get("pattern")
    hubs = []
    anchors = {}
    for index, hub in enumerate(raw):
        if not isinstance(hub, dict):
            raise ConfigError(f"hubs[{index}]: not a mapping")
        hub_id = hub.get("id")
        if not isinstance(hub_id, str) or not RULE_ID.match(hub_id):
            raise ConfigError(f"hubs[{index}]: id {hub_id!r} is not a lowercase slug")
        if any(h["id"] == hub_id for h in hubs):
            raise ConfigError(f"duplicate hub id {hub_id}")
        where = f"hub {hub_id}"
        hub_file = hub.get("file")
        if not isinstance(hub_file, str) or not HUB_FILE.match(hub_file):
            raise ConfigError(f"{where}: file {hub_file!r} is not a research/<name>.md path")
        prefix = hub.get("prefix")
        if not isinstance(prefix, str) or not prefix.endswith("-") or not RULE_ID.match(prefix[:-1]):
            raise ConfigError(f"{where}: prefix {prefix!r} is not '<slug>-'")
        reserved = hub.get("anchors")
        if not isinstance(reserved, list) or not reserved:
            raise ConfigError(f"{where}: anchors must be a non-empty list")
        for anchor in reserved:
            if not isinstance(anchor, str) or not anchor.startswith(prefix):
                raise ConfigError(f"{where}: anchor {anchor!r} does not start with {prefix}")
            if not RULE_ID.match(anchor):
                raise ConfigError(f"{where}: anchor {anchor!r} is not a lowercase hyphenated slug")
            if anchor_form and not anchor_form.search(f'<a id="{anchor}"></a>'):
                raise ConfigError(f"{where}: anchor {anchor!r} does not match forms.anchor")
            if anchor in anchors:
                raise ConfigError(f"anchor {anchor} is reserved twice")
            anchors[anchor] = hub_file
        hubs.append({"id": hub_id, "file": hub_file, "prefix": prefix,
                     "title": hub.get("title"), "anchors": list(reserved)})
    return hubs, anchors


def _load_citation_tables(data, checks):
    """repo_path_roots, dep_window and pins (D-09); required by the checks that use them."""
    roots = data.get("repo_path_roots")
    if roots is not None or "repo-path" in checks:
        if (not isinstance(roots, list) or not roots
                or not all(isinstance(r, str) and REPO_ROOT_ENTRY.match(r) for r in roots)):
            raise ConfigError("'repo_path_roots:' must be a non-empty list of top-level dirs ending in '/'")
    skip = data.get("repo_path_skip") or []
    if not isinstance(skip, list):
        raise ConfigError("'repo_path_skip:' must be a list of regexes")
    skip = [_compile(s, f"repo_path_skip[{i}]") for i, s in enumerate(skip)]
    others = data.get("dep_unpinned_names") or []
    if not isinstance(others, list) or not all(isinstance(n, str) and n.strip() for n in others):
        raise ConfigError("'dep_unpinned_names:' must be a list of names")
    window = data.get("dep_window")
    pins_raw = data.get("pins")
    pins = []
    if window is not None or pins_raw is not None or "dep-version" in checks:
        if isinstance(window, bool) or not isinstance(window, int) or window < 0:
            raise ConfigError(f"'dep_window:' must be a non-negative integer (got {window!r})")
        if not isinstance(pins_raw, list) or not pins_raw:
            raise ConfigError("'pins:' must be a non-empty list of {name, file, pattern}")
        for index, pin in enumerate(pins_raw):
            where = f"pins[{index}]"
            if not isinstance(pin, dict):
                raise ConfigError(f"{where}: not a mapping")
            name, pin_file = pin.get("name"), pin.get("file")
            if not isinstance(name, str) or not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_.+-]*", name):
                raise ConfigError(f"{where}: name {name!r} is not a dependency name")
            if any(p["name"].lower() == name.lower() for p in pins):
                raise ConfigError(f"{where}: dependency {name} is pinned twice")
            if not isinstance(pin_file, str) or not PIN_FILE.match(pin_file) or ".." in pin_file.split("/"):
                raise ConfigError(f"{where}: file {pin_file!r} is not a repo-relative path")
            pattern = _compile(pin.get("pattern"), f"{where} pattern", re.DOTALL)
            if pattern.groups != 1:
                raise ConfigError(f"{where}: pattern needs exactly one capture group (the version)")
            pins.append({"name": name, "file": pin_file, "pattern": pattern})
    return {"repo_path_roots": tuple(roots or ()), "repo_path_skip": skip,
            "dep_window": window or 0, "pins": pins, "dep_unpinned_names": list(others)}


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

    forms = _load_forms(data, path)
    hubs, anchors = _load_hubs(data, forms)
    hub_by_id = {h["id"]: h for h in hubs}
    rules = []
    seen = set()
    checks = {}
    citation_checks = {}
    bound_checks = {}
    for index, raw in enumerate(raw_rules):
        rule = _validate_rule(raw, index)
        if rule["id"] in seen:
            raise ConfigError(f"duplicate rule id {rule['id']}")
        seen.add(rule["id"])
        if rule["kind"] == "suppression":
            if rule["check"] in checks:
                raise ConfigError(f"suppression check {rule['check']} is bound to both "
                                  f"{checks[rule['check']]} and {rule['id']}")
            if "suppression" not in forms:
                raise ConfigError(f"rule {rule['id']}: kind suppression needs forms.suppression")
            checks[rule["check"]] = rule["id"]
        if rule["kind"] == "citation":
            if rule["check"] in citation_checks:
                raise ConfigError(f"citation check {rule['check']} is bound to both "
                                  f"{citation_checks[rule['check']]} and {rule['id']}")
            if rule["check"] == "memory-slug" and "memory_citation" not in forms:
                raise ConfigError(f"rule {rule['id']}: check memory-slug needs forms.memory_citation")
            citation_checks[rule["check"]] = rule["id"]
        if rule["kind"] in ("staleness", "file"):
            bound = bound_checks.setdefault(rule["kind"], {})
            if rule["check"] in bound:
                raise ConfigError(f"{rule['kind']} check {rule['check']} is bound to both "
                                  f"{bound[rule['check']]} and {rule['id']}")
            if rule["kind"] == "file" and rule["check"] == "banner" and "banner" not in forms:
                raise ConfigError(f"rule {rule['id']}: check banner needs forms.banner")
            bound[rule["check"]] = rule["id"]
        rule["anchor"] = None
        if rule["hub"] is not None:
            hub = hub_by_id.get(rule["hub"])
            if hub is None:
                raise ConfigError(f"rule {rule['id']}: hub {rule['hub']!r} is not a registered hub")
            anchor = hub["prefix"] + rule["id"]
            if anchor not in hub["anchors"]:
                raise ConfigError(f"rule {rule['id']}: hub anchor {anchor} is not reserved in hub "
                                  f"{hub['id']} ({hub['file']})")
            rule["anchor"] = anchor
        rules.append(rule)

    registry = {"version": data.get("version"), "forms": forms, "hubs": hubs,
                "anchors": anchors, "rules": rules, "ids": seen}
    registry.update(_load_citation_tables(data, citation_checks))
    return registry


# --------------------------------------------------------------------------
# Lint context (citation checks)
# --------------------------------------------------------------------------

def default_memory_dir():
    """The auto-memory directory for this repo, derived at run time (never stored)."""
    try:
        home = Path.home()
    except (RuntimeError, KeyError, OSError):
        return None
    slug = re.sub(r"[^A-Za-z0-9]", "-", str(research_frontmatter.PROJECT_ROOT))
    return home / ".claude" / "projects" / slug / "memory"


def resolve_memory_dir(flag):
    """--memory-dir, else env RESEARCH_LINT_MEMORY_DIR, else the derived default."""
    if flag:
        return Path(flag)
    env = os.environ.get(MEMORY_DIR_ENV)
    if env:
        return Path(env)
    return default_memory_dir()


def memory_slugs(directory):
    """Slugs (file names minus .md) in the memory directory, or None when absent.

    Only os.listdir names are read; no memory file is ever opened.
    """
    if directory is None:
        return None
    try:
        if not directory.is_dir():
            return None
        return {name[:-3] for name in os.listdir(directory) if name.endswith(".md")}
    except OSError:
        return None


def _normal_version(text):
    return text[1:] if text[:1] in ("v", "V") else text


def load_pins(registry, root):
    """Read each pin from the repo. Returns ({name: {version, file}}, [unresolved names]).

    A pin file that is missing, unreadable or does not match skips that
    dependency (it is counted, never an error).
    """
    pins = {}
    unresolved = []
    for pin in registry["pins"]:
        try:
            text = (Path(root) / pin["file"]).read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError):
            unresolved.append(pin["name"])
            continue
        match = pin["pattern"].search(text)
        if not match or not VERSION_LITERAL.fullmatch(match.group(1) or ""):
            unresolved.append(pin["name"])
            continue
        pins[pin["name"]] = {"version": match.group(1), "file": pin["file"]}
    return pins, unresolved


def read_juce_pin(root):
    """The JUCE pin in <root>/.github/juce-version.txt (stripped, MAJOR.MINOR.PATCH),
    else None: a missing, unreadable or malformed pin file skips juce-version-stale."""
    try:
        pin = (Path(root) / JUCE_PIN_REL).read_text(encoding="utf-8").strip()
    except (OSError, UnicodeDecodeError):
        return None
    return pin if JUCE_PIN_PATTERN.match(pin) else None


class LintContext:
    """Per-run data the citation checks resolve against.

    root             repo root (--root)
    memory_slugs     set of memory slugs, or None when the memory dir is absent
    pins             {dependency name: {version, file}}
    pins_unresolved  names whose pin could not be read
    files            None (resolve against the filesystem under root) or a
                     set of repo-relative file paths (self-test samples)
    today            the run date (staleness), or None to skip date checks
    juce_pin         the JUCE pin (x.y.z), or None when unresolved
    strict           --strict: decides the exit and summary only, never what
                     a rule finds
    """

    def __init__(self, root=None, memory_slugs=None, pins=None, pins_unresolved=None, files=None,
                 today=None, juce_pin=None, strict=False):
        self.root = Path(root) if root is not None else None
        self.memory_slugs = memory_slugs
        self.pins = pins or {}
        self.pins_unresolved = list(pins_unresolved or [])
        self.files = None if files is None else set(files)
        self.today = today
        self.juce_pin = juce_pin
        self.strict = strict
        self._listing = {}

    def for_sample(self, context):
        """A copy with a self-test sample's context applied."""
        ctx = LintContext(self.root, self.memory_slugs, self.pins, self.pins_unresolved, self.files,
                          self.today, self.juce_pin)
        context = context or {}
        if "memory" in context:
            ctx.memory_slugs = context["memory"]
        if "pins" in context:
            ctx.pins = {name: {"version": v, "file": "sample context"} for name, v in context["pins"].items()}
        if "files" in context:
            ctx.files = set(context["files"])
        if "today" in context:
            ctx.today = context["today"]
        if "juce_pin" in context:
            ctx.juce_pin = context["juce_pin"]
        return ctx

    def _names(self, parts):
        """Exact-case entry names of the directory root/parts, or None when it is not one."""
        key = tuple(parts)
        if key not in self._listing:
            if self.files is not None:
                prefix = len(parts)
                names = {f.split("/")[prefix] for f in self.files
                         if f.split("/")[:prefix] == list(parts) and len(f.split("/")) > prefix}
                self._listing[key] = names or None
            else:
                try:
                    self._listing[key] = set(os.listdir(self.root.joinpath(*parts))) if self.root else None
                except OSError:
                    self._listing[key] = None
        return self._listing[key]

    def path_resolves(self, rel):
        """True when rel names an existing entry under root, matched component by
        component with exact case. '..' that would leave root is False before
        anything outside root is touched."""
        parts = []
        for comp in rel.split("/"):
            if comp in ("", "."):
                continue
            if comp == "..":
                if not parts:
                    return False
                parts.pop()
                continue
            names = self._names(parts)
            if names is None or comp not in names:
                return False
            parts.append(comp)
        return True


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
        self.excluded = set()      # body lines no pattern rule may match
        self.suppressions = []     # dicts: line, cls, rule, reason, covers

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


CAVEAT_SUFFIX = " (caveat nearby)"


def _fence_of(doc, lineno):
    """(opening line, closing line) of the fence holding lineno, or None."""
    if lineno not in doc.in_fence:
        return None
    for start, close in doc.fence_close.items():
        if start <= lineno <= close:
            return start, close
    return None


def _adjacent_prose(doc, edge, step):
    """Line numbers of the prose run directly beside a fence edge.

    Walks away from the fence edge (step -1 up, +1 down), skips the blank
    lines next to the fence, then takes the non-blank run up to the next
    blank line. It stops before another fence's line or a heading, so a
    caveat separated from the fence by either never reaches it.
    """
    n = edge + step
    last = len(doc.lines)
    while doc.body_start <= n <= last and not doc.lines[n - 1].strip():
        n += step
    run = []
    while doc.body_start <= n <= last:
        text = doc.lines[n - 1]
        if not text.strip() or n in doc.in_fence or ATX_HEADING.match(text):
            break
        run.append(n)
        n += step
    return run


def _caveat_lines(doc, lineno, window):
    """Body lines whose caveat match may downgrade the hit at lineno.

    A hit outside any fence reads every body line within +/-window. A hit
    inside a fence reads only its own fence and the prose run directly
    adjacent to it (above and below), still within +/-window: one Corrected
    callout covers the block it sits beside, not every hit in its window
    (27-REVIEW WR-07 residual).
    """
    lo = max(doc.body_start, lineno - window)
    hi = min(len(doc.lines), lineno + window)
    fence = _fence_of(doc, lineno)
    if fence is None:
        return range(lo, hi + 1)
    start, close = fence
    reach = set(range(start, close + 1))
    reach.update(_adjacent_prose(doc, start, -1))
    reach.update(_adjacent_prose(doc, close, +1))
    return sorted(n for n in reach if lo <= n <= hi)


def _caveated(doc, lineno, rule):
    """True when the rule's caveat or enclosing check downgrades the hit at lineno.

    caveat     a body line the hit can reach (_caveat_lines: +/-window for a
               hit outside fences; its own fence and the prose directly
               beside it, within the window, for a fenced hit) matches the
               pattern
    enclosing  the nearest body line at or above the hit matching the pattern
               also matches ok
    """
    caveat = rule.get("caveat")
    if caveat:
        if any(caveat["pattern"].search(html.unescape(doc.lines[n - 1]))
               for n in _caveat_lines(doc, lineno, caveat["window"])):
            return True
    enclosing = rule.get("enclosing")
    if enclosing:
        for n in range(lineno, doc.body_start - 1, -1):
            text = html.unescape(doc.lines[n - 1])
            if enclosing["pattern"].search(text):
                return bool(enclosing["ok"].search(text))
    return False


def run_pattern(doc, rule):
    """Findings of one pattern rule. A caveated hit is downgraded, never dropped."""
    found = []
    for lineno, text in doc.body():
        if lineno in doc.excluded:
            continue
        plain = html.unescape(text)
        if any(p.search(plain) for p in rule["compiled"]):
            finding = _finding(doc, lineno, rule)
            if _caveated(doc, lineno, rule):
                finding["severity"] = "info"
                finding["message"] += CAVEAT_SUFFIX
            found.append(finding)
    return found


def classify_suppressions(doc, registry):
    """D-01 / D-02: classify suppression lines outside fences and attach scopes.

    Each suppression is {line, cls, rule, reason, covers}; cls is 'honoured',
    'missing-reason', 'malformed' or 'unknown-rule'. Only honoured ones cover
    lines. Consecutive suppression lines stack onto the first following
    non-suppression line; when that line opens a fence the scope is the whole
    block, fence lines included. Every suppression line is excluded from
    pattern rules.
    """
    form = registry["forms"].get("suppression")
    if form is None:
        return
    stack = []
    for lineno, text in doc.body():
        stripped = text.strip()
        if lineno in doc.in_fence or not form["like"].search(stripped):
            if stack:
                if lineno in doc.fence_close:
                    covers = set(range(lineno, doc.fence_close[lineno] + 1))
                else:
                    covers = {lineno}
                for supp in stack:
                    if supp["cls"] == "honoured":
                        supp["covers"] = covers
                stack = []
            continue
        valid = form["valid"].match(stripped)
        bare = form["bare"].match(stripped)
        if valid and valid.group("reason").strip():
            rule_id = valid.group("rule")
            cls = "honoured" if rule_id in registry["ids"] else "unknown-rule"
            supp = {"line": lineno, "cls": cls, "rule": rule_id,
                    "reason": valid.group("reason"), "covers": set()}
        elif valid or bare:
            supp = {"line": lineno, "cls": "missing-reason",
                    "rule": (valid or bare).group("rule"), "reason": None, "covers": set()}
        else:
            supp = {"line": lineno, "cls": "malformed", "rule": None, "reason": None, "covers": set()}
        doc.suppressions.append(supp)
        doc.excluded.add(lineno)
        stack.append(supp)


def classify_forms(doc, registry):
    """D-07: callout lines outside fences, and the banner candidate when it is
    banner-shaped, are excluded from pattern rules.

    The banner exemption covers only the banner candidate (the first non-blank
    body line after the H1, before any '## ', as check_banner reads it); a
    banner-shaped line anywhere else is linted like prose (27-REVIEW IN-02).
    """
    forms = registry["forms"]
    banner = forms["banner"]["pattern"] if "banner" in EXCLUDED_FORMS and "banner" in forms else None
    others = [forms[name]["pattern"] for name in EXCLUDED_FORMS
              if name != "banner" and name in forms]
    if banner is not None:
        candidate = _banner_candidate(doc)
        if (candidate is not None and candidate not in doc.in_fence
                and banner.search(doc.lines[candidate - 1])):
            doc.excluded.add(candidate)
    if not others:
        return
    for lineno, text in doc.body():
        if lineno not in doc.in_fence and any(p.search(text) for p in others):
            doc.excluded.add(lineno)


def _suppression_finding(doc, supp, rule):
    finding = _finding(doc, supp["line"], rule)
    finding["message"] = rule["message"].replace("{rule}", supp["rule"] or "-")
    return finding


def _citation_lines(doc, fences=True):
    """Body lines a citation check reads: never a suppression line; fenced
    lines only when fences is True."""
    skip = {s["line"] for s in doc.suppressions}
    for lineno, text in doc.body():
        if lineno in skip or (not fences and lineno in doc.in_fence):
            continue
        yield lineno, text


def check_memory_slug(doc, rule, ctx, registry):
    """D-08 citations outside fences whose slug is not a memory file name."""
    if ctx.memory_slugs is None:
        return []
    form = registry["forms"]["memory_citation"]["pattern"]
    found = []
    for lineno, text in _citation_lines(doc, fences=False):
        if any(m.group("slug") not in ctx.memory_slugs for m in form.finditer(text)):
            found.append(_finding(doc, lineno, rule))
    return found


def check_memory_path(doc, rule, ctx, registry):
    """D-09: a body line naming the auto-memory directory by path."""
    return [_finding(doc, lineno, rule) for lineno, text in _citation_lines(doc)
            if any(p.search(text) for p in rule["compiled"])]


def _citation_finding(doc, lineno, rule, **values):
    finding = _finding(doc, lineno, rule)
    for key, value in values.items():
        finding["message"] = finding["message"].replace("{" + key + "}", str(value))
    return finding


def check_repo_path(doc, rule, ctx, registry):
    """D-09: backticked repo paths under a known root must resolve (prose and fences)."""
    roots = registry["repo_path_roots"]
    found = []
    for lineno, text in _citation_lines(doc):
        for m in BACKTICK_TOKEN.finditer(text):
            token = m.group(1)
            if (not token.startswith(roots) or PATH_PLACEHOLDER.intersection(token)
                    or any(s.search(token) for s in registry["repo_path_skip"])):
                continue
            rel = PATH_LINE_SUFFIX.sub("", token.split("#", 1)[0])
            if not ctx.path_resolves(rel):
                found.append(_citation_finding(doc, lineno, rule, path=token))
                break
    return found


def _name_regex(name):
    words = r"\s+".join(re.escape(w) for w in name.split())
    return re.compile(r"(?<![A-Za-z0-9_])" + words + r"(?![A-Za-z0-9_])", re.I)


def _dep_names(ctx, registry):
    """[(name or None, regex)]: pinned names, then unpinned names (None) that
    compete for attribution so their versions are never charged to a pin."""
    names = [(name, _name_regex(name)) for name in ctx.pins]
    pinned = {name.lower() for name in ctx.pins}
    names += [(None, _name_regex(other)) for other in registry["dep_unpinned_names"]
              if other.lower() not in pinned]
    return names


def _dep_window(doc, lineno, window):
    """The line itself, then up to window previous body lines of its paragraph.

    A line that starts a block (heading, list item, table row) looks at itself
    only; the look-back stops at a blank line and after a block-start line.
    """
    text = doc.lines[lineno - 1]
    out = [(lineno, text)]
    if BLOCK_START.match(text):
        return out
    for n in range(lineno - 1, max(doc.body_start, lineno - window) - 1, -1):
        prev = doc.lines[n - 1]
        if not prev.strip():
            break
        out.append((n, prev))
        if BLOCK_START.match(prev):
            break
    return out


def _attribute(names, window, pos):
    """(dependency, line text) a version literal at pos on window[0] belongs to.

    The nearest name before it on its own line (else the first after it),
    else the last name on the nearest window line. An unpinned name wins as
    None. (None, None) when no name is in the window.
    """
    for back, (_, text) in enumerate(window):
        hits = [(m.start(), i) for i, (_, regex) in enumerate(names) for m in regex.finditer(text)]
        if not hits:
            continue
        if back == 0:
            before = [h for h in hits if h[0] < pos]
            index = max(before)[1] if before else min(hits)[1]
        else:
            index = max(hits)[1]
        return names[index][0], text
    return None, None


def check_dep_version(doc, rule, ctx, registry):
    """D-09: a version literal near a pinned dependency's name must equal the pin,
    unless its line, or the line naming the dependency, states the pinned version."""
    if not ctx.pins:
        return []
    names = _dep_names(ctx, registry)
    found = []
    for lineno, text in _citation_lines(doc):
        literals = list(VERSION_LITERAL.finditer(text))
        if not literals:
            continue
        window = _dep_window(doc, lineno, registry["dep_window"])
        for lit in literals:
            dep, name_line = _attribute(names, window, lit.start())
            if dep is None:
                continue
            pin = ctx.pins[dep]
            want = _normal_version(pin["version"])
            stated = {m.group(1) for line in (text, name_line) for m in VERSION_LITERAL.finditer(line)}
            if lit.group(1) != want and want not in stated:
                found.append(_citation_finding(doc, lineno, rule, dep=dep, found=lit.group(0),
                                               pin=pin["version"], file=pin["file"]))
                break
    return found


def _frontmatter_line(doc, key):
    """Line of the frontmatter key `key:`, else 1."""
    pattern = re.compile(FRONTMATTER_KEY.format(re.escape(key)))
    for lineno in range(2, max(2, doc.body_start - 1)):
        if pattern.match(doc.lines[lineno - 1]):
            return lineno
    return 1


def _status(doc):
    """The doc's frontmatter status, or None (absent reads as current)."""
    status = (doc.frontmatter or {}).get("status")
    return None if status is None else str(status).strip()


def _scalar(value):
    """A frontmatter scalar as a plain string: str(), whitespace and quotes stripped."""
    return str(value).strip().strip("\"'")


def check_juce_version(doc, rule, ctx, registry):
    """LINT-03 / D-10: juce_version differs from the pin in .github/juce-version.txt."""
    value = (doc.frontmatter or {}).get("juce_version")
    if value is None or ctx.juce_pin is None:
        return []
    found = _scalar(value)
    if found == ctx.juce_pin:
        return []
    return [_citation_finding(doc, _frontmatter_line(doc, "juce_version"), rule,
                              found=found, pin=ctx.juce_pin)]


def check_age(doc, rule, ctx, registry):
    """D-10: last_verified more than params.max_age_days whole days before the run date."""
    verified = _as_date((doc.frontmatter or {}).get("last_verified"))
    if verified is None or ctx.today is None:
        return []
    days = (ctx.today - verified).days
    limit = rule["params"]["max_age_days"]
    line = _frontmatter_line(doc, "last_verified")
    if days < 0:  # 27 IN-04: a future stamp would otherwise read fresh forever
        future = dict(rule, message=rule["params"]["future_message"])
        return [_citation_finding(doc, line, future, date=verified.isoformat(), days=-days)]
    if days <= limit:
        return []
    return [_citation_finding(doc, line, rule,
                              date=verified.isoformat(), days=days, max_age_days=limit)]


def check_never_verified(doc, rule, ctx, registry):
    """D-11: no usable last_verified or no juce_version; one finding per doc at line 1."""
    fm = doc.frontmatter
    if fm is None:
        missing = ["frontmatter absent or invalid"]
    else:
        missing = []
        if fm.get("last_verified") is None:
            missing.append("last_verified missing")
        elif _as_date(fm.get("last_verified")) is None:
            missing.append("last_verified unparseable")
        if fm.get("juce_version") is None:
            missing.append("juce_version missing")
    if not missing:
        return []
    return [_citation_finding(doc, 1, rule, missing=", ".join(missing))]


STALENESS_RUNNERS = {
    "juce-version": check_juce_version,
    "age": check_age,
    "never-verified": check_never_verified,
}


def _h1_line(doc):
    """Line of the first body H1 outside fences, or None."""
    for lineno, text in doc.body():
        if lineno not in doc.in_fence and H1_LINE.match(text):
            return lineno
    return None


def _banner_word(status):
    """The banner Word for a status: first letter capitalised, hyphens kept."""
    return status[:1].upper() + status[1:]


def _banner_candidate(doc):
    """Line number of the banner candidate: the first non-blank body line after
    the H1 when it is not a '## ' line; None when there is no H1 or no such
    line. check_banner and classify_forms share this one definition."""
    h1 = _h1_line(doc)
    if h1 is None:
        return None
    for lineno in range(h1 + 1, len(doc.lines) + 1):
        text = doc.lines[lineno - 1]
        if text.strip():
            return None if H2_LINE.match(text) else lineno
    return None


def check_banner(doc, rule, ctx, registry):
    """D-05 / D-06: a non-current status needs its banner as the first non-blank
    line under the H1 (before any '##'); an absent or current status has none."""
    status = _status(doc)
    needs = status is not None and status != "current"
    h1 = _h1_line(doc)
    line = _banner_candidate(doc)
    candidate = doc.lines[line - 1] if line is not None else None
    match = registry["forms"]["banner"]["pattern"].search(candidate) if candidate else None
    problem = None
    if needs:
        word = _banner_word(status)
        if h1 is None:
            problem = f"status {status} needs a banner '> **Status: {word}** — ...' but the doc has no H1"
        elif match is None:
            problem = f"status {status} has no banner '> **Status: {word}** — ...' as the first line under the H1"
        elif match.group("word").lower() != status:
            problem = f"banner Word {match.group('word')} does not match status {status} (expected {word})"
        elif not MARKDOWN_LINK.search(candidate):
            problem = f"banner for status {status} has no markdown link pointer (superseded_by target or As Built)"
    elif match is not None:
        problem = f"banner '{match.group('word')}' on a doc whose status is {status or 'absent'} (current docs carry none)"
    if problem is None:
        return []
    return [_citation_finding(doc, h1 or 1, rule, problem=problem)]


def check_superseded_target(doc, rule, ctx, registry):
    """Every superseded_by entry must resolve under --root and not name the doc itself."""
    targets = (doc.frontmatter or {}).get("superseded_by")
    if targets is None:
        return []
    if not isinstance(targets, list):
        targets = [targets]
    bad = []
    for target in targets:
        rel = str(target).strip()
        if not rel or rel == doc.display or not ctx.path_resolves(rel):
            bad.append(rel or repr(target))
    if not bad:
        return []
    return [_citation_finding(doc, _h1_line(doc) or 1, rule, targets=", ".join(bad))]


FILE_RUNNERS = {
    "banner": check_banner,
    "superseded-target": check_superseded_target,
}


CITATION_RUNNERS = {
    "repo-path": check_repo_path,
    "memory-slug": check_memory_slug,
    "memory-path": check_memory_path,
    "dep-version": check_dep_version,
}


def lint_doc(doc, registry, active, ctx):
    """Return (findings, suppressed) for one doc over the active rules."""
    classify_suppressions(doc, registry)
    classify_forms(doc, registry)
    raw = []
    for rule in active:
        if rule["kind"] == "pattern":
            raw.extend(run_pattern(doc, rule))
        elif rule["kind"] == "citation":
            raw.extend(CITATION_RUNNERS[rule["check"]](doc, rule, ctx, registry))
        elif rule["kind"] == "staleness":
            if _status(doc) not in rule["skip_status"]:
                raw.extend(STALENESS_RUNNERS[rule["check"]](doc, rule, ctx, registry))
        elif rule["kind"] == "file":
            raw.extend(FILE_RUNNERS[rule["check"]](doc, rule, ctx, registry))

    # Honoured suppressions move covered findings of their rule to `suppressed`.
    seen = set()
    findings = []
    suppressed = []
    for f in raw:
        key = (f["line"], f["rule"])
        if key in seen:
            continue
        seen.add(key)
        cover = [s for s in doc.suppressions
                 if s["cls"] == "honoured" and s["rule"] == f["rule"] and f["line"] in s["covers"]]
        if cover:
            for s in cover:
                s["used"] = True
            suppressed.append({"path": f["path"], "line": f["line"], "rule": f["rule"],
                               "reason": cover[0]["reason"]})
        else:
            findings.append(f)

    # Suppression rules report at the suppression line itself.
    active_ids = {r["id"] for r in active}
    by_check = {r["check"]: r for r in active if r["kind"] == "suppression"}
    for supp in doc.suppressions:
        if supp["cls"] in by_check:
            findings.append(_suppression_finding(doc, supp, by_check[supp["cls"]]))
        elif (supp["cls"] == "honoured" and "unused" in by_check
              and supp["rule"] in active_ids and not supp.get("used")):
            findings.append(_suppression_finding(doc, supp, by_check["unused"]))
    return findings, suppressed


def sort_key(finding):
    return (finding["path"].encode("utf-8"), finding["line"], finding["rule"])


def is_downgraded(finding):
    """A reported finding a caveat or enclosing check downgraded to info."""
    return finding["severity"] == "info" and finding["message"].endswith(CAVEAT_SUFFIX)


def is_strict_failure(finding, rules_by_id):
    """D-05: a reported finding fails strict mode when its rule is strict and
    its reported severity is error or warn. Suppressed findings never reach
    here; a caveat-downgraded finding is info and never fails."""
    return rules_by_id[finding["rule"]]["strict"] and finding["severity"] in STRICT_SEVERITIES


# --------------------------------------------------------------------------
# Output
# --------------------------------------------------------------------------

def format_finding(f):
    line = f"{f['path']}:{f['line']}: {f['severity']} {f['rule']} {f['message']}"
    if f["memory"]:
        line += f" (memory: {f['memory']})"
    return line


def report(registry, active, documents, unreadable, findings, suppressed, json_path, ctx):
    findings = sorted(findings, key=sort_key)
    suppressed = sorted(suppressed, key=sort_key)
    counts = {}
    for rule in active:
        reported = sum(1 for f in findings if f["rule"] == rule["id"])
        hidden = sum(1 for s in suppressed if s["rule"] == rule["id"])
        counts[rule["id"]] = {"matched": reported + hidden, "suppressed": hidden, "reported": reported}
    by_sev = {sev: sum(1 for f in findings if f["severity"] == sev) for sev in SEVERITIES}
    rules_by_id = {r["id"]: r for r in registry["rules"]}
    strict_failures = sum(1 for f in findings if is_strict_failure(f, rules_by_id))
    downgraded = sum(1 for f in findings if is_downgraded(f))
    rc = EXIT_OK
    if ctx.strict:
        rc = EXIT_STRICT if strict_failures else (EXIT_CONFIG if unreadable else EXIT_OK)

    out = [format_finding(f) for f in findings]
    if ctx.strict:
        out.append(f"research-lint: strict mode ({strict_failures} strict failure(s), exit {rc})")
    else:
        out.append("research-lint: report mode (warn-only, exit 0)")
    out.append(f"  Documents linted: {documents}")
    if unreadable:
        out.append(f"  Documents unreadable: {unreadable}")
    out.append(f"  Findings: {len(findings)} (error {by_sev['error']}, "
               f"warn {by_sev['warn']}, info {by_sev['info']})")
    out.append(f"  Suppressed: {len(suppressed)}")
    memory_state = "absent" if ctx.memory_slugs is None else "present"
    out.append(f"  Memory dir: {memory_state}")
    out.append(f"  Pins unresolved: {len(ctx.pins_unresolved)}")
    out.append(f"  JUCE pin: {ctx.juce_pin or 'unresolved'}")
    if ctx.strict:
        out.append(f"  Strict failures: {strict_failures}")
        out.append(f"  Caveat-downgraded: {downgraded}")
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
                "memory_dir": memory_state,
                "pins_unresolved": len(ctx.pins_unresolved),
                "juce_pin": ctx.juce_pin,
            },
        }
        if ctx.strict:
            payload["summary"]["strict_failures"] = strict_failures
            payload["summary"]["caveat_downgraded"] = downgraded
        try:
            with open(json_path, "w", encoding="utf-8") as f:
                json.dump(payload, f, indent=2, sort_keys=True, ensure_ascii=False)
                f.write("\n")
        except OSError as err:
            fail(f"cannot write --json file {json_path}: {first_line(err)}")
    return rc


# --------------------------------------------------------------------------
# Modes
# --------------------------------------------------------------------------

def self_test(registry):
    """Run every rule's samples as in-memory docs with all rules active.

    Hermetic: the base context has no memory directory, no run date and no
    JUCE pin; a sample's context supplies what it needs, so the run never
    reads the developer's memory dir, the clock or the repo's pin file.

    Strict (D-05 / PD-7): a strict rule's first bad sample must yield at least
    one strict failure of that rule; no sample of a non-strict rule may yield
    a strict failure of that rule.
    """
    rules = registry["rules"]
    rules_by_id = {r["id"]: r for r in rules}
    base = LintContext(files=())
    failures = []
    bad_caught = 0
    good_clean = 0
    caveated = 0
    for rule in rules:
        for side in ("bad", "good"):
            for n, sample in enumerate(rule["samples"][side], 1):
                name = f"{side}-{n}"
                doc = DocModel(f"selftest/{rule['id']}/{name}.md", sample["text"])
                findings, _ = lint_doc(doc, registry, rules, base.for_sample(sample["context"]))
                hits = [f for f in findings if f["rule"] == rule["id"]]
                failing = [f for f in hits if is_strict_failure(f, rules_by_id)]
                if rule["strict"] and side == "bad" and n == 1 and not failing:
                    failures.append(f"FAIL {rule['id']} {name}: strict rule, no strict failure")
                elif not rule["strict"] and failing:
                    lines = ", ".join(str(f["line"]) for f in failing)
                    failures.append(f"FAIL {rule['id']} {name}: non-strict rule, strict failure at line {lines}")
                # 29 D-35: a bad sample must stay loud. When every finding of
                # its rule is caveat-downgraded, a too-wide caveat is clearing
                # the defect the sample exists to prove (27-REVIEW WR-05/WR-06).
                downgraded = [f for f in hits
                              if f["severity"] == "info" and f["message"].endswith(CAVEAT_SUFFIX)]
                if side == "bad" and not hits:
                    failures.append(f"FAIL {rule['id']} {name}: no {rule['id']} finding")
                elif side == "bad" and len(downgraded) == len(hits):
                    lines = ", ".join(str(f["line"]) for f in hits)
                    failures.append(f"FAIL {rule['id']} {name}: only downgraded findings (line {lines})")
                elif side == "good" and hits:
                    lines = ", ".join(str(f["line"]) for f in hits)
                    failures.append(f"FAIL {rule['id']} {name}: unexpected finding at line {lines}")
                elif side == "bad":
                    bad_caught += 1
                else:
                    good_clean += 1
        for n, sample in enumerate(rule["samples"].get("caveat", []), 1):
            doc = DocModel(f"selftest/{rule['id']}/caveat-{n}.md", sample["text"])
            findings, _ = lint_doc(doc, registry, rules, base.for_sample(sample["context"]))
            hits = [f for f in findings if f["rule"] == rule["id"]]
            if not rule["strict"] and any(is_strict_failure(f, rules_by_id) for f in hits):
                failures.append(f"FAIL {rule['id']} caveat-{n}: non-strict rule, strict failure")
            loud = [f for f in hits if f["severity"] != "info" or not f["message"].endswith(CAVEAT_SUFFIX)]
            if not hits:
                failures.append(f"FAIL {rule['id']} caveat-{n}: no {rule['id']} finding (a caveat downgrades, never drops)")
            elif loud:
                lines = ", ".join(str(f["line"]) for f in loud)
                failures.append(f"FAIL {rule['id']} caveat-{n}: not downgraded at line {lines}")
            else:
                caveated += 1
    form_count = 0
    for name, form in registry["forms"].items():
        for side in ("good", "bad"):
            for n, sample in enumerate(form["samples"][side], 1):
                text = sample["text"]
                form_count += 1
                if name == "suppression":
                    m = form["valid"].match(text.strip())
                    matched = bool(m and m.group("reason").strip())
                else:
                    matched = bool(form["pattern"].search(text))
                if side == "good" and not matched:
                    failures.append(f"FAIL form {name} good-{n}: does not match")
                elif side == "bad" and matched:
                    failures.append(f"FAIL form {name} bad-{n}: matches")
    for line in failures:
        print(line)
    print(f"Self-test: {len(rules)} rules, {bad_caught} bad caught, "
          f"{good_clean} good clean, {caveated} caveat downgraded, {form_count} form samples")
    return EXIT_CONFIG if failures else EXIT_OK


def list_rules(registry):
    for rule in registry["rules"]:
        print(f"{rule['id']} {rule['kind']} {rule['severity']} "
              f"{rule['anchor'] or '-'} {rule['memory'] or '-'} "
              f"{'strict' if rule['strict'] else 'report'}")
    return EXIT_OK


def list_anchors(registry):
    for hub in registry["hubs"]:
        for anchor in hub["anchors"]:
            print(f"{anchor} {hub['file']}")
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


def lint_run(registry, active, root, paths, json_path, ctx):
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
        doc_findings, doc_suppressed = lint_doc(DocModel(shown, text), registry, active, ctx)
        findings.extend(doc_findings)
        suppressed.extend(doc_suppressed)
    return report(registry, active, documents, unreadable, findings, suppressed, json_path, ctx)


class _Parser(argparse.ArgumentParser):
    def error(self, message):
        self.print_usage(sys.stderr)
        fail(message)


def main(argv=None):
    parser = _Parser(description="Drift-guard lint for research/ docs (rules in research-lint-rules.yaml).")
    parser.add_argument("paths", nargs="*", help="docs to lint (default: every non-README .md under ROOT/research)")
    parser.add_argument("--root", default=str(research_frontmatter.PROJECT_ROOT),
                        help="repo root holding research/ (default: this repo)")
    parser.add_argument("--rules", default=str(DEFAULT_RULES), help="rules registry YAML")
    parser.add_argument("--only", help="comma-separated rule ids to run")
    parser.add_argument("--json", dest="json_path", metavar="FILE", help="also write the JSON report to FILE")
    parser.add_argument("--memory-dir", metavar="DIR",
                        help=f"memory directory for D-08 slug checks (default: env {MEMORY_DIR_ENV}, "
                             "else this repo's auto-memory dir; absent = check skipped)")
    parser.add_argument("--today", metavar="YYYY-MM-DD",
                        help="run date for the staleness rules (default: the system date)")
    parser.add_argument("--strict", action="store_true",
                        help="exit 2 when a reported finding of a strict rule is error or warn (D-05)")
    parser.add_argument("--self-test", action="store_true", help="run every rule's bad/good samples")
    parser.add_argument("--list-rules", action="store_true", help="print the registered rules")
    parser.add_argument("--list-anchors", action="store_true",
                        help="print the reserved hub anchors as '<anchor-id> <hub-file>'")
    args = parser.parse_args(argv)
    today = date.today()
    if args.today is not None:
        today = _as_date(args.today)
        if today is None:
            fail("--today must be YYYY-MM-DD")

    try:
        registry = load_registry(args.rules)
        if args.self_test:
            return self_test(registry)
        if args.list_rules:
            return list_rules(registry)
        if args.list_anchors:
            return list_anchors(registry)
        active = registry["rules"]
        if args.only is not None:  # 27 IN-03: --only "" is a usage error, not every rule
            wanted = [i.strip() for i in args.only.split(",") if i.strip()]
            known = {r["id"] for r in active}
            unknown = [i for i in wanted if i not in known]
            if unknown or not wanted:
                raise ConfigError(f"--only names unknown rule id {unknown[0] if unknown else '(none)'}")
            active = [r for r in active if r["id"] in wanted]
        root = Path(args.root)
        pins, unresolved = load_pins(registry, root)
        ctx = LintContext(root, memory_slugs(resolve_memory_dir(args.memory_dir)), pins, unresolved,
                          today=today, juce_pin=read_juce_pin(root), strict=args.strict)
        return lint_run(registry, active, root, args.paths, args.json_path, ctx)
    except ConfigError as err:
        fail(str(err))


if __name__ == "__main__":
    sys.exit(main())
