#!/usr/bin/env bash
# Phase 31 (DSP Technique Gap Docs) test script (31 D-27, D-26, D-28).
#
# Usage:
#   bash .claude/scripts/tests/test-phase31-gap-docs.sh                       # all eleven docs + phase invariants
#   bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/<f>.md # one doc + phase invariants (D-26)
#   flags: --allow-unstamped (skip the last_verified / juce_version presence check)
#          --skip-length     (skip the 150-600 line check)
#
# WHAT IT CLAIMS (PIN is read from 31-MANIFEST.md; planner decisions PD-1..PD-14 of 31-01-PLAN.md):
#   A1 frontmatter: the doc exists; plugins is a non-empty list of PLUGINS.md names; status current,
#      stages [2], agents [dsp, research], domain dsp, the PD-7 type; no promoted_from key (D-16);
#      stamped last_verified and juce_version == the CI pin (.github/juce-version.txt).
#   A1u union (full mode only): the nine SC1 plugins are a subset of the union of every doc's plugins.
#   Controls: POSCTL proves one synthetic stamped doc per profile (base, alt, module) passes; one NEGCTL
#   per predicate proves each predicate can fail (a mutation counts only when it adds a problem the
#   base did not have; a mutation that leaves the text unchanged is itself a FAIL).
#
# WHAT IT DOES NOT CLAIM
#   * Content correctness: whether a number or a statement matches the shipped code is the claim-check's
#     job (doc_protocol D10), not this script's.
#   * Parameter IDs in a body are not machine-checked.
#
# Read-only on the tree: temp files live only under tempfile.mkdtemp() and are removed at exit.
# stdlib + PyYAML; no network. Exit 0 = no FAIL, 1 = a FAIL, 2 = usage error.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
cd "$ROOT" || exit 1
exec python3 -I - "$ROOT" "$@" <<'PY'
import atexit, os, re, shutil, subprocess, sys, tempfile
import yaml

root = sys.argv[1]
os.chdir(root)
args = sys.argv[2:]
PD = ".planning/phases/31-dsp-technique-gap-docs"

fails = 0
skips = 0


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


def not_applied(name):
    global fails
    fails += 1
    print("FAIL NEGCTL " + name + "  mutation not applied")


def skip(name, reason):
    global skips
    skips += 1
    print("SKIP " + name + "  " + reason)


def usage(msg):
    print("usage: test-phase31-gap-docs.sh [--doc research/<file>.md] [--allow-unstamped] [--skip-length]  (" + msg + ")",
          file=sys.stderr)
    sys.exit(2)


def read(p):
    with open(p, encoding="utf-8") as f:
        return f.read()


def git(*a):
    return subprocess.run(["git"] + list(a), capture_output=True, text=True)


def footer():
    print(("PASS (%d skipped)" % skips) if fails == 0 else ("FAILED: %d assertion(s) (%d skipped)" % (fails, skips)))
    sys.exit(1 if fails else 0)


tmpd = tempfile.mkdtemp()
atexit.register(shutil.rmtree, tmpd, True)

