#!/usr/bin/env python3
"""Phase 29 per-plan acceptance gate (29-01 <gate_spec>; D-38, D-40, D-08, D-33).

Usage:
    python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-NN [--only research/<doc>.md ...]
    python3 .../29-gate.py --plan 29-NN --list
    python3 .../29-gate.py --plan 29-NN --render-class-table
    python3 .../29-gate.py --all-plans

Ownership comes only from 29-MANIFEST.md: a plan's docs are its rows whose Edit
types is not `no-edit` and whose path ends `.md` (for `orch`, the three hub rows,
whatever their Edit types); research/README.md is never checked.

What a PASS claims, per doc:
  G1  frontmatter validates (validate-research-frontmatter.py; READMEs in-process)
  G2  research-lint reports no error, no warn other than the three staleness
      rules, no staleness finding on a current / status-less doc, no unused
      suppression
  G3  a `status:` line holds one of the seven non-needs-fix values (a value
      other than the manifest's proposed status is a NOTE, not a FAIL)
  G4  a non-current doc has stale_reason (superseded: superseded_by) and ends
      with `## As Built` whose first line is `Verified <date> at <sha>.`
  G5  a current doc has last_verified >= 2026-11-18 and juce_version == the pin
  G6  every `> **Corrected` callout has the README form, the right hub file for
      its anchor prefix, `../` exactly when the doc is in a subdirectory, and a
      reserved anchor (research-lint.py --list-anchors)
  G7  a `created:` line added since 8f348be1 equals the first-commit date
  G8  every `plugins:` entry is a PLUGINS.md name
  G9  `summary` does not start with `[` or `Status`
  G10 every 29-FACT-HITS.tsv row of the doc has exactly one row in the plan's
      29-NN-FACT-CLASS.tsv with a valid class and an action; a hit line removed
      since 8f348be1 is classed current claim / instruction, and no historical
      hit line is removed
  G11 (report only) the D-08 token scan: SCAN lines compare a git grep of each
      pattern rule's token with the lint's findings and suppressions

What it does NOT claim: that a doc's content is right (claim-check P5 is the
plan's own work), that a code snippet compiles, that a banner reason is true,
that an As Built table is complete, or anything about docs the plan does not
own. G11 never fails. Stdlib + PyYAML; no network; never writes inside
research/ (the lint's JSON report goes to a temp dir).

Output: PASS / FAIL / NOTE / SCAN lines, then
`SUMMARY plan=<id> docs=<n> fails=<k>`. Exit 0 iff no FAIL, 1 otherwise, 2 on a
usage error.
"""
import argparse
import csv
import datetime
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

import yaml

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
MANIFEST = HERE / "29-MANIFEST.md"
HITS = HERE / "29-FACT-HITS.tsv"
LINT = ROOT / ".claude" / "scripts" / "research-lint.py"
VALIDATOR = ROOT / ".claude" / "hooks" / "validators" / "validate-research-frontmatter.py"
PIN_FILE = ROOT / ".github" / "juce-version.txt"
PLUGINS_MD = ROOT / "PLUGINS.md"
FIXTURE_SHA = "8f348be1"
MIN_VERIFIED = datetime.date(2026, 11, 18)

