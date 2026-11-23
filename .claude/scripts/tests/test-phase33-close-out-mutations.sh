#!/usr/bin/env bash
# Phase 33 gate mutation sweep (33-01, class B mutants extended by 33-02, class R added by 33-16, class S by 33-17, its touched-set controls and class H by 33-18, class C by 33-19, its CHECK 16 part by 33-20, classes E1 and E3 by 33-22; D-22 "a negative control per assertion class, with a mutations companion").
#
# Usage:
#   bash .claude/scripts/tests/test-phase33-close-out-mutations.sh
#
# WHAT IT CLAIMS
#   Every listed predicate of the Phase 33 gate (test-phase33-close-out.sh) is killed by one of its controls: with
#   any one predicate neutralised, the gate's --controls-only run exits 1 with a "FAILED:" footer.
#   * Extraction: the python between the gate's `exec python3 -I - "$ROOT" "$@" <<'PY'` line and the next line that
#     is exactly `PY`; the unmutated extraction run with --controls-only must exit 0 and end "PASS (0 skipped)".
#   * Fixed literal replacements (MUTANTS below). Each old string must occur exactly once in the extraction.
#   A mutant is killed only when it exits 1 and its last non-empty stdout line starts with "FAILED:".
#
# WHAT IT DOES NOT CLAIM
#   * That a control is the only one able to kill its predicate; only that each listed predicate has a live one.
#   * Mutations other than the listed ones (an off-by-one in a bound, a reordered branch) are out of scope.
#
# Read-only on the tree: the extraction and every mutant live under tempfile.mkdtemp() and are removed at exit;
# every child runs with every GIT_* variable removed from its environment. stdlib only; no network.
# Exit 0 = all mutants killed, 1 = a mutant survived or broke (or the baseline failed), 2 = setup error.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
cd "$ROOT" || exit 1
exec python3 -I - "$ROOT" "$@" <<'PY'
import atexit, concurrent.futures, os, shutil, subprocess, sys, tempfile

root = sys.argv[1]
os.chdir(root)
if sys.argv[2:]:
    print("usage: test-phase33-close-out-mutations.sh  (takes no arguments)", file=sys.stderr)
    sys.exit(2)
GATE = ".claude/scripts/tests/test-phase33-close-out.sh"
START = 'exec python3 -I - "$ROOT" "$@" <<\'PY\''
TIMEOUT = 180
FLOOR = 3

try:
    with open(GATE, encoding="utf-8") as f:
        gate_lines = f.read().split("\n")
except OSError as e:
    print("setup: cannot read " + GATE + ": " + str(e), file=sys.stderr)
    sys.exit(2)
s = next((k for k, l in enumerate(gate_lines) if l.startswith(START)), None)
e = next((k for k in range(s + 1, len(gate_lines)) if gate_lines[k] == "PY"), None) if s is not None else None
if s is None or e is None:
    print("setup: " + GATE + " lacks the `" + START + "` line or the closing `PY` line", file=sys.stderr)
    sys.exit(2)
SRC = "\n".join(gate_lines[s + 1:e]) + "\n"

tmpd = tempfile.mkdtemp()
atexit.register(shutil.rmtree, tmpd, True)
ENV = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}


def run(src, idx):
    path = os.path.join(tmpd, "m%03d.py" % idx)
    with open(path, "w", encoding="utf-8") as f:
        f.write(src)
    try:
        r = subprocess.run([sys.executable, "-I", path, root, "--controls-only"], cwd=root, env=ENV,
                           capture_output=True, text=True, timeout=TIMEOUT)
        rc, out = r.returncode, r.stdout
    except subprocess.TimeoutExpired:
        rc, out = "timeout", ""
    lines = [l for l in out.split("\n") if l.strip()]
    return rc, (lines[-1] if lines else "")


# ---------------------------------------------------------------- baseline
rc, last = run(SRC, 0)
if rc != 0 or last != "PASS (0 skipped)":
    print("FAIL MUT baseline  unmutated extraction (--controls-only): rc %s, last line %r" % (rc, last))
    print("FAILED: baseline")
    sys.exit(1)
print("PASS MUT baseline (unmutated extraction ends PASS (0 skipped))")