# ---------------------------------------------------------------- constants
# (req, file, profile, type, ext_min, required_tokens)   PD-6 profiles, PD-7 types, PD-10 ext_min, PD-11 tokens
DOCS = [
    ("DSP-01a", "research/linkwitz-riley-multiband-crossovers.md", "alt", "algorithm", 1,
     ["dynamics-processing-compression-limiting.md"]),
    ("DSP-01b", "research/sidechain-routing-and-detector-filtering.md", "base", "algorithm", 0,
     ["host-format-quirks.md#host-au-unrouted-sidechain-silence", "host-format-quirks.md#host-bypass-sidechain-leak",
      "(memory: `pattern_sc_filter_needs_nyquist_clamp`)"]),
    ("DSP-01c", "research/mid-side-processing.md", "base", "algorithm", 0, []),
    ("DSP-02", "research/virtual-analog-oscillators-polyblep.md", "base", "algorithm", 1,
     ["wavetable-synthesis-comprehensive.md"]),
    ("DSP-03", "research/subtractive-filters-zdf-svf.md", "alt", "algorithm", 1,
     ["plugins/O-simpleSubtractive/.planning/research/ARCHITECTURE.md",
      "(memory: `pattern_biquad_family_switch_and_near_nyquist_park_click`)", "parametric-eq-filter-design.md"]),
    ("DSP-04", "research/additive-synthesis-partial-bank.md", "base", "algorithm", 0, []),
    ("DSP-05", "research/sampler-beatmaker-design.md", "alt", "reference", 0,
     ["(memory: `project_o_microtonalsampler_cc_dynamic_crossfade`)",
      "(memory: `project_o_microtonalsampler_keyswitch_optin_default`)"]),
    ("DSP-06", "research/voice-allocation-rt-safe-stealing.md", "alt", "reference", 0,
     ["juce8-realtime-safety-traps.md#rt-stock-synthesiser", "plugins/O-simpleWavetable/Source/WtSynthesiser.h",
      "(memory: `pattern_voice_steal_returns_same_pitch_hides_string_change`)", "modules/tuning/note-expression/README.md",
      ".claude/skills/spike-findings-VST-development/SKILL.md",
      "(memory: `pattern_note_expression_module_same_block_pitch_keyed`)", "(memory: `project_o_lyrica_spike_reference`)"]),
    ("DSP-07", "research/metering-ballistics-true-peak.md", "alt", "algorithm", 1,
     ["gain-staging-metering-loudness-textbook-research.md", "dynamics-processing-compression-limiting.md"]),
    ("DSP-08", "research/analog-eq-modelling.md", "module", "algorithm", 1,
     ["juce8-realtime-safety-traps.md#rt-coeffs-make-rt", "modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h",
      "parametric-eq-filter-design.md"]),
    ("DSP-09", "research/karplus-strong-simple-physical-models.md", "base", "algorithm", 1,
     ["bow-string-friction-models.md", "modules/synthesis/bow-friction/README.md",
      "physical-modeling-research-agent-3-physical-modelling-optimization.md"]),
]
BY_REQ = {d[0]: d for d in DOCS}
BY_FILE = {d[1]: d for d in DOCS}
ELEVEN = [d[1] for d in DOCS]
_BASE = ["Sources", "Problem", "Algorithm", "Key numbers", "How it was verified", "Pitfalls", "As Built"]
_ALT = ["Sources", "Problem", "Algorithm", "Key numbers", "How it was verified", "Alternatives not built", "Pitfalls",
        "As Built"]
_MODULE = ["Sources", "Problem", "Algorithm", "Module variant", "Key numbers", "How it was verified",
           "Alternatives not built", "Pitfalls", "As Built"]
PROFILES = {"base": _BASE, "alt": _ALT, "module": _MODULE}
SC1 = ["O-Comp", "O-MultiBandCompressor", "O-AnalogEQ", "O-MicrotonalSampler", "O-simpleSubtractive",
       "O-simpleAdditive", "O-simpleSampler", "O-simpleBeatmaker", "O-simplePhysicalModelSynth"]
KN_HEADER = "| Quantity | Value | Conditions | Source | Kind |"
KN_KINDS = {"measured as built", "prototype", "derived"}
AB_HEADER = "| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |"
AB_STATUS = {"shipped", "shipped as written", "shipped differently", "not built"}   # PD-1
SRC_HEADER = "| Path | Role |"
REPO_ROLES = {"shipped code", "shipped test", "module README", "module header", "module manifest", "plugin research",
              "plugin verification", "CHANGELOG", "cmake"}                          # PD-2
NONREPO_ROLES = {"memory slug", "external", "JUCE 8.0.15 source"}
VERSIONS_HEADER = "| Plugin or module | Version at PIN | Version source | CHANGELOG head | Newest tag | Published |"
MEM_CELL_RE = re.compile(r"(?:^\(memory: \x60[A-Za-z0-9][A-Za-z0-9_-]*\x60\)$)")
DECISION_RE = re.compile(r"(?<![\w-])[DQ]-\d+\b")
SEMVER_RE = re.compile(r"\b\d+\.\d+\.\d+\b")
# Phase 30 review IN-07: Foo.h:120, Foo.h:L120, Foo.h#L120, Foo.h line 120, Foo.h, line 120, (l. 120).
# A bare "line 64" with no file name before it is not a citation.
LINECITE_RE = re.compile(r"[\w./-]+\.[A-Za-z][A-Za-z0-9]{0,5}(?::L?\d+\b|#L\d+\b|\x60?,?[ \t]+lines?[ \t]+\d+\b)"
                         r"|\(l{1,2}\.[ \t]*\d+")
PHASE_SUBJ_RE = re.compile(r"^\w+\(31(-\d{2}b?)?\):")
URL_RE = re.compile(r"https?://")
FETCH_RE = re.compile(r"fetched \d{4}-\d{2}-\d{2}")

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
        usage(mode_doc + " is not one of the eleven Phase 31 docs")
full = mode_doc is None