EXIT_OK, EXIT_FAIL, EXIT_USAGE = 0, 1, 2
STATUSES = ("current", "as-built-noted", "plan-unbuilt", "stale", "historical", "snapshot", "superseded")
STALENESS_RULES = {"never-verified", "juce-version-stale", "age-stale"}
CLASSES = {"historical", "current claim", "instruction"}
HUB_FOR_PREFIX = {"rt": "juce8-realtime-safety-traps", "lic": "agpl-licensing-dependencies", "host": "host-format-quirks"}
CALLOUT = re.compile(
    r"^> \*\*Corrected \d{4}-\d{2}-\d{2}\*\* — .+\. See \[((rt|lic|host)-[a-z0-9-]+)\]"
    r"\((\.\./)?(juce8-realtime-safety-traps|agpl-licensing-dependencies|host-format-quirks)\.md#\1\)\.$"
)
AS_BUILT_FIRST = re.compile(r"^Verified \d{4}-\d{2}-\d{2} at `[0-9a-f]{7,12}`\.$")
FENCE = re.compile(r"^ {0,3}(`{3,}|~{3,})")
MANIFEST_ROW = re.compile(
    r"^\| `(research/[^`]+)` \| ([^|]+?) \| ([^|]+?) \| ([^|]*?) \| ([^|]*?) \| ([^|]+?) \| ([^|]+?) \|$"
)
SCAN_TOKENS = [
    ("latency-override", r"getLatencySamples"),
    ("setlatency-outside-processor", r"setLatencySamples *\("),
    ("latency-int-cast", r"getLatencyInSamples"),
    ("drywet-default-ctor", r"DryWetMixer"),
    ("iir-default-ctor", r"IIR::Filter"),
    ("coeffs-make-rt", r"Coefficients[^:]{0,20}::make"),
    ("stock-synthesiser", r"Synthesiser"),
    ("oversampler-no-chunk", r"processSamplesUp|Oversampling"),
]


class UsageError(Exception):
    pass


# ---------------------------------------------------------------- inputs

def git(*args, check=True):
    proc = subprocess.run(["git", "-C", str(ROOT), *args], capture_output=True, text=True)
    if check and proc.returncode != 0:
        raise RuntimeError(f"git {' '.join(args)} failed: {proc.stderr.strip()}")
    return proc.stdout


def load_manifest():
    if not MANIFEST.is_file():
        raise UsageError(f"manifest not found: {MANIFEST}")
    text = MANIFEST.read_text(encoding="utf-8")
    if "| File | Cluster | Plan | Audit rows | Lint E/W/I | Proposed status | Edit types |" not in text:
        raise UsageError("manifest header '| File | Cluster | Plan | ...' not found")
    rows = []
    for line in text.splitlines():
        m = MANIFEST_ROW.match(line)
        if m:
            path, cluster, plan, _audit, _lint, status, edits = (g.strip() for g in m.groups())
            rows.append({"path": path, "cluster": cluster, "plan": plan, "status": status, "edits": edits})
    if not rows:
        raise UsageError("manifest holds no ownership rows")
    return rows


def plan_ids(rows):
    ids = sorted({r["plan"] for r in rows if r["plan"] != "orch"})
    return ids + ["orch"]


def owned_docs(rows, plan):
    out = []
    for r in rows:
        if r["plan"] != plan or not r["path"].endswith(".md") or r["path"] == "research/README.md":
            continue
        if plan != "orch" and r["edits"] == "no-edit":
            continue
        out.append(r)
    return out


def load_hits():
    hits = {}
    with open(HITS, encoding="utf-8", newline="") as fh:
        reader = csv.DictReader(fh, delimiter="\t", quoting=csv.QUOTE_NONE)
        for row in reader:
            hits.setdefault(row["path"], []).append(row)
    return hits


def class_file(plan):
    return HERE / f"{plan}-FACT-CLASS.tsv"


def load_classes(plan):
    path = class_file(plan)
    if not path.is_file():
        return None
    with open(path, encoding="utf-8", newline="") as fh:
        reader = csv.DictReader(fh, delimiter="\t", quoting=csv.QUOTE_NONE)
        need = {"path", "line_8f348be1", "col", "type", "match", "class", "action"}
        if not need.issubset(reader.fieldnames or []):
            raise ValueError(f"{path.name}: header must hold {sorted(need)}")
        return list(reader)


def read_frontmatter(text):
    m = re.match(r"^---\n(.*?)\n---", text, re.S)
    if not m:
        return None, None, 0
    raw = m.group(1)
    try:
        data = yaml.safe_load(raw)
    except yaml.YAMLError:
        data = None
    return (data if isinstance(data, dict) else None), raw, raw.count("\n") + 2