PREFIXES = r'BAN_PREFIXES = ("plugins/", ".github/", ".claude/agent-memory/")'
EXACT = r'BAN_EXACT = {".claude/compaction-snapshot.md", ".planning/state.json", ".claude/frontmatter-issues.txt", "CLAUDE.md"}'
SUFFIXES = r'BAN_SUFFIXES = ("nielsen-dafx26.txt", "gate-report.json")'
MUTANTS = [
    # class K: path bans
    ("K plugins/ dropped from the ban list", PREFIXES, r'BAN_PREFIXES = (".github/", ".claude/agent-memory/")'),
    ("K .github/ dropped from the ban list", PREFIXES, r'BAN_PREFIXES = ("plugins/", ".claude/agent-memory/")'),
    ("K agent-memory dropped from the ban list", PREFIXES, r'BAN_PREFIXES = ("plugins/", ".github/")'),
    ("K compaction-snapshot ban dropped", EXACT,
     r'BAN_EXACT = {".planning/state.json", ".claude/frontmatter-issues.txt", "CLAUDE.md"}'),
    ("K state.json ban dropped", EXACT,
     r'BAN_EXACT = {".claude/compaction-snapshot.md", ".claude/frontmatter-issues.txt", "CLAUDE.md"}'),
    ("K frontmatter-issues ban dropped", EXACT,
     r'BAN_EXACT = {".claude/compaction-snapshot.md", ".planning/state.json", "CLAUDE.md"}'),
    ("K CLAUDE.md ban dropped", EXACT,
     r'BAN_EXACT = {".claude/compaction-snapshot.md", ".planning/state.json", ".claude/frontmatter-issues.txt"}'),
    ("K paper suffix ban dropped", SUFFIXES, r'BAN_SUFFIXES = ("gate-report.json",)'),
    ("K gate-report suffix ban dropped", SUFFIXES, r'BAN_SUFFIXES = ("nielsen-dafx26.txt",)'),
    # class K: sole-file and registry-scope rules
    ("K registry accepted under any scope", r'"modules/registry.yaml": "33-25"}', r'"modules/registry.yaml": None}'),
    ("K sole-file rule dropped", r'if len(files) != 1:', r'if False:'),
    # class K: subject filter, rename listing, history scan, log checks
    ("K subject scope 33 -> 32", r'^[a-z]+\((33-[0-9]+[a-z]?)\):', r'^[a-z]+\((32-[0-9]+[a-z]?)\):'),
    ("K lettered scope not admitted", r'(33-[0-9]+[a-z]?)', r'(33-[0-9]+)'),
    ("K --no-renames dropped", r'"show", "--name-only", "--no-renames", "--format="', r'"show", "--name-only", "--format="'),
    ("K --all paper scan skipped", r'PAPER_SCAN = ["log", "--all", "--format=%H"', r'PAPER_SCAN = ["log", "--format=%H"'),
    ("K frontmatter-issues PIN exclusion dropped", r'"--format=%H", "^" + pin, "--"', r'"--format=%H", "--"'),
    ("K git log failure ignored", r'    if rc != 0:' + "\n" + r'        p.append("git log PIN..HEAD failed: " + err)',
     r'    if False:' + "\n" + r'        p.append("git log PIN..HEAD failed: " + err)'),
    ("K PIN regex accepts any length", r'PIN_RE = re.compile(r"^PIN: `([0-9a-f]{12})`$", re.M)',
     r'PIN_RE = re.compile(r"^PIN: `([0-9a-fA-F]+)`$", re.M)'),
    # CR-01 isolation
    ("CR-01 GIT_* filter disabled", r'not k.startswith("GIT_")', r'True'),
    # class B: census coverage
    ("B duplicate check skipped", r'        if rid in seen:', r'        if False:'),
    ("B unknown Outcome accepted", r'        if outcome not in OUTCOMES:', r'        if False:'),
    ("B missing-id check skipped", r'for rid in sorted(exp - seen):', r'for rid in []:'),
    ("B unexpected-id check skipped", r'for rid in sorted(x for x in seen - exp if x.startswith(FAMILIES)):',
     r'for rid in []:'),
    ("B unknown Kind accepted", r'        if kind not in KINDS:', r'        if False:'),
    ("B owner vocabulary bypassed", r'        if owner not in OWNERS:', r'        if False:'),
    ("B owner range widened to 33-01", r'{"33-%02d" % n for n in range(5, 26)}', r'{"33-%02d" % n for n in range(1, 26)}'),
    ("B empty dropped Evidence accepted", r'if outcome == "dropped" and evidence in ("", "-"):', r'if False:'),
    ("B --final pending check skipped", r'if final_mode and outcome == "pending":', r'if False:'),
    ("B malformed row dropped silently", r'p.append("malformed census row (%d cells): %s" % (len(c), line[:80]))', r'pass'),
    ("B corpus-gap ids not parsed", r'line.startswith("Corpus gaps noted")', r'line.startswith("No such line")'),
    ("B 29-item table rows not parsed", r'm = re.match(r"(29-\d+) #(\d+)\b", first)', r'm = None'),
    # class B (33-02): review dispositions, memory / drift ids
    ("B open disposition rows ignored", r'if disp == "open" or (disp == "deferred"', r'if (disp == "deferred"'),
    ("B deferral not required to begin Phase 33", r're.match(r"Phase 33\b", note)', r're.search(r"Phase 33\b", note)'),
    ("B SUM28 / EDGE02 ids ignored", r'return list(ids) + list(FIXED_IDS)', r'return list(ids)'),
    ("B RV / SUM28 / EDGE02 families not id-checked", r'FAMILIES = ("LR", "RV", "SUM28.", "EDGE02.")',
     r'FAMILIES = ("LR",)'),
    ("B fixed-id token check skipped", r'        if token not in t:', r'        if False:'),
    ("B fixed-id section scoping dropped", r't = re.split(r"\n## ", t.split("\n" + heading, 1)[1], maxsplit=1)[0]',
     r'pass'),
    # class R (33-16): status required
    ("R any error count accepted", r'    if len(errs) != 1:', r'    if False:'),
    ("R any exit code accepted", r'    if r.returncode != 2:', r'    if False:'),
    ("R README exemption widened to every doc", r'if not n.endswith(".md") or n == "README.md":', r'if True:'),
    # class S (33-17): strict lint
    ("S fixture exit 0 accepted", r'    if r.returncode != want_rc:', r'    if r.returncode not in (want_rc, 0):'),
    ("S freshness warns treated as strict", r'and flags.get(m.group(2), True):', r'and True:'),
    ("S config guard exit not required", r'    if r.returncode != 1:', r'    if False:'),
    ("S Strict failures line not checked", r'    if not m or int(m.group(1)) != k:', r'    if False:'),
    # class S (33-18): touched set and the CHECK 15 block
    ("S touched set not compared", r'    if want_rc == 0 and got != want:', r'    if False:'),
    ("S touched-set helper exit not checked", r'    if hr.returncode != want_rc:', r'    if False:'),
    ("S empty-set lint call not detected", r'    if not want and docs:', r'    if False:'),
    ("S lint call set / order not checked", r'    if want and docs != [want]:', r'    if False:'),
    # class H (33-18): strict hook
    ("H hook exit not checked", r'    if hk.returncode != want_rc:', r'    if False:'),
    ("H hook stderr text not checked", r'    if want_err and want_err not in hk.stderr:', r'    if False:'),
    ("H out-of-root silence not checked", r'    if silent and hk.stderr:', r'    if False:'),
    # class C (33-19): coverage audit
    ("C generator exit not checked", r'    if cg.returncode != want:', r'    if False:'),
    ("C unmapped plugin naming not checked",
     r'    if cg.returncode == 1 and ("Unmapped plugin: " + name + " ") in cg.stdout:', r'    if True:'),
    ("C plugin-matrix cells not compared", r'    if got != want:', r'    if False:'),
    ("C stamp not compared", r'    return [] if got == want else ["stamp', r'    return [] if True else ["stamp'),
    ("C doc-plugins none row not checked", r'    if "| [c](c.md) | current | none |" not in', r'    if False and "" in'),
    # class C (33-20): the corpus gate's CHECK 16 summary line
    ("C CHECK 16 line counts not compared", r'    if not (int(m.group(1)) == int(m.group(2)) == n):', r'    if False:'),
    ("C CHECK 16 line read from a fixed string", r'    m = C16_LINE.search(out)', r'    m = C16_LINE.search(C16_OK)'),
    # class E1 / E3 (33-22): EDGE-01 pointer, EDGE-03 spike skill
    ("E1 trap-token scan skipped", r'                if tok in line:', r'                if False:'),
    ("E3 unmarked 8.0.4 accepted", r'            if "8.0.4" in line and "historical" not in low:', r'            if False:'),
]

