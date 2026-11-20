#!/usr/bin/env bash
# Phase 30 (Promoted Plugin Research) test script (30 D-40, D-28, D-39).
#
# Usage:
#   bash .claude/scripts/tests/test-phase30-promotions.sh                       # all seven docs + phase invariants
#   bash .claude/scripts/tests/test-phase30-promotions.sh --doc research/<f>.md # one doc + phase invariants (D-39)
#   flags: --allow-unstamped (skip the last_verified / juce_version presence check)
#          --skip-length     (skip the 150-600 line check)
#
# WHAT IT CLAIMS (per doc, assertion classes A1-A7; PIN is read from 30-MANIFEST.md):
#   A1 provenance: the doc exists; frontmatter has a non-empty plugins list, status current, stages [2],
#      agents [dsp, research], the D-10 domain and type, promoted_from == <D-02 primary>@<PIN>, and the
#      primary resolves at PIN (git cat-file -e); stamped last_verified and juce_version == the CI pin.
#   A2 shape: 150-600 lines; the profile's `##` sequence exactly; a Sources table whose every backticked
#      path resolves at PIN, with the primary row and the "All paths read at `<PIN>`." line; As Built
#      opens with "Verified <date> at `<PIN>`.", carries the Phase 29 table with valid Status cells and
#      names only plugins listed in `plugins`; no `<file>.<ext>:<line>` citation anywhere.
#   A3 key numbers: the Key numbers table header, >= 4 rows, every Source set, every Kind valid.
#   A4 body hygiene (D-13, D-14): no decision id in the body; algorithm and synthesis profiles also name
#      no plugin, no plugins/ path and no version triple other than the JUCE pin; PROM-01 no e-mail.
#   A5 Nielsen (D-28): the paper text was never committed (git log --all); when the paper is present
#      locally, no 8-word run (NFKC + casefold + letter-or-digit runs) is shared with the PROM-01 doc,
#      the dafx.de citation line excepted. Prints counts and doc line numbers only, never paper text.
#   A6 commit scope (D-40, D-41): no `<type>(30[-NN]):` commit after PIN touches plugins/, modules/,
#      agent memory, the compaction snapshot, state.json, the paper or a gate-report.json; full mode
#      also needs, for each doc on disk, one such commit whose file list is exactly that doc.
#   A7 adoption (PROM-06): the Adoption table's plugin set equals the grain-engine consumers at PIN,
#      every Headers cell is set, every Module version cell equals module.yaml's version at PIN.
#   Controls: POSCTL proves a synthetic PROM-03-profile doc passes A1-A4; one NEGCTL per mutation proves
#   each assertion class can fail (a mutation counts only when it adds a problem the base did not have).
#
# WHAT IT DOES NOT CLAIM
#   * Content correctness: whether a number or a statement matches the shipped code is the claim-check's
#     job (doc_protocol D10), not this script's.
#   * Parameter IDs in a body are not machine-checked (D-13 is enforced only for plugin names, decision
#     ids, plugins/ paths and version triples).
#
# Read-only on the tree: temp files live only under tempfile.mkdtemp() and are removed at exit.
# stdlib + PyYAML; no network. Exit 0 = no FAIL, 1 = a FAIL, 2 = usage error.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
cd "$ROOT" || exit 1
exec python3 -I - "$ROOT" "$@" <<'PY'
import atexit, os, re, shutil, subprocess, sys, tempfile, unicodedata
import yaml

root = sys.argv[1]
os.chdir(root)
args = sys.argv[2:]
PD = ".planning/phases/30-promoted-plugin-research"
PAPER = "plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt"

fails = 0


def case(name, probs):
    global fails
    if probs:
        fails += 1
        print("FAIL " + name + "  " + str(probs)[:600])
    else:
        print("PASS " + name)


def negctl(name, base_probs, mut_probs):
    """Detected = the mutated copy has a problem the base did not have."""
    global fails
    new = [p for p in mut_probs if p not in base_probs]
    if new:
        print("PASS NEGCTL " + name)
    else:
        fails += 1
        print("FAIL NEGCTL " + name + "  mutation not detected: check is vacuous")


def skip(name, reason):
    print("SKIP " + name + "  " + reason)