def fm_line(raw, key):
    if raw is None:
        return None
    m = re.search(rf"(?m)^{re.escape(key)}:[ \t]*(.*)$", raw)
    return None if m is None else m.group(1).strip().strip('"').strip("'")


# ---------------------------------------------------------------- checks

class Report:
    def __init__(self):
        self.fails = 0

    def ok(self, check, path):
        print(f"PASS {check} {path}")

    def fail(self, check, path, reason):
        self.fails += 1
        print(f"FAIL {check} {path}: {reason}")

    def note(self, text):
        print(f"NOTE {text}")


def g1_validator(rep, row, text):
    path = row["path"]
    if Path(path).name == "README.md":
        if not text.startswith("---\n"):
            if any(code.startswith("fm") for code in re.split(r"[,\s]+", row["edits"])):
                rep.fail("G1", path, "README has no frontmatter but its Edit types include fm")
            else:
                rep.ok("G1", path)
            return
        sys.path.insert(0, str(ROOT / ".claude" / "scripts"))
        import research_frontmatter as rf  # noqa: E402
        data, reason = rf.parse_frontmatter_text(text)
        if data is None:
            rep.fail("G1", path, reason)
            return
        schema = rf.load_schema()
        _entry, errors = rf.build_entry(path, data, schema)
        if errors:
            rep.fail("G1", path, "; ".join(errors))
        else:
            rep.ok("G1", path)
        return
    proc = subprocess.run([sys.executable, str(VALIDATOR), path], cwd=ROOT, capture_output=True, text=True)
    if proc.returncode != 0:
        msg = (proc.stderr.strip() or proc.stdout.strip()).replace("\n", " | ")
        rep.fail("G1", path, f"validator exit {proc.returncode}: {msg[:300]}")
    else:
        rep.ok("G1", path)


def run_lint(paths):
    with tempfile.TemporaryDirectory() as tmp:
        out = os.path.join(tmp, "lint.json")
        proc = subprocess.run([sys.executable, str(LINT), "--json", out, *paths], cwd=ROOT,
                              capture_output=True, text=True)
        if proc.returncode != 0 or not os.path.exists(out):
            raise RuntimeError(f"research-lint.py exited {proc.returncode}: {proc.stderr.strip()[:300]}")
        with open(out, encoding="utf-8") as fh:
            return json.load(fh)


def g2_lint(rep, row, status, findings):
    path = row["path"]
    bad = []
    for f in findings:
        rule, sev = f["rule"], f["severity"]
        if sev == "error":
            bad.append(f"{f['line']} error {rule}")
        elif sev == "warn" and rule not in STALENESS_RULES:
            bad.append(f"{f['line']} warn {rule}")
        elif rule in STALENESS_RULES and status in (None, "current"):
            bad.append(f"{f['line']} {sev} {rule} on a {status or 'status-less'} doc")
        elif rule == "suppression-unused":
            bad.append(f"{f['line']} {sev} {rule}")
    if bad:
        rep.fail("G2", path, "; ".join(bad))
    else:
        rep.ok("G2", path)


def g3_status(rep, row, status):
    path = row["path"]
    if status is None:
        rep.fail("G3", path, "no status: line")
        return False
    if status not in STATUSES:
        rep.fail("G3", path, f"status {status!r} is not one of {', '.join(STATUSES)}")
        return False
    proposed = row["status"]
    if proposed in STATUSES and proposed != status:
        rep.note(f"status-changed {path} {proposed} -> {status}")
    rep.ok("G3", path)
    return True


def h2_headings(lines):
    in_fence, out = None, []
    for i, line in enumerate(lines):
        m = FENCE.match(line)
        if m:
            tok = m.group(1)
            if in_fence is None:
                in_fence = tok
            elif tok[0] == in_fence[0] and len(tok) >= len(in_fence) and line.strip() == tok:
                in_fence = None
            continue
        if in_fence is None and line.startswith("## "):
            out.append(i)
    return out