failures = 0
mutants = []
if len(MUTANTS) < FLOOR:
    failures += 1
    print("FAIL MUT too few mutants (%d, needs >= %d)" % (len(MUTANTS), FLOOR))
for label, old, new in MUTANTS:
    found = SRC.count(old)
    if found != 1:
        failures += 1
        print("FAIL MUT %s not applied (found %d)" % (label, found))
        continue
    mutants.append((label, SRC.replace(old, new, 1)))

with concurrent.futures.ThreadPoolExecutor(max_workers=8) as ex:
    results = list(ex.map(lambda im: run(im[1][1], im[0] + 1), enumerate(mutants)))
killed = 0
for (label, _), (rc, last) in zip(mutants, results):
    if rc == 1 and last.startswith("FAILED:"):
        killed += 1
        print("PASS MUT " + label)
    elif rc == 0:
        failures += 1
        print("FAIL MUT %s SURVIVED" % label)
    else:
        failures += 1
        print("FAIL MUT %s broke the script (rc %s, no FAILED footer)" % (label, rc))

if failures:
    print("FAILED: %d of %d mutant(s) survived, broke or were not applied" % (failures, len(MUTANTS)))
    sys.exit(1)
print("PASS (%d mutants killed)" % killed)
sys.exit(0)
PY