# ---------------------------------------------------------------- PIN and shared facts
try:
    man = read(PD + "/31-MANIFEST.md")
    PIN = re.search(r"(?m)^PIN: \x60([0-9a-f]{12})\x60$", man).group(1)
except Exception as e:  # noqa: BLE001 - any failure here means no PIN
    case("PIN parsed from 31-MANIFEST.md", ["no line PIN: `<12 hex>` in " + PD + "/31-MANIFEST.md (" + type(e).__name__ + ")"])
    footer()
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


# ---------------------------------------------------------------- manifest versions (PD-12)
def parse_versions(man_text):
    """name -> (version, newest tag, published) from every data row of `## Versions and tags at PIN`."""
    _, secs = sections(man_text)
    vs = section(secs, "Versions and tags at PIN")
    rows = table(vs, VERSIONS_HEADER) if vs is not None else None
    if rows is None:
        return None
    out = {}
    for r in rows:
        if len(r) >= 6:
            out[r[0].strip("` ")] = (r[1], r[4], r[5])
    return out


VERSIONS = parse_versions(man)
if VERSIONS is None:
    case("versions table parsed from 31-MANIFEST.md", ["no `## Versions and tags at PIN` table with header " + VERSIONS_HEADER])
    VERSIONS = {}
else:
    print("INFO versions table: %d row(s)" % len(VERSIONS))


# ---------------------------------------------------------------- assertion classes
def a1(text, req, unstamped):
    _, file, _, dtype, _, _ = BY_REQ[req]
    p = []
    fm, _ = split_fm(text)
    if fm is None:
        return ["frontmatter missing or not YAML"]
    pl = fm.get("plugins")
    if not isinstance(pl, list) or not pl:
        p.append("plugins missing or empty")
    else:
        for n in pl:
            if n not in PLUGIN_NAMES:
                p.append("plugins entry not a PLUGINS.md name: " + str(n))
    if fm.get("status") != "current":
        p.append("status is not current")
    if fm.get("stages") != [2]:
        p.append("stages is not [2]")
    if fm.get("agents") != ["dsp", "research"]:
        p.append("agents is not [dsp, research]")
    if fm.get("domain") != "dsp":
        p.append("domain is not dsp")
    if fm.get("type") != dtype:
        p.append("type is not " + dtype)
    if "promoted_from" in fm:
        p.append("promoted_from present (D-16 forbids it)")
    if not unstamped:
        if "last_verified" not in fm or not fm.get("last_verified"):
            p.append("last_verified missing")
        if "juce_version" not in fm or str(fm.get("juce_version")) != JUCE_PIN:
            p.append("juce_version missing or not " + JUCE_PIN)
    return p


def plugins_of(text):
    fm, _ = split_fm(text)
    pl = fm.get("plugins") if fm else None
    return [n for n in pl if isinstance(n, str)] if isinstance(pl, list) else []


def a1u(plugin_lists):
    union = set()
    for pl in plugin_lists:
        union.update(pl)
    return ["union of plugins misses SC1 plugin " + n for n in SC1 if n not in union]


# ---------------------------------------------------------------- per-doc cases
selected = [BY_FILE[mode_doc]] if mode_doc else DOCS
texts = {}
for req, file, profile, _, _, _ in selected:
    if not os.path.isfile(file):
        case("A1 " + file, ["missing file"])
        for cls in ("A2 shape", "A3 key numbers", "A4 body hygiene", "A5 externals", "A6 required citations"):
            skip(cls + " " + file, "missing file")
        continue
    t = read(file)
    texts[req] = t
    case("A1 " + file, a1(t, req, allow_unstamped))

# ---------------------------------------------------------------- phase invariants
if not full:
    skip("A1u SC1 union", "--doc mode")
elif len(texts) < len(DOCS):
    skip("A1u SC1 union", "%d of %d docs missing" % (len(DOCS) - len(texts), len(DOCS)))
else:
    case("A1u SC1 union", a1u([plugins_of(t) for t in texts.values()]))

# ---------------------------------------------------------------- positive controls
SYN_PLUGINS = {"DSP-01a": ["O-MultiBandCompressor"], "DSP-01b": ["O-Comp", "O-MultiBandCompressor"],
               "DSP-08": ["O-AnalogEQ", "O-Marimba"]}
SYN_DEFAULT_PLUGINS = ["O-Comp", "O-simpleSubtractive"]


def shipped_cell(name):
    ver, tag, pub = VERSIONS.get(name, ("0.0.0", "none", "no"))
    if pub == "yes":
        return "%s (published, tag %s)" % (ver, tag)
    return "%s (installed, not published; newest tag %s)" % (ver, tag)