def g4_noncurrent(rep, row, status, raw, lines):
    path = row["path"]
    problems = []
    if not fm_line(raw, "stale_reason"):
        problems.append("no stale_reason")
    if status == "superseded" and not fm_line(raw, "superseded_by"):
        problems.append("superseded without superseded_by")
    heads = h2_headings(lines)
    if not heads or lines[heads[-1]].rstrip() != "## As Built":
        problems.append("`## As Built` is missing or not the last ## heading")
    else:
        first = next((l.rstrip() for l in lines[heads[-1] + 1:] if l.strip()), "")
        if not AS_BUILT_FIRST.match(first):
            problems.append(f"As Built first line {first[:80]!r} is not 'Verified <date> at `<sha>`.'")
    if problems:
        rep.fail("G4", path, "; ".join(problems))
    else:
        rep.ok("G4", path)


def g5_current(rep, row, data, raw, pin):
    path = row["path"]
    problems = []
    lv = (data or {}).get("last_verified")
    try:
        lv_date = lv if isinstance(lv, datetime.date) else datetime.date.fromisoformat(str(lv))
        if lv_date < MIN_VERIFIED:
            problems.append(f"last_verified {lv_date} < {MIN_VERIFIED}")
    except (TypeError, ValueError):
        problems.append(f"last_verified {lv!r} is not a date")
    jv = fm_line(raw, "juce_version")
    if jv != pin:
        problems.append(f"juce_version {jv!r} != pin {pin}")
    if problems:
        rep.fail("G5", path, "; ".join(problems))
    else:
        rep.ok("G5", path)


def g6_callouts(rep, row, lines, anchors):
    path = row["path"]
    in_sub = path.count("/") > 1
    problems = []
    for n, line in enumerate(lines, 1):
        if not line.startswith("> **Corrected"):
            continue
        m = CALLOUT.match(line.rstrip("\n"))
        if not m:
            problems.append(f"{n} not the README callout form")
            continue
        anchor, prefix, up, hub = m.group(1), m.group(2), m.group(3), m.group(4)
        if HUB_FOR_PREFIX[prefix] != hub:
            problems.append(f"{n} {anchor} links {hub}.md, expected {HUB_FOR_PREFIX[prefix]}.md")
        if bool(up) != in_sub:
            problems.append(f"{n} '../' {'missing' if in_sub else 'present'} for a doc {'in' if in_sub else 'outside'} a subdirectory")
        if anchor not in anchors:
            problems.append(f"{n} anchor {anchor} is not reserved")
    if problems:
        rep.fail("G6", path, "; ".join(problems))
    else:
        rep.ok("G6", path)


def g7_created(rep, row):
    path = row["path"]
    diff = git("diff", FIXTURE_SHA, "--", path)
    added = [l[len("+created:"):].strip().strip('"').strip("'") for l in diff.splitlines() if l.startswith("+created:")]
    if not added:
        rep.ok("G7", path)
        return
    first = git("log", "--diff-filter=A", "--follow", "--format=%as", "--", path).split()
    expect = first[-1] if first else None
    wrong = [v for v in added if v != expect]
    if wrong:
        rep.fail("G7", path, f"added created {wrong[0]} != first-commit date {expect}")
    else:
        rep.ok("G7", path)


def g8_plugins(rep, row, data, names):
    path = row["path"]
    plugins = (data or {}).get("plugins") or []
    if not isinstance(plugins, list):
        rep.fail("G8", path, "plugins is not a list")
        return
    unknown = [p for p in plugins if p not in names]
    if unknown:
        rep.fail("G8", path, f"not in PLUGINS.md: {', '.join(map(str, unknown))}")
    else:
        rep.ok("G8", path)


