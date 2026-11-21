#!/usr/bin/env bash
# Phase 32 gate mutation sweep (32-02; D-28 "one negative control per predicate", Phase 31 review WR-01, CR-01).
#
# Usage:
#   bash .claude/scripts/tests/test-phase32-infra-docs-mutations.sh
#
# WHAT IT CLAIMS
#   Every predicate of the Phase 32 gate (test-phase32-infra-docs.sh) is killed by a targeted control: with
#   any one predicate neutralised, the gate's --controls-only run exits 1 with a "FAILED:" footer.
#   * Extraction: the python between the gate's `exec python3 -I - "$ROOT" "$@" <<'PY'` line and the next
#     line that is exactly `PY`; the unmutated extraction run with --controls-only must exit 0 and end
#     "PASS (0 skipped)".
#   * Set A: one mutant per `p.append(` line, the line replaced by `pass` at the same indentation.
#   * Set B: fixed literal replacements for the condition-level predicates (`return [...]` problem lists, the
#     A9 path bans, the line-citation forms, the subject scope, --no-renames, the GIT_* filter, the PD-10
#     tokeniser (NGRAM, NFKC, lowercase) and every bound). Each old string must occur exactly once. Floors:
#     set A >= 60, set B >= 25.
#   A mutant is killed only when it exits 1 and its last non-empty stdout line starts with "FAILED:".
#
# WHAT IT DOES NOT CLAIM
#   * That a control is the only one able to kill its predicate; only that each predicate has a live one.
#   * Mutations other than deletion of a predicate (e.g. an off-by-one in a bound) are out of scope.
#   * Anything on a machine without the memory dir: there the gate SKIPs A7, so the baseline fails by design.
#
# Read-only on the tree: the extraction and every mutant live under tempfile.mkdtemp() and are removed at
# exit; every child runs with every GIT_* variable removed from its environment, so the mutant with the
# gate's GIT_* filter disabled sees only its own in-tmpd decoy. stdlib only; no network.
# Exit 0 = all mutants killed, 1 = a mutant survived or broke (or the baseline failed), 2 = setup error.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
cd "$ROOT" || exit 1
exec python3 -I - "$ROOT" "$@" <<'PY'
import atexit, concurrent.futures, os, re, shutil, subprocess, sys, tempfile

root = sys.argv[1]
os.chdir(root)
if sys.argv[2:]:
    print("usage: test-phase32-infra-docs-mutations.sh  (takes no arguments)", file=sys.stderr)
    sys.exit(2)
GATE = ".claude/scripts/tests/test-phase32-infra-docs.sh"
START = 'exec python3 -I - "$ROOT" "$@" <<\'PY\''
TIMEOUT = 180
FLOOR_A = 60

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


def run(label, src, idx):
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
rc, last = run("baseline", SRC, 0)
if rc != 0 or last != "PASS (0 skipped)":
    print("FAIL MUT baseline  unmutated extraction (--controls-only): rc %s, last line %r" % (rc, last))
    print("FAILED: baseline")
    sys.exit(1)
print("PASS MUT baseline (unmutated extraction ends PASS (0 skipped))")

failures = 0
mutants = []   # (label, source)

# ---------------------------------------------------------------- set A: every p.append line neutralised
src_lines = SRC.split("\n")
for k, line in enumerate(src_lines):
    m = re.match(r"^(\s+)p\.append\(", line)
    if not m:
        continue
    lit = re.search(r'"((?:[^"\\]|\\.)*)"', line)
    desc = (lit.group(1) if lit else line.strip())[:70]
    mutants.append(("p.append @%d: %s" % (k + 1, desc), "\n".join(src_lines[:k] + [m.group(1) + "pass"] + src_lines[k + 1:])))
n_a = len(mutants)
if n_a < FLOOR_A:
    failures += 1
    print("FAIL MUT set A too small (%d p.append lines, needs >= %d)" % (n_a, FLOOR_A))