def synthetic(req):
    """A stamped doc of req's profile that must pass every assertion class."""
    _, file, profile, dtype, ext_min, tokens = BY_REQ[req]
    plugins = SYN_PLUGINS.get(req, SYN_DEFAULT_PLUGINS)
    src_rows = ["| `plugins/O-Comp/CHANGELOG.md` | CHANGELOG |",
                "| (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`) | memory slug |",
                "| Example Author, An example primary source (https://example.org/primary, fetched 2026-11-20) | external |",
                "| `modules/juce_dsp/processors/juce_IIRFilter.h` | JUCE 8.0.15 source |"]
    body_tokens = []
    for tok in tokens:
        if tok.startswith("(memory: "):
            src_rows.append("| " + tok + " | memory slug |")
        elif tok.startswith(("plugins/", "modules/", ".claude/")):
            role = ("module README" if tok.endswith("README.md") and tok.startswith("modules/") else
                    "module header" if tok.startswith("modules/") else
                    "shipped code" if "/Source/" in tok else "plugin research")
            src_rows.append("| `" + tok + "` | " + role + " |")
        else:
            body_tokens.append("- Background theory: [the existing doc](" + tok + ").")
    L = ["---",
         'title: "Synthetic positive control"',
         "created: 2026-11-20",
         "last_verified: 2026-11-20",
         'juce_version: "' + JUCE_PIN + '"',
         'summary: "Synthetic doc built in memory by the Phase 31 test script to prove every assertion can pass."',
         "domain: dsp", "type: " + dtype,
         "keywords: [synthetic, positive-control, test]",
         "stages: [2]", "agents: [dsp, research]", "status: current",
         "plugins: [" + ", ".join(plugins) + "]",
         "---", "",
         "# Synthetic positive control", "",
         "A synthetic technique used only to prove the assertions can pass.", "",
         "- Split the band with a fourth-order network.",
         "- Sum the bands back to a flat response.",
         "- Smooth every gain change over one block.", "",
         "## Sources", "",
         SRC_HEADER, "|---|---|"] + src_rows + ["",
         "All paths read at `" + PIN + "`.", "",
         "## Problem", "", "The single-band detector reacts to the wrong part of the spectrum.", "",
         "## Algorithm", "", "Split, process each band, then sum the bands back together.", ""]
    if profile == "module":
        L += ["## Module variant", "", "O-Marimba links the module variant; the table below names its differences.", ""]
    L += ["## Key numbers", "",
          KN_HEADER, "|---|---|---|---|---|",
          "| Crossover slope | 24 dB/oct | any rate | shipped code, grep `slope` | measured as built |",
          "| Summing ripple | 0.01 dB | 48 kHz, 512 samples | VERIFICATION gate | measured as built |",
          "| Bands | 4 | any rate | prototype output | prototype |",
          "| Phase at the split | 360 degrees | fourth order | the maths | derived |", "",
          "## How it was verified", "", "Gates are described, not re-run here.", ""]
    if profile in ("alt", "module"):
        L += ["## Alternatives not built", "",
              "- **A steeper network.** It trades latency for slope (https://example.org/alt, fetched 2026-11-20).", ""]
    L += ["## Pitfalls", "", "A gain change without a ramp clicks."] + body_tokens + [""]
    k = 0
    while len(L) < 140:
        k += 1
        L.insert(L.index("## Pitfalls") + 2, "Filler line %d of the synthetic positive control." % k)
    rows = ["| %s | shipped | %s | none | `plugins/%s/CMakeLists.txt` (grep `VERSION`) | none |" % (n, shipped_cell(n), n)
            for n in plugins]
    if profile == "module":
        rows.append("| `modules/effects/analog-eq-unit` | shipped differently | 1.4.0 (module; ships inside O-Marimba) "
                    "| coefficient API | `modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h` (grep `Coefficients`) | none |")
    L += ["## As Built", "",
          "Verified 2026-11-20 at `" + PIN + "`.", "",
          AB_HEADER, "|---|---|---|---|---|---|"] + rows + [""]
    while len(L) < 160:
        L.append("")
    return "\n".join(L) + "\n"


SYN = {r: synthetic(r) for r in BY_REQ}
for preq, pname in (("DSP-01b", "base"), ("DSP-01a", "alt"), ("DSP-08", "module")):
    s = SYN[preq]
    pos = a1(s, preq, False)
    label = "synthetic %s-profile doc (%s, stamped) passes A1" % (pname, preq)
    if pos:
        fails += 1
        print("FAIL POSCTL " + label + "  " + str(pos)[:600])
    else:
        print("PASS POSCTL " + label)