def g9_summary(rep, row, data):
    path = row["path"]
    summary = str((data or {}).get("summary") or "")
    if summary.startswith("[") or summary.startswith("Status"):
        rep.fail("G9", path, f"summary starts with a status prefix: {summary[:40]!r}")
    else:
        rep.ok("G9", path)


def removed_old_lines(path):
    diff = git("diff", "-U0", FIXTURE_SHA, "--", path)
    removed = set()
    for line in diff.splitlines():
        m = re.match(r"^@@ -(\d+)(?:,(\d+))? \+\d+(?:,\d+)? @@", line)
        if m:
            start, count = int(m.group(1)), int(m.group(2) if m.group(2) is not None else 1)
            removed.update(range(start, start + count))
    return removed


def g10_classes(rep, row, hits, classes, plan):
    path = row["path"]
    rows = hits.get(path, [])
    if not rows:
        rep.ok("G10", path)
        return
    if classes is None:
        rep.fail("G10", path, f"{len(rows)} hit rows but {class_file(plan).name} does not exist")
        return
    key = lambda r: (r["path"], r["line_8f348be1"], r["col"], r["type"], r["match"])  # noqa: E731
    by_key = {}
    for c in classes:
        if c["path"] == path:
            by_key.setdefault(key(c), []).append(c)
    problems = []
    removed = removed_old_lines(path)
    hit_keys = {key(h) for h in rows}
    for h in rows:
        found = by_key.get(key(h), [])
        if len(found) != 1:
            problems.append(f"{h['line_8f348be1']}:{h['col']} {h['type']} {h['match']} has {len(found)} class rows")
            continue
        c = found[0]
        cls, action = c["class"].strip(), c["action"].strip()
        if cls not in CLASSES:
            problems.append(f"{h['line_8f348be1']}:{h['col']} class {cls!r} invalid")
        if not action:
            problems.append(f"{h['line_8f348be1']}:{h['col']} empty action")
        line_no = int(h["line_8f348be1"])
        if line_no in removed and cls == "historical":
            problems.append(f"{line_no}:{h['col']} historical hit line was removed or changed")
    stray = [k for k in by_key if k not in hit_keys]
    if stray:
        problems.append(f"{len(stray)} class rows match no hit row")
    if problems:
        rep.fail("G10", path, "; ".join(problems[:12]) + (f"; +{len(problems) - 12} more" if len(problems) > 12 else ""))
    else:
        rep.ok("G10", path)


def g11_scan(docs, lint):
    paths = [d["path"] for d in docs]
    for rule, token in SCAN_TOKENS:
        out = git("grep", "-n", "-E", token, "--", *paths, check=False) if paths else ""
        grep_hits = set()
        for line in out.splitlines():
            p, n, _rest = line.split(":", 2)
            grep_hits.add((p, int(n)))
        found = {(f["path"], f["line"]) for f in lint["findings"] if f["rule"] == rule and f["path"] in paths}
        supp = {(s["path"], s["line"]) for s in lint.get("suppressed", []) if s["rule"] == rule and s["path"] in paths}
        unexplained = sorted(grep_hits - found - supp)
        cell = ",".join(f"{p}:{n}" for p, n in unexplained) or "-"
        print(f"SCAN {rule} grep={len(grep_hits)} lint={len(found)} suppressed={len(supp)} unexplained={cell}")


# ---------------------------------------------------------------- driver