def usage(msg):
    print("usage: test-phase30-promotions.sh [--doc research/<file>.md] [--allow-unstamped] [--skip-length]  (" + msg + ")",
          file=sys.stderr)
    sys.exit(2)


def read(p):
    with open(p, encoding="utf-8") as f:
        return f.read()


def git(*a):
    return subprocess.run(["git"] + list(a), capture_output=True, text=True)


tmpd = tempfile.mkdtemp()
atexit.register(shutil.rmtree, tmpd, True)

# ---------------------------------------------------------------- constants
DOCS = [
    # req, file, primary, domain, type, profile, band
    ("PROM-01", "research/adaptive-grain-length-extrema-sampling.md",
     "plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/RESEARCH.md", "dsp", "algorithm", "algorithm", (150, 300)),
    ("PROM-02", "research/band-limited-grain-reader-mipmap-polyphase.md",
     "plugins/O-GrainScatter/.planning/improvements/band-limited-reader/RESEARCH.md", "dsp", "algorithm", "algorithm", (150, 300)),
    ("PROM-03", "research/spectral-diffusion-freeze.md",
     "plugins/O-Freeze/.planning/improvements/spectral-diffusion-freeze/RESEARCH.md", "dsp", "algorithm", "algorithm", (150, 300)),
    ("PROM-04", "research/audio-rate-pulsar-grains.md",
     "plugins/O-simpleGrain/.planning/improvements/audio-rate-pulsar-grain-mode/RESEARCH.md", "dsp", "algorithm", "algorithm", (150, 300)),
    ("PROM-05", "research/generative-spatial-trajectories.md",
     "plugins/O-Octagon/.planning/improvements/motion-engine/RESEARCH.md", "spatial-audio", "algorithm", "algorithm", (150, 300)),
    ("PROM-06", "research/grain-engine-module-as-built.md",
     "modules/synthesis/grain-engine/README.md", "dsp", "reference", "module", (200, 350)),
    ("PROM-07", "research/polyphonic-granular-instrument-design.md",
     "plugins/O-Granulator/.planning/research/ARCHITECTURE.md", "dsp", "research-synthesis", "synthesis", (250, 400)),
]
BY_REQ = {d[0]: d for d in DOCS}
BY_FILE = {d[1]: d for d in DOCS}
PROFILES = {
    "algorithm": ["Sources", "Problem", "Algorithm", "Key numbers", "How it was verified", "Pitfalls", "As Built"],
    "module": ["Sources", "Components", "Migration gates", "Adoption", "Key numbers", "Pitfalls", "As Built"],
    "synthesis": ["Sources", "What both designs take from grain-engine", "The live-input engine",
                  "The sample-based polyphonic instrument", "Comparison", "Key numbers", "Pitfalls", "As Built"],
}
KN_HEADER = "| Quantity | Value | Conditions | Source | Kind |"
KN_KINDS = {"measured as built", "prototype", "derived"}
AB_HEADER = "| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |"
AB_STATUS = {"shipped", "shipped as written", "shipped differently", "not built"}
AD_HEADER = "| Plugin | Version at pin | Headers included | Stays plugin-local (why) | Module version linked |"
DECISION_RE = re.compile(r"(?<![\w-])[DQ]-\d+\b")
SEMVER_RE = re.compile(r"\b\d+\.\d+\.\d+\b")
EMAIL_RE = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}")
LINECITE_RE = re.compile(r"[\w./-]+\.[A-Za-z][A-Za-z0-9]{0,5}:\d+\b")
PHASE_SUBJ_RE = re.compile(r"^\w+\(30(-\d{2})?\):")

# ---------------------------------------------------------------- CLI
mode_doc = None
allow_unstamped = False
skip_length = False
i = 0
while i < len(args):
    a = args[i]
    if a == "--doc":
        if i + 1 >= len(args):
            usage("--doc needs a path")
        mode_doc = args[i + 1]
        i += 2
        continue
    if a == "--allow-unstamped":
        allow_unstamped = True
    elif a == "--skip-length":
        skip_length = True
    else:
        usage("unknown argument: " + a)
    i += 1
