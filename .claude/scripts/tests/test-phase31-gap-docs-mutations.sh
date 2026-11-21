#!/usr/bin/env bash
# Phase 31 gate mutation sweep (31-18; review WR-01, CR-01; D-27 "one negative control per predicate").
#
# Usage:
#   bash .claude/scripts/tests/test-phase31-gap-docs-mutations.sh
#
# WHAT IT CLAIMS
#   Every predicate of the Phase 31 gate (test-phase31-gap-docs.sh) is killed by a targeted control: with
#   any one predicate neutralised, the gate exits 1 with a "FAILED:" footer.
#   * Extraction: the python between the gate's `exec python3 -I - "$ROOT" "$@" <<'PY'` line and the next
#     line that is exactly `PY`; the unmutated extraction must end "PASS (0 skipped)".
#   * Set A: one mutant per `p.append(` line, the line replaced by `pass` at the same indentation.
#   * Set B: fixed literal replacements for the condition-level predicates (`return [...]` problem lists,
#     the length bounds, the A3 URL / "external" disjuncts, the A7 path bans, the line-citation forms, the
#     phase subject filter, --no-renames, the GIT_* environment filter). Each old string must occur once.
#   A mutant is killed only when it exits 1 and its last non-empty stdout line starts with "FAILED:".
#
# WHAT IT DOES NOT CLAIM
#   * That a control is the only one able to kill its predicate; only that each predicate has a live one.
#   * Mutations other than deletion of a predicate (e.g. an off-by-one in a bound) are out of scope.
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
    print("usage: test-phase31-gap-docs-mutations.sh  (takes no arguments)", file=sys.stderr)
    sys.exit(2)
GATE = ".claude/scripts/tests/test-phase31-gap-docs.sh"
START = 'exec python3 -I - "$ROOT" "$@" <<\'PY\''
TIMEOUT = 180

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
        r = subprocess.run([sys.executable, "-I", path, root], cwd=root, env=ENV, capture_output=True, text=True,
                           timeout=TIMEOUT)
        rc, out = r.returncode, r.stdout
    except subprocess.TimeoutExpired:
        rc, out = "timeout", ""
    lines = [l for l in out.split("\n") if l.strip()]
    return rc, (lines[-1] if lines else "")


# ---------------------------------------------------------------- baseline
rc, last = run("baseline", SRC, 0)
if rc != 0 or last != "PASS (0 skipped)":
    print("FAIL MUT baseline  unmutated extraction: rc %s, last line %r" % (rc, last))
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
if n_a < 50:
    failures += 1
    print("FAIL MUT set A too small (%d p.append lines, needs >= 50)" % n_a)

# ---------------------------------------------------------------- set B: condition-level predicates
EXT_OLD = r'elif URL_RE.search(r[3]) or re.search(r"(?i)\bexternal\b", r[3]):'
BANNED = r'{".claude/compaction-snapshot.md", ".planning/state.json"}'
PREFIXES = r'("plugins/", "modules/", ".claude/agent-memory/")'
FIXED = [
    ("A1 frontmatter return", r'return ["frontmatter missing or not YAML"]', r'return []'),
    ("A1u union return", r'return ["union of plugins misses SC1 plugin " + n for n in SC1 if n not in union]', r'return []'),
    ("A3 no Key numbers section return", r'return ["no Key numbers section"]', r'return []'),
    ("A3 Key numbers header return", r'return ["Key numbers lacks the header " + KN_HEADER]', r'return []'),
    ("A6 required citation return", r'return ["required citation missing: " + tok for tok in BY_REQ[req][5] if tok not in text]',
     r'return []'),
    ("A3 Source 'external' disjunct dropped", EXT_OLD, r'elif URL_RE.search(r[3]):'),
    ("A3 Source URL disjunct dropped", EXT_OLD, r'elif re.search(r"(?i)\bexternal\b", r[3]):'),
    ("A2 length upper bound dropped", r'150 <= n <= 600', r'150 <= n'),
    ("A2 length lower bound dropped", r'150 <= n <= 600', r'n <= 600'),
    ("A7 compaction-snapshot ban dropped", BANNED, r'{".planning/state.json"}'),
    ("A7 state.json ban dropped", BANNED, r'{".claude/compaction-snapshot.md"}'),
    ("A7 nielsen-dafx26.txt ban dropped", r'f.endswith("nielsen-dafx26.txt") or ', r''),
    ("A7 gate-report.json ban dropped", r' or f.endswith("gate-report.json")', r''),
    ("A7 plugins/ prefix dropped", PREFIXES, r'("modules/", ".claude/agent-memory/")'),
    ("A7 modules/ prefix dropped", PREFIXES, r'("plugins/", ".claude/agent-memory/")'),
    ("A7 agent-memory prefix dropped", PREFIXES, r'("plugins/", "modules/")'),
    ("A2 Foo.h:120 citation form dropped", r'(?::L?\d+\b|#L\d+\b|', r'(?:#L\d+\b|'),
    ("A2 Foo.h#L120 citation form dropped", r'|#L\d+\b|', r'|'),
    ("A2 Foo.h line 120 citation form dropped", r'|\x60?,?[ \t]+lines?[ \t]+\d+\b)', r')'),
    ("A2 Foo.h, line 120 comma form dropped", r'\x60?,?[ \t]+lines?', r'\x60?[ \t]+lines?'),
    ("A2 (l. 120) citation form dropped", r'|\(l{1,2}\.[ \t]*\d+', r''),
    ("A7 subject filter loses the b suffix", r'(-\d{2}b?)?', r'(-\d{2})?'),
    ("A7 --no-renames dropped", r'"--no-renames", ', r''),
    ("CR-01 GIT_* filter disabled", r'not k.startswith("GIT_")', r'True'),
]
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