def check_plan(plan, rows, only, hits, anchors, pin, plugin_names):
    docs = owned_docs(rows, plan)
    rep = Report()
    if only:
        owned = {d["path"] for d in docs}
        for p in only:
            if p not in owned:
                rep.fail("OWN", p, f"not owned by plan {plan}")
        docs = [d for d in docs if d["path"] in set(only)]
    try:
        classes = load_classes(plan)
    except ValueError as e:
        rep.fail("G10", class_file(plan).name, str(e))
        classes = []
    lint = run_lint([d["path"] for d in docs]) if docs else {"findings": [], "suppressed": []}
    for d in docs:
        path = d["path"]
        full = ROOT / path
        if not full.is_file():
            rep.fail("EXIST", path, "file not found")
            continue
        text = full.read_text(encoding="utf-8")
        lines = text.split("\n")
        data, raw, _fm_lines = read_frontmatter(text)
        status = fm_line(raw, "status")
        g1_validator(rep, d, text)
        g2_lint(rep, d, status, [f for f in lint["findings"] if f["path"] == path])
        if g3_status(rep, d, status):
            if status == "current":
                g5_current(rep, d, data, raw, pin)
            else:
                g4_noncurrent(rep, d, status, raw, lines)
        g6_callouts(rep, d, lines, anchors)
        g7_created(rep, d)
        g8_plugins(rep, d, data, plugin_names)
        g9_summary(rep, d, data)
        g10_classes(rep, d, hits, classes, plan)
    g11_scan(docs, lint)
    print(f"SUMMARY plan={plan} docs={len(docs)} fails={rep.fails}")
    return rep.fails


def render_class_table(plan):
    classes = load_classes(plan)
    if classes is None:
        print(f"NOTE {class_file(plan).name} does not exist")
        return EXIT_FAIL
    print("| Path | Line (8f348be1) | Col | Type | Match | Class | Action |")
    print("|---|---|---|---|---|---|---|")
    counts = {}
    for c in classes:
        counts[c["class"]] = counts.get(c["class"], 0) + 1
        cells = [f"`{c['path']}`", c["line_8f348be1"], c["col"], c["type"], f"`{c['match']}`", c["class"],
                 c["action"].replace("|", "\\|")]
        print("| " + " | ".join(cells) + " |")
    print("")
    print("Counts: " + ", ".join(f"{k} {v}" for k, v in sorted(counts.items())) + f"; total {len(classes)}")
    return EXIT_OK


def main(argv=None):
    ap = argparse.ArgumentParser(description="Phase 29 per-plan acceptance gate")
    ap.add_argument("--plan", help="a Plan value from 29-MANIFEST.md (29-02..29-23 or orch)")
    ap.add_argument("--only", action="append", default=[], help="check only this owned doc (repeatable)")
    ap.add_argument("--list", action="store_true", help="print the plan's owned docs")
    ap.add_argument("--render-class-table", action="store_true", help="print the plan's FACT-CLASS table")
    ap.add_argument("--all-plans", action="store_true", help="every cluster plan, then orch")
    args = ap.parse_args(argv)
    try:
        rows = load_manifest()
        ids = plan_ids(rows)
        if args.all_plans == bool(args.plan):
            raise UsageError("give exactly one of --plan or --all-plans")
        if args.plan and args.plan not in ids:
            raise UsageError(f"unknown plan {args.plan!r}; known: {', '.join(ids)}")
        if args.list:
            for d in owned_docs(rows, args.plan):
                print(d["path"])
            return EXIT_OK
        if args.render_class_table:
            return render_class_table(args.plan)
    except UsageError as e:
        print(f"usage error: {e}", file=sys.stderr)
        return EXIT_USAGE
    hits = load_hits()
    anchors = {l.split()[0] for l in subprocess.run(
        [sys.executable, str(LINT), "--list-anchors"], cwd=ROOT, capture_output=True, text=True, check=True
    ).stdout.splitlines() if l.strip()}
    pin = PIN_FILE.read_text(encoding="utf-8").strip()
    plugin_names = {cells.split("|")[1].strip() for cells in PLUGINS_MD.read_text(encoding="utf-8").splitlines()
                    if cells.startswith("| O-")}
    plans = ids if args.all_plans else [args.plan]
    total = 0
    for plan in plans:
        total += check_plan(plan, rows, args.only, hits, anchors, pin, plugin_names)
    if args.all_plans:
        print(f"SUMMARY all-plans plans={len(plans)} fails={total}")
    return EXIT_OK if total == 0 else EXIT_FAIL


if __name__ == "__main__":
    sys.exit(main())