# ---------------------------------------------------------------- set B: condition-level predicates
PREFIXES = r'("plugins/", "modules/", ".github/", ".claude/agent-memory/")'
BANNED = r'{".claude/compaction-snapshot.md", ".planning/state.json", ".claude/frontmatter-issues.txt"}'
SUFFIXES = r'("nielsen-dafx26.txt", "gate-report.json")'
FIXED = [
    # return [...] problem lists
    ("A1 frontmatter return", r'return ["frontmatter missing or not YAML"]', r'return []'),
    ("A6 required citation return",
     r'return ["required citation missing: " + tok for tok in BY_REQ[req][10] if tok not in text]', r'return []'),
    # A9 path bans
    ("A9 plugins/ prefix dropped", PREFIXES, r'("modules/", ".github/", ".claude/agent-memory/")'),
    ("A9 modules/ prefix dropped", PREFIXES, r'("plugins/", ".github/", ".claude/agent-memory/")'),
    ("A9 .github/ prefix dropped", PREFIXES, r'("plugins/", "modules/", ".claude/agent-memory/")'),
    ("A9 agent-memory prefix dropped", PREFIXES, r'("plugins/", "modules/", ".github/")'),
    ("A9 compaction-snapshot ban dropped", BANNED, r'{".planning/state.json", ".claude/frontmatter-issues.txt"}'),
    ("A9 state.json ban dropped", BANNED, r'{".claude/compaction-snapshot.md", ".claude/frontmatter-issues.txt"}'),
    ("A9 frontmatter-issues ban dropped", BANNED, r'{".claude/compaction-snapshot.md", ".planning/state.json"}'),
    ("A9 nielsen-dafx26.txt suffix ban dropped", SUFFIXES, r'("gate-report.json",)'),
    ("A9 gate-report.json suffix ban dropped", SUFFIXES, r'("nielsen-dafx26.txt",)'),
    # A2 line-citation forms
    ("A2 Foo.h:120 citation form dropped", r'(?::L?\d+\b|#L\d+\b|', r'(?:#L\d+\b|'),
    ("A2 Foo.h#L120 citation form dropped", r'|#L\d+\b|', r'|'),
    ("A2 Foo.h line 120 citation form dropped", r'|\x60?,?[ \t]+lines?[ \t]+\d+\b)', r')'),
    ("A2 Foo.h, line 120 comma form dropped", r'\x60?,?[ \t]+lines?', r'\x60?[ \t]+lines?'),
    ("A2 (l. 120) citation form dropped", r'|\(l{1,2}\.[ \t]*\d+', r''),
    # A9 subject filter, rename listing, CR-01 environment filter
    ("A9 subject scope 32 -> 31", r'\(32(-\d{2})?\)', r'\(31(-\d{2})?\)'),
    ("A9 --no-renames dropped", r'"--no-renames", ', r''),
    ("CR-01 GIT_* filter disabled", r'not k.startswith("GIT_")', r'True'),
    # A7 PD-10 tokeniser
    ("A7 NGRAM 8 -> 9", r'NGRAM = 8', r'NGRAM = 9'),
    ("A7 NGRAM 8 -> 7", r'NGRAM = 8', r'NGRAM = 7'),
    ("A7 NFKC normalisation dropped", r's = unicodedata.normalize("NFKC", s)', r's = s'),
    ("A7 lowercasing dropped", r's = s.lower()', r's = s'),
    # bounds
    ("A2 length upper bound dropped", r'lo <= n <= GATE_HI', r'lo <= n'),
    ("A2 length lower bound dropped", r'lo <= n <= GATE_HI', r'n <= GATE_HI'),
    ("A5 externals upper bound dropped", r'ext_min <= n <= ext_max', r'ext_min <= n'),
    ("A5 externals lower bound dropped", r'ext_min <= n <= ext_max', r'n <= ext_max'),
    ("A5 fetch-date upper side dropped", r'PIN_DATE <= d <= today', r'PIN_DATE <= d'),
    ("A5 fetch-date lower side dropped", r'PIN_DATE <= d <= today', r'd <= today'),
    ("A2 preamble bullet upper bound dropped", r'4 <= nb <= 8', r'4 <= nb'),
    ("A2 preamble bullet lower bound dropped", r'4 <= nb <= 8', r'nb <= 8'),
]
FLOOR_B = 25
if len(FIXED) < FLOOR_B:
    failures += 1
    print("FAIL MUT set B too small (%d fixed mutants, needs >= %d)" % (len(FIXED), FLOOR_B))
for label, old, new in FIXED:
    found = SRC.count(old)
    if found != 1:
        failures += 1
        print("FAIL MUT %s not applied (found %d)" % (label, found))
        continue
    mutants.append((label, SRC.replace(old, new, 1)))
n_b = len(mutants) - n_a

# ---------------------------------------------------------------- run
with concurrent.futures.ThreadPoolExecutor(max_workers=8) as ex:
    results = list(ex.map(lambda im: run(im[1][0], im[1][1], im[0] + 1), enumerate(mutants)))
killed = 0
for (label, _), (rc, last) in zip(mutants, results):
    if rc == 1 and last.startswith("FAILED:"):
        killed += 1
        print("PASS MUT " + label)
    elif rc == 0:
        failures += 1
        print("FAIL MUT %s survived" % label)
    else:
        failures += 1
        print("FAIL MUT %s broke the script (rc %s, no FAILED footer)" % (label, rc))

print("INFO %d p.append mutants, %d fixed mutants" % (n_a, n_b))
n = len(mutants)
if failures:
    print("FAILED: %d of %d mutant(s) survived or broke" % (failures, n))
    sys.exit(1)
print("PASS (%d mutants killed)" % killed)
sys.exit(0)
PY