# ---------------------------------------------------------------- negative controls
# Base: the doc under test (--doc) when present, else the first real doc present, else the synthetic DSP-01b doc.
if mode_doc and BY_FILE[mode_doc][0] in texts:
    BREQ = BY_FILE[mode_doc][0]
elif texts:
    BREQ = next(d[0] for d in DOCS if d[0] in texts)
else:
    BREQ = None
if BREQ:
    BASE, BUNST = texts[BREQ], allow_unstamped
    print("INFO NEGCTL base: " + BY_REQ[BREQ][1])
else:
    BREQ, BASE, BUNST = "DSP-01b", SYN["DSP-01b"], False
    print("INFO NEGCTL base: synthetic DSP-01b doc")
SBASE = SYN[BREQ]


def scratch(text):
    """Round-trip a mutated copy through a temp file (never inside the repo)."""
    q = os.path.join(tmpd, "negctl.md")
    with open(q, "w", encoding="utf-8") as f:
        f.write(text)
    return read(q)


def mutate_fm(text, fn):
    """Apply fn to the parsed frontmatter dict; return text unchanged when fn changes nothing."""
    m = re.match(r"---\n(.*?)\n---\n", text, re.S)
    if not m:
        return text
    fm = yaml.safe_load(m.group(1))
    if not isinstance(fm, dict):
        return text
    before = yaml.safe_dump(fm, sort_keys=False)
    fn(fm)
    after = yaml.safe_dump(fm, sort_keys=False, default_flow_style=None, allow_unicode=True)
    if yaml.safe_dump(fm, sort_keys=False) == before:
        return text
    return "---\n" + after.rstrip("\n") + "\n---\n" + text[m.end():]


def _set(k, v):
    def f(fm):
        fm[k] = v
    return f


def _del(k):
    def f(fm):
        fm.pop(k, None)
    return f


def _add_plugin(n):
    def f(fm):
        pl = fm.get("plugins") if isinstance(fm.get("plugins"), list) else []
        if n not in pl:
            fm["plugins"] = list(pl) + [n]
    return f


def _swap_type(fm):
    fm["type"] = "reference" if fm.get("type") == "algorithm" else "algorithm"


def run_neg(name, base, mutate, check):
    """Mutate base (fall back to the synthetic of the same req when the mutation does not apply) and require a new problem."""
    m = scratch(mutate(base))
    b = base
    if m == base and base is not SBASE:
        b = SBASE
        m = scratch(mutate(SBASE))
    if m == b:
        not_applied(name)
        return
    negctl(name, check(b), check(m))


# Stamp predicates are exercised with unstamped=False on a stamped base (WR-04).
STAMP_BASE = SBASE if any(p.startswith(("last_verified", "juce_version")) for p in a1(BASE, BREQ, False)) else BASE
A1chk = lambda t: a1(t, BREQ, BUNST)
A1stamp = lambda t: a1(t, BREQ, False)
neg_a1 = [
    ("A1 plugins emptied", lambda t: mutate_fm(t, _set("plugins", [])), A1chk),
    ("A1 O-Nope added to plugins", lambda t: mutate_fm(t, _add_plugin("O-Nope")), A1chk),
    ("A1 status -> draft", lambda t: mutate_fm(t, _set("status", "draft")), A1chk),
    ("A1 stages -> [3]", lambda t: mutate_fm(t, _set("stages", [3])), A1chk),
    ("A1 agents -> [dsp]", lambda t: mutate_fm(t, _set("agents", ["dsp"])), A1chk),
    ("A1 domain -> tooling", lambda t: mutate_fm(t, _set("domain", "tooling")), A1chk),
    ("A1 type swapped", lambda t: mutate_fm(t, _swap_type), A1chk),
    ("A1 promoted_from added", lambda t: mutate_fm(t, _set("promoted_from", "research/README.md@" + PIN)), A1chk),
]
for name, mut, chk in neg_a1:
    run_neg(name, BASE, mut, chk)
for name, mut in (("A1 juce_version -> \"8.0.14\"", lambda t: mutate_fm(t, _set("juce_version", "8.0.14"))),
                  ("A1 last_verified removed", lambda t: mutate_fm(t, _del("last_verified")))):
    m = scratch(mut(STAMP_BASE))
    if m == STAMP_BASE:
        not_applied(name)
    else:
        negctl(name, A1stamp(STAMP_BASE), A1stamp(m))
negctl("A1u synthetic union missing O-simpleBeatmaker", a1u([SC1]),
       a1u([[n for n in SC1 if n != "O-simpleBeatmaker"]]))

footer()
PY