if mode_doc is not None:
    mode_doc = mode_doc[2:] if mode_doc.startswith("./") else mode_doc
    if mode_doc not in BY_FILE:
        usage(mode_doc + " is not one of the seven Phase 30 docs")

# ---------------------------------------------------------------- PIN and shared facts
try:
    man = read(PD + "/30-MANIFEST.md")
    PIN = re.search(r"(?m)^PIN: \x60([0-9a-f]{12})\x60$", man).group(1)
except Exception as e:  # noqa: BLE001 - any failure here means no PIN
    case("PIN parsed from 30-MANIFEST.md", ["no line PIN: `<12 hex>` in " + PD + "/30-MANIFEST.md (" + type(e).__name__ + ")"])
    print("FAILED: %d assertion(s)" % fails)
    sys.exit(1)
print("INFO PIN " + PIN)
JUCE_PIN = read(".github/juce-version.txt").strip()
PLUGIN_NAMES = []
for line in read("PLUGINS.md").splitlines():
    if line.startswith("| O-"):
        PLUGIN_NAMES.append(line.split("|")[1].strip())
PLUGIN_RES = [(n, re.compile(r"(?<![\w-])" + re.escape(n) + r"(?![\w-])")) for n in PLUGIN_NAMES]
_resolve_cache = {}


def resolves(path):
    if path not in _resolve_cache:
        _resolve_cache[path] = subprocess.run(["git", "cat-file", "-e", PIN + ":" + path],
                                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0
    return _resolve_cache[path]


CONSUMERS = sorted(l.split(":", 1)[1].split("/")[1] for l in
                   git("grep", "-l", "-E", "grain-engine|grain_engine", PIN, "--", "plugins/*/CMakeLists.txt").stdout.splitlines() if l)
MODULE_VERSION = re.search(r"(?m)^version:\s*([0-9.]+)", git("show", PIN + ":modules/synthesis/grain-engine/module.yaml").stdout).group(1)

# ---------------------------------------------------------------- parsing helpers
FENCE_RE = re.compile(r"^ {0,3}(`{3,}|~{3,})")


def split_fm(text):
    m = re.match(r"---\n(.*?)\n---\n", text, re.S)
    if not m:
        return None, text
    try:
        fm = yaml.safe_load(m.group(1))
    except yaml.YAMLError:
        fm = None
    return (fm if isinstance(fm, dict) else None), text[m.end():]


def sections(body):
    """(preamble, [(heading, content)]) for `## ` headings outside fences."""
    pre, secs, cur = [], [], None
    closer = None
    for line in body.split("\n"):
        heading = None
        if closer is not None:
            if closer.match(line):
                closer = None
        else:
            m = FENCE_RE.match(line)
            if m:
                run = m.group(1)
                closer = re.compile(r"^ {0,3}" + re.escape(run[0]) + "{" + str(len(run)) + ",}\\s*$")
            else:
                h = re.match(r"^## (.+?)\s*$", line)
                if h:
                    heading = h.group(1)
        if heading is not None:
            cur = [heading, []]
            secs.append(cur)
        elif cur is None:
            pre.append(line)
        else:
            cur[1].append(line)
    return "\n".join(pre), [(h, "\n".join(c)) for h, c in secs]


def section(secs, name):
    for h, c in secs:
        if h == name:
            return c
    return None


def table(content, header):
    """Data rows (lists of cells) of the table whose header line is exactly header, else None."""
    lines = content.split("\n")
    for k, line in enumerate(lines):
        if line.strip() == header:
            rows = []
            for l in lines[k + 2:]:
                if not l.strip().startswith("|"):
                    break
                rows.append([c.strip() for c in l.strip().strip("|").split("|")])
            return rows
    return None


# ---------------------------------------------------------------- assertion classes
def a1(text, req, unstamped, check_resolve=True):
    _, file, primary, domain, dtype, _, _ = BY_REQ[req]
    p = []
    fm, _ = split_fm(text)
    if fm is None:
        return ["frontmatter missing or not YAML"]
    pl = fm.get("plugins")
    if not isinstance(pl, list) or not pl:
        p.append("plugins missing or empty")
    if fm.get("status") != "current":
        p.append("status is not current")
    if fm.get("stages") != [2]:
        p.append("stages is not [2]")
    if fm.get("agents") != ["dsp", "research"]:
        p.append("agents is not [dsp, research]")
    if fm.get("domain") != domain:
        p.append("domain is not " + domain)
    if fm.get("type") != dtype:
        p.append("type is not " + dtype)
    want = primary + "@" + PIN
    if fm.get("promoted_from") != want:
        p.append("promoted_from is not " + want)
    if check_resolve and not resolves(primary):
        p.append("primary does not resolve at PIN: " + primary)
    if not unstamped:
        if "last_verified" not in fm or not fm.get("last_verified"):
            p.append("last_verified missing")
        if "juce_version" not in fm or str(fm.get("juce_version")) != JUCE_PIN:
            p.append("juce_version missing or not " + JUCE_PIN)
    return p


def a2(text, req, skip_len):
    _, file, primary, _, _, profile, band = BY_REQ[req]
    p, info = [], []
    n = len(text.splitlines())
    if not skip_len and not (150 <= n <= 600):
        p.append("length %d outside 150-600" % n)
    if not (band[0] <= n <= band[1]):
        info.append("length %d outside the D-16 target band %d-%d" % (n, band[0], band[1]))
    fm, body = split_fm(text)
    _, secs = sections(body)
    heads = [h for h, _ in secs]
    if heads != PROFILES[profile]:
        p.append("## sequence %r != %r" % (heads, PROFILES[profile]))
    src = section(secs, "Sources")
    if src is None:
        p.append("no Sources section")
    else:
        rows = table(src, "| Path | Role |")
        if rows is None:
            p.append("Sources has no | Path | Role | table")
        else:
            prim_rows = 0
            for r in rows:
                m = re.match(r"^`([^`]+)`$", r[0]) if r else None
                if not m:
                    p.append("Sources row path not backticked: " + (r[0] if r else ""))
                    continue
                if not resolves(m.group(1)):
                    p.append("Sources path does not resolve at PIN: " + m.group(1))
                if len(r) > 1 and "primary" in r[1] and m.group(1) == primary:
                    prim_rows += 1
            if prim_rows != 1:
                p.append("Sources needs exactly one primary row naming " + primary)
        if ("All paths read at `%s`." % PIN) not in src.split("\n"):
            p.append("Sources lacks the line: All paths read at `<PIN>`.")
    ab = section(secs, "As Built")
    if ab is None:
        p.append("no As Built section")
    else:
        first = next((l for l in ab.split("\n") if l.strip()), "")
        if not re.match(r"^Verified \d{4}-\d{2}-\d{2} at \x60" + PIN + r"\x60\.$", first):
            p.append("As Built first line is not 'Verified <date> at `<PIN>`.'")
        rows = table(ab, AB_HEADER)
        if rows is None:
            p.append("As Built lacks the Phase 29 table header")
        else:
            for r in rows:
                if len(r) < 2 or r[1] not in AB_STATUS:
                    p.append("As Built Status cell invalid: " + (r[1] if len(r) > 1 else "?"))
        fm_pl = set(fm.get("plugins") or []) if fm else set()
        for name, rx in PLUGIN_RES:
            if rx.search(ab) and name not in fm_pl:
                p.append("As Built names " + name + " but plugins does not list it")
    for k, line in enumerate(text.split("\n"), 1):
        if LINECITE_RE.search(line):
            p.append("line citation at doc line %d" % k)
    return p, info


def a3(text):
    _, body = split_fm(text)
    _, secs = sections(body)
    kn = section(secs, "Key numbers")
    if kn is None:
        return ["no Key numbers section"]
    rows = table(kn, KN_HEADER)
    if rows is None:
        return ["Key numbers lacks the header " + KN_HEADER]
    p = []
    if len(rows) < 4:
        p.append("Key numbers has %d rows, needs >= 4" % len(rows))
    for r in rows:
        if len(r) < 5:
            p.append("Key numbers row has %d cells" % len(r))
            continue
        if not r[3]:
            p.append("Key numbers row with an empty Source: " + r[0])
        if r[4] not in KN_KINDS:
            p.append("Key numbers Kind invalid: " + r[4])
    return p


def body_of(text):
    _, body = split_fm(text)
    pre, secs = sections(body)
    return "\n".join([pre] + [c for h, c in secs if h not in ("Sources", "As Built")])


def a4(text, req):
    profile = BY_REQ[req][5]
    b = body_of(text)
    p = []
    for m in DECISION_RE.finditer(b):
        p.append("decision id in body: " + m.group(0))
    if profile in ("algorithm", "synthesis"):
        for name, rx in PLUGIN_RES:
            if rx.search(b):
                p.append("plugin name in body: " + name)
        if "plugins/" in b:
            p.append("plugins/ path in body")
        for m in SEMVER_RE.finditer(b):
            if m.group(0) != JUCE_PIN:
                p.append("version triple in body: " + m.group(0))
    if req == "PROM-01" and EMAIL_RE.search(b):
        p.append("e-mail address in body")
    return p


def a5i(log_out):
    return ["the paper text appears in git history (%d commit(s))" % len(log_out.split())] if log_out.strip() else []


def tokens(text):
    return re.findall(r"[^\W_]+", unicodedata.normalize("NFKC", text).casefold())


def overlap(doc_text, paper_grams):
    """(runs, doc line numbers) of 8-word windows shared with the paper; never returns text."""
    seq = []
    for k, line in enumerate(doc_text.split("\n"), 1):
        if "dafx.de" in line:
            continue
        for t in tokens(line):
            seq.append((t, k))
    hit = [tuple(t for t, _ in seq[j:j + 8]) in paper_grams for j in range(max(0, len(seq) - 7))]
    runs, lines, prev = 0, set(), False
    for j, h in enumerate(hit):
        if h:
            if not prev:
                runs += 1
            lines.update(k for _, k in seq[j:j + 8])
        prev = h
    return runs, sorted(lines)


def a6(commits, docs_on_disk, full):
    """commits: list of (sha, subject, [files])."""
    p = []
    banned_exact = {".claude/compaction-snapshot.md", ".planning/state.json"}
    for sha, subj, files in commits:
        for f in files:
            if (f.startswith(("plugins/", "modules/", ".claude/agent-memory/")) or f in banned_exact
                    or f.endswith("nielsen-dafx26.txt") or f.endswith("gate-report.json")):
                p.append("%s %s touches %s" % (sha[:8], subj.split(":")[0], f))
    if full:
        for d in docs_on_disk:
            if not any(files == [d] for _, _, files in commits):
                p.append("no phase commit holds exactly " + d)
    return p


def a7(text, consumers, modver):
    _, body = split_fm(text)
    _, secs = sections(body)
    ad = section(secs, "Adoption")
    if ad is None:
        return ["no Adoption section"]
    rows = table(ad, AD_HEADER)
    if rows is None:
        return ["Adoption lacks the header " + AD_HEADER]
    p = []
    got = sorted(r[0].strip("`* ") for r in rows if r)
    if got != sorted(consumers):
        p.append("Adoption plugins %r != consumers at PIN %r" % (got, sorted(consumers)))
    for r in rows:
        if len(r) < 5:
            p.append("Adoption row has %d cells" % len(r))
            continue
        if not r[2]:
            p.append("Adoption Headers cell empty for " + r[0])
        if r[4].strip("` ") != modver:
            p.append("Adoption module version %r != %s for %s" % (r[4], modver, r[0]))
    return p


# ---------------------------------------------------------------- per-doc cases
selected = [BY_FILE[mode_doc]] if mode_doc else DOCS
full = mode_doc is None
texts = {}
for req, file, primary, _, _, profile, _ in selected:
    if not os.path.isfile(file):
        case("A1 provenance " + file, ["missing file"])
        for cls in (["A2 shape", "A3 key numbers", "A4 body hygiene"] + (["A7 adoption"] if req == "PROM-06" else [])):
            skip(cls + " " + file, "missing file")
        continue
    t = read(file)
    texts[req] = t
    case("A1 provenance " + file, a1(t, req, allow_unstamped))
    p2, info = a2(t, req, skip_length)
    for line in info:
        print("INFO " + file + " " + line)
    case("A2 shape " + file, p2)
    case("A3 key numbers " + file, a3(t))
    case("A4 body hygiene " + file, a4(t, req))
    if req == "PROM-06":
        case("A7 adoption " + file, a7(t, CONSUMERS, MODULE_VERSION))

# ---------------------------------------------------------------- phase invariants
run_a5 = full or mode_doc == BY_REQ["PROM-01"][1]
paper_grams = None
paper_raw_tokens = None
if run_a5:
    log = git("log", "--all", "--format=%H", "--", "*nielsen-dafx26.txt").stdout
    case("A5 nielsen-never-committed (git log --all -- '*nielsen-dafx26.txt' is empty)", a5i(log))
    if os.path.isfile(PAPER):
        ptext = read(PAPER)
        ptoks = tokens(ptext)
        paper_grams = {tuple(ptoks[j:j + 8]) for j in range(max(0, len(ptoks) - 7))}
        paper_raw_tokens = re.findall(r"[^\W_]+", unicodedata.normalize("NFKC", ptext))
        del ptext
        if "PROM-01" in texts:
            runs, lines = overlap(texts["PROM-01"], paper_grams)
            case("A5 nielsen-overlap " + BY_REQ["PROM-01"][1],
                 ["%d shared 8-word run(s) at doc line(s) %s" % (runs, lines)] if runs else [])
        else:
            skip("nielsen-overlap", "PROM-01 doc not present")
    else:
        skip("nielsen-overlap", "paper text not present locally")
else:
    print("INFO A5 runs in full mode and for --doc " + BY_REQ["PROM-01"][1] + " only")

commits = []
for line in git("log", "--format=%H%x09%s", PIN + "..HEAD").stdout.splitlines():
    sha, _, subj = line.partition("\t")
    if PHASE_SUBJ_RE.match(subj):
        files = [f for f in git("show", "--name-only", "--format=", sha).stdout.splitlines() if f]
        commits.append((sha, subj, files))
print("INFO A6 %d phase commit(s) in %s..HEAD" % (len(commits), PIN))
on_disk = [d[1] for d in DOCS if os.path.isfile(d[1])] if full else []
case("A6 commit scope", a6(commits, on_disk, full))
if full:
    for d in DOCS:
        if not os.path.isfile(d[1]):
            skip("A6 one-file commit " + d[1], "missing file (A1 fails it)")

# ---------------------------------------------------------------- positive control
SYN_REQ = "PROM-03"


def synthetic():
    _, file, primary, domain, dtype, _, _ = BY_REQ[SYN_REQ]
    L = ["---",
         'title: "Synthetic positive control"',
         "created: 2026-11-19",
         'summary: "Synthetic doc built in memory by the Phase 30 test script to prove A1-A4 can pass."',
         "domain: " + domain, "type: " + dtype,
         "keywords: [synthetic, positive-control, test]",
         "stages: [2]", "agents: [dsp, research]", "status: current",
         "plugins: [O-Freeze]",
         "promoted_from: " + primary + "@" + PIN,
         "---", "",
         "# Synthetic positive control", "",
         "A synthetic technique used only to prove the assertions can pass.", "",
         "- Hold the snapshot fixed while the phases drift.",
         "- Keep the magnitude of every bin.",
         "- Smooth the drift with a per-hop ramp.", "",
         "## Sources", "",
         "| Path | Role |", "|---|---|",
         "| `" + primary + "` | research (primary) |", "",
         "All paths read at `" + PIN + "`.", "",
         "## Problem", "", "The frozen spectrum sounds static.", "",
         "## Algorithm", "", "Advance each phase by its estimated frequency plus a random term.", "",
         "## Key numbers", "",
         KN_HEADER, "|---|---|---|---|---|",
         "| Hop | 2048 samples | 48 kHz | shipped code | measured as built |",
         "| Window | 8192 points | 48 kHz | shipped code | measured as built |",
         "| Overlap | 4x | 48 kHz | prototype output | prototype |",
         "| Fade | 30 percent | any rate | the maths | derived |", "",
         "## How it was verified", "", "A render gate compares the output with a control render.", "",
         "## Pitfalls", "", "A random phase term on a steady tone smears it.", ""]
    k = 0
    while len(L) < 145:
        k += 1
        L.insert(L.index("## Pitfalls") + 2, "Filler line %d of the synthetic positive control." % k)
    L += ["## As Built", "",
          "Verified 2026-11-19 at `" + PIN + "`.", "",
          AB_HEADER, "|---|---|---|---|---|---|",
          "| Diffusion | shipped | 2.9.0 | none | `plugins/O-Freeze/Source/SpectralFreeze.cpp` (grep `diffusion`) | none |", ""]
    while len(L) < 160:
        L.append("")
    return "\n".join(L) + "\n"


SYN = synthetic()
pos = a1(SYN, SYN_REQ, True) + a2(SYN, SYN_REQ, False)[0] + a3(SYN) + a4(SYN, SYN_REQ)
if pos:
    fails += 1
    print("FAIL POSCTL synthetic PROM-03-profile doc passes A1-A4  " + str(pos)[:600])
else:
    print("PASS POSCTL synthetic PROM-03-profile doc passes A1-A4")

# ---------------------------------------------------------------- negative controls
# Base: the doc under test when it has the algorithm profile, else the real PROM-03 doc, else the synthetic.
if mode_doc and BY_FILE[mode_doc][5] == "algorithm" and BY_FILE[mode_doc][0] in texts:
    NREQ = BY_FILE[mode_doc][0]
elif "PROM-03" in texts:
    NREQ = "PROM-03"
else:
    NREQ = None
if NREQ:
    BASE, BREQ, BUNST = texts[NREQ], NREQ, allow_unstamped
    print("INFO NEGCTL base: " + BY_REQ[NREQ][1])
else:
    BASE, BREQ, BUNST = SYN, SYN_REQ, True
    print("INFO NEGCTL base: synthetic PROM-03-profile doc")
BPRIM = BY_REQ[BREQ][2]


def scratch(text):
    """Round-trip a mutated copy through a temp file (never inside the repo)."""
    q = os.path.join(tmpd, "negctl.md")
    with open(q, "w", encoding="utf-8") as f:
        f.write(text)
    return read(q)


def into_section(text, heading, line):
    m = re.search(r"(?m)^## " + re.escape(heading) + r"\s*$", text)
    if not m:
        return text + "\n" + line + "\n"
    return text[:m.end()] + "\n\n" + line + "\n" + text[m.end():]


A1b = a1(BASE, BREQ, BUNST)
A2b = a2(BASE, BREQ, False)[0]
A3b = a3(BASE)
A4b = a4(BASE, BREQ)
neg = [
    ("A1 promoted_from sha -> 0000000", "A1",
     lambda t: t.replace(BPRIM + "@" + PIN, BPRIM + "@0000000", 1)),
    ("A1 promoted_from path -> the improvement SUMMARY.md", "A1",
     lambda t: t.replace(BPRIM + "@" + PIN, os.path.dirname(BPRIM) + "/SUMMARY.md@" + PIN, 1)),
    ("A2 doc truncated to 100 lines", "A2", lambda t: "\n".join(t.split("\n")[:100]) + "\n"),
    ("A2 '## Extra' appended after As Built", "A2", lambda t: t.rstrip("\n") + "\n\n## Extra\n\nMore.\n"),
    ("A2 wrong sha in the Verified line", "A2",
     lambda t: re.sub(r"(?m)^(Verified \d{4}-\d{2}-\d{2} at `)[0-9a-f]{12}(`\.)$", r"\g<1>0000000000ff\g<2>", t, count=1)),
    ("A2 Sources row research/does-not-exist-at-pin.md", "A2",
     lambda t: t.replace("| Path | Role |\n|---|---|\n", "| Path | Role |\n|---|---|\n| `research/does-not-exist-at-pin.md` | research |\n", 1)),
    ("A2 Foo.h:120 line citation inserted", "A2", lambda t: into_section(t, "Algorithm", "See Foo.h:120 for the loop.")),
    ("A3 one Kind -> target", "A3",
     lambda t: re.sub(r"\| (measured as built|prototype|derived) \|[ \t]*$", "| target |", t, count=1, flags=re.M)),
    ("A4 O-GrainScatter inserted into Algorithm", "A4", lambda t: into_section(t, "Algorithm", "As in O-GrainScatter.")),
    ("A4 D-12 inserted", "A4", lambda t: into_section(t, "Problem", "Per D-12 this holds.")),
    ("A4 3.4.0 inserted into Problem", "A4", lambda t: into_section(t, "Problem", "Since 3.4.0 the snapshot holds.")),
]
for name, cls, f in neg:
    m = scratch(f(BASE))
    if m == BASE:
        fails += 1
        print("FAIL NEGCTL " + name + "  mutation not applied")
        continue
    if cls == "A1":
        negctl(name, A1b, a1(m, BREQ, BUNST))
    elif cls == "A2":
        negctl(name, A2b, a2(m, BREQ, False)[0])
    elif cls == "A3":
        negctl(name, A3b, a3(m))
    else:
        negctl(name, A4b, a4(m, BREQ))

# e-mail in a PROM-01-profile body
E_BASE = texts.get("PROM-01", SYN)
negctl("A4 e-mail address in a PROM-01-profile body", a4(E_BASE, "PROM-01"),
       a4(scratch(into_section(E_BASE, "Problem", "Contact: someone@example.org.")), "PROM-01"))
# A5(i): a synthetic non-empty paper git log
negctl("A5 non-empty paper git log is reported", a5i(""), a5i("0123456789abcdef0123456789abcdef01234567\n"))
# A6: synthetic commit file lists
negctl("A6 phase commit touching plugins/O-Freeze/CMakeLists.txt", a6([], [], False),
       a6([("f" * 40, "docs(30-04): x", ["research/spectral-diffusion-freeze.md", "plugins/O-Freeze/CMakeLists.txt"])], [], False))
negctl("A6 phase commit touching modules/registry.yaml", a6([], [], False),
       a6([("e" * 40, "docs(30-07): x", ["modules/registry.yaml"])], [], False))
negctl("A6 full mode: a doc on disk without its one-file commit", a6([], [], True),
       a6([], ["research/spectral-diffusion-freeze.md"], True))
# A7: adoption table missing one consumer (synthetic rows built from the PIN grep)
AD_ROWS = "\n".join("| %s | 1.0.0 | CounterRng | none | %s |" % (c, MODULE_VERSION) for c in CONSUMERS)
AD_OK = "## Adoption\n\n" + AD_HEADER + "\n|---|---|---|---|---|\n" + AD_ROWS + "\n"
AD_BAD = "## Adoption\n\n" + AD_HEADER + "\n|---|---|---|---|---|\n" + "\n".join(AD_ROWS.split("\n")[1:]) + "\n"
a7ok = a7(AD_OK, CONSUMERS, MODULE_VERSION)
if a7ok or not CONSUMERS:
    fails += 1
    print("FAIL POSCTL A7 synthetic full adoption table  " + str(a7ok or ["no consumers at PIN: vacuous"])[:300])
negctl("A7 adoption table missing one consumer", a7ok, a7(AD_BAD, CONSUMERS, MODULE_VERSION))

# Nielsen overlap (only when the paper is present locally; counts and line numbers only)
if run_a5 and paper_grams is not None:
    words = paper_raw_tokens[200:212] if len(paper_raw_tokens) >= 212 else paper_raw_tokens[:12]
    planted_line = ", ".join(w.title() for w in words) + "."
    N_BASE = texts.get("PROM-01", SYN)
    q = os.path.join(tmpd, "nielsen-negctl.md")
    with open(q, "w", encoding="utf-8") as f:
        f.write(N_BASE.rstrip("\n") + "\n" + planted_line + "\n")
    planted = read(q)
    os.remove(q)
    del planted_line, words
    b_runs, _ = overlap(N_BASE, paper_grams)
    runs, lines = overlap(planted, paper_grams)
    if runs > b_runs:
        print("PASS NEGCTL nielsen-overlap: a run differing from the paper only in case and punctuation is reported "
              "(%d run(s), doc line(s) %s)" % (runs, lines[-1:]))
    else:
        fails += 1
        print("FAIL NEGCTL nielsen-overlap  mutation not detected: check is vacuous")
elif run_a5:
    skip("NEGCTL nielsen-overlap", "paper text not present locally")

print("PASS" if fails == 0 else "FAILED: %d assertion(s)" % fails)
sys.exit(1 if fails else 0)
PY
