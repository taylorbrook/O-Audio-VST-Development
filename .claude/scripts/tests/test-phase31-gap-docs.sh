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
#   A2 shape: 150-600 lines (INFO above 400, PD-13); the `##` headings outside fences equal the doc's PD-6
#      profile exactly; Sources holds the `| Path | Role |` table whose every Role (trailing parenthetical
#      removed) is in the PD-2 vocabulary: repo-role rows hold one backticked path that resolves at PIN
#      (git cat-file -e), memory rows are exactly (memory: `<slug>`), external rows carry a fetch date or
#      [UNVERIFIED], JUCE rows hold a backticked modules/juce_ path; the line "All paths read at `<PIN>`.";
#      As Built opens with "Verified <date> at `<PIN>`.", carries the Phase 29 table, every Status is in the
#      PD-1 set, every Subject starts with a PLUGINS.md name or a backticked modules/ path, plugin rows and
#      the plugins list match both ways (D-05), every plugin row's Shipped cell holds the manifest version
#      and the manifest's published / "installed, not published" state (PD-12); no file:line citation
#      anywhere (Phase 30 review IN-07 forms).
#   A3 key numbers: the header, >= 4 rows, every Source set and free of URLs and the word external
#      (D-11, PD-10), every Kind valid.
#   A4 body hygiene (D-13): preamble and every section except Sources, Module variant and As Built (fences
#      included) name no PLUGINS.md plugin, no plugins/ path, no decision id, no version triple other than
#      the JUCE pin.
#   A5 externals (D-11, PD-10): every non-fence line with a URL carries "fetched <yyyy-mm-dd>" or
#      [UNVERIFIED]; the count of external Sources rows is between the doc's minimum and 3; every URL on a
#      non-fence line is one of the Sources external rows' URLs ("body URL not in Sources", WR-05).
#   A6 required citations (PD-11, SC3): each of the doc's required tokens occurs in the doc.
#   A7 commit scope (D-27, D-28): no `<type>(31[-NN[b]]):` commit in PIN..HEAD (files listed with
#      git show --name-only --no-renames) touches plugins/, modules/, agent memory, the compaction
#      snapshot, state.json, the paper or a gate-report.json, or any research/*.md other than the eleven;
#      full mode also needs, for each doc on disk, one such commit whose file list is exactly that doc.
#      Both modes: `git log PIN..HEAD` must exit 0, and 0 phase commits while any of the eleven docs exists
#      on disk is a FAIL (WR-06).
#   Controls: POSCTL proves one synthetic stamped doc per profile (base, alt, module) passes A1-A6; one
#   NEGCTL per predicate proves each predicate can fail: a control passes only when the mutation adds a
#   problem new to it (doc line numbers normalised) that contains the control's expected substring; a
#   mutation that leaves the text unchanged is itself a FAIL. The companion sweep
#   test-phase31-gap-docs-mutations.sh neutralises each predicate in turn and proves every one is killed. The A7 extraction is
#   exercised on a real rename commit in a temp repo (WR-06); the Sources resolution control uses a path
#   that exists at HEAD and on disk but not at PIN and asserts that precondition first (WR-02, WR-03).
#
# WHAT IT DOES NOT CLAIM
#   * Content correctness: whether a number or a statement matches the shipped code is the claim-check's
#     job (doc_protocol D10), not this script's.
#   * Parameter IDs in a body are not machine-checked; neither are memory text, quoted standard text or
#     the lint-trapped API spellings (research-lint.py and the D11(c) scan own those).
#   * A Sources path is checked to exist at PIN, not that the doc read it there.
#
# Temp files live only under tempfile.mkdtemp() and are removed at exit.
# Read-only on the tree, also under an inherited GIT_DIR / GIT_INDEX_FILE / GIT_WORK_TREE: every git call runs
# with GIT_* removed, and the temp repo's isolation is asserted against a decoy (CR-01).
# stdlib + PyYAML; no network. Exit 0 = no FAIL, 1 = a FAIL, 2 = usage error.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
cd "$ROOT" || exit 1
exec python3 -I - "$ROOT" "$@" <<'PY'
import atexit, contextlib, hashlib, os, re, shutil, subprocess, sys, tempfile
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


def norm_problem(p):
    """Doc line numbers removed, so a problem shifted by a mutation is not counted as new (IN-04)."""
    return re.sub(r"doc line \d+", "doc line N", p)


def negctl(name, base_probs, mut_probs, expect):
    """Detected = the mutated copy has a problem, new to it after line-number normalisation, containing expect."""
    global fails
    base_n = {norm_problem(p) for p in base_probs}
    new = [p for p in mut_probs if norm_problem(p) not in base_n]
    if any(expect in p for p in new):
        print("PASS NEGCTL " + name)
    else:
        fails += 1
        print("FAIL NEGCTL " + name + "  expected a new problem containing " + repr(expect) + "; new problems: "
              + str(new)[:300])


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


def clean_git_env():
    """The environment minus every GIT_* variable, read afresh on each call (CR-01)."""
    return {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}


def git(*a):
    return subprocess.run(["git"] + list(a), capture_output=True, text=True, env=clean_git_env())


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
BODY_URL_RE = re.compile(r"https?://[^\s)\]>|]+")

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
                                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                                              env=clean_git_env()).returncode == 0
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


def strip_paren(role):
    return re.sub(r"\s*\([^)]*\)\s*$", "", role).strip()


def src_rows(text):
    _, body = split_fm(text)
    _, secs = sections(body)
    src = section(secs, "Sources")
    return table(src, SRC_HEADER) if src is not None else None


def subject_plugin(subj):
    for n in PLUGIN_NAMES:
        if re.match(re.escape(n) + r"(?![\w-])", subj):
            return n
    return None


def a2(text, req, skip_len):
    profile = BY_REQ[req][2]
    p, info = [], []
    n = len(text.splitlines())
    if not skip_len and not (150 <= n <= 600):
        p.append("length %d outside 150-600" % n)
    if n > 400:
        info.append("length %d above the 400-line target (PD-13): record the reason in the SUMMARY" % n)
    fm, body = split_fm(text)
    _, secs = sections(body)
    heads = [h for h, _ in secs]
    if heads != PROFILES[profile]:
        p.append("## sequence %r != %r" % (heads, PROFILES[profile]))
    src = section(secs, "Sources")
    if src is None:
        p.append("no Sources section")
    else:
        rows = table(src, SRC_HEADER)
        if rows is None:
            p.append("Sources has no " + SRC_HEADER + " table")
        else:
            for r in rows:
                if len(r) < 2:
                    p.append("Sources row has %d cell(s): %r" % (len(r), r))
                    continue
                path, role = r[0], strip_paren(r[1])
                if role in REPO_ROLES:
                    ticks = re.findall(r"\x60([^\x60]+)\x60", path)
                    if len(ticks) != 1:
                        p.append("Sources repo-role row needs exactly one backticked path: " + path)
                        continue
                    rp = ticks[0].split("#", 1)[0]
                    if not resolves(rp):
                        p.append("Sources path does not resolve at PIN: " + rp)
                elif role == "memory slug":
                    if not MEM_CELL_RE.match(path):
                        p.append("Sources memory row is not exactly (memory: `<slug>`): " + path)
                elif role == "external":
                    if not (FETCH_RE.search(path) or "[UNVERIFIED]" in path):
                        p.append("Sources external row has neither a fetch date nor [UNVERIFIED]: " + path)
                elif role == "JUCE 8.0.15 source":
                    if not re.search(r"\x60modules/juce_[^\x60]+\x60", path):
                        p.append("Sources JUCE row has no backticked modules/juce_ path: " + path)
                else:
                    p.append("Sources Role not in the PD-2 vocabulary: " + r[1])
        if ("All paths read at `%s`." % PIN) not in src.split("\n"):
            p.append("Sources lacks the line: All paths read at `<PIN>`.")
    fm_pl = plugins_of(text)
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
            seen = set()
            for r in rows:
                if len(r) < 6:
                    p.append("As Built row has %d cell(s): %r" % (len(r), r))
                    continue
                if r[1] not in AB_STATUS:
                    p.append("As Built Status cell invalid: " + r[1])
                name = subject_plugin(r[0])
                if name is None:
                    if not re.match(r"^\x60modules/[^\x60]+\x60", r[0]):
                        p.append("As Built Subject starts with neither a PLUGINS.md name nor a backticked modules/ path: " + r[0])
                    continue
                seen.add(name)
                if name not in fm_pl:
                    p.append("As Built row for " + name + " but plugins does not list it")
                v = VERSIONS.get(name)
                if v is None:
                    p.append("no manifest versions row for " + name)
                    continue
                ver, _, pub = v
                if not re.search(r"(?<![\d.])" + re.escape(ver) + r"(?!\.?\d)", r[2]):
                    p.append("As Built Shipped cell for %s lacks the version at PIN %s: %s" % (name, ver, r[2]))
                if pub == "yes":
                    if "published" not in r[2] or "not published" in r[2]:
                        p.append("As Built Shipped cell for %s must say published (manifest: yes): %s" % (name, r[2]))
                elif "installed, not published" not in r[2]:
                    p.append("As Built Shipped cell for %s must say installed, not published (manifest: no): %s" % (name, r[2]))
            for n in fm_pl:
                if n not in seen:
                    p.append("plugins entry " + n + " has no As Built row")
    for k, line in enumerate(text.split("\n"), 1):
        m = LINECITE_RE.search(line)
        if m:
            p.append("line citation at doc line %d: %s" % (k, m.group(0)))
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
        elif URL_RE.search(r[3]) or re.search(r"(?i)\bexternal\b", r[3]):
            p.append("Key numbers Source is a URL or external (D-11): " + r[0])
        if r[4] not in KN_KINDS:
            p.append("Key numbers Kind invalid: " + r[4])
    return p


A4_EXEMPT = ("Sources", "Module variant", "As Built")


def body_of(text):
    _, body = split_fm(text)
    pre, secs = sections(body)
    return "\n".join([pre] + [c for h, c in secs if h not in A4_EXEMPT])


def a4(text, req):
    b = body_of(text)
    p = []
    for m in DECISION_RE.finditer(b):
        p.append("decision id in body: " + m.group(0))
    for name, rx in PLUGIN_RES:
        if rx.search(b):
            p.append("plugin name in body: " + name)
    if "plugins/" in b:
        p.append("plugins/ path in body")
    for m in SEMVER_RE.finditer(b):
        if m.group(0) != JUCE_PIN:
            p.append("version triple in body: " + m.group(0))
    return p


def nonfence_lines(text):
    closer = None
    for k, line in enumerate(text.split("\n"), 1):
        if closer is not None:
            if closer.match(line):
                closer = None
            continue
        m = FENCE_RE.match(line)
        if m:
            run = m.group(1)
            closer = re.compile(r"^ {0,3}" + re.escape(run[0]) + "{" + str(len(run)) + ",}\\s*$")
            continue
        yield k, line


def a5(text, req):
    ext_min = BY_REQ[req][4]
    p = []
    for k, line in nonfence_lines(text):
        if URL_RE.search(line) and not (FETCH_RE.search(line) or "[UNVERIFIED]" in line):
            p.append("URL without a fetch date or [UNVERIFIED] at doc line %d" % k)
    rows = src_rows(text) or []
    n = sum(1 for r in rows if len(r) > 1 and strip_paren(r[1]) == "external")
    if not (ext_min <= n <= 3):
        p.append("%d external Sources row(s), needs %d..3" % (n, ext_min))
    # WR-05: every URL on a non-fence line must be one of the Sources external rows' URLs.
    src_urls = {u.rstrip(".,;:") for r in rows if len(r) > 1 and strip_paren(r[1]) == "external"
                for u in BODY_URL_RE.findall(r[0])}
    body_urls = {u.rstrip(".,;:") for _, line in nonfence_lines(text) for u in BODY_URL_RE.findall(line)}
    for url in sorted(body_urls - src_urls):
        p.append("body URL not in Sources: " + url)
    return p


def a6(text, req):
    return ["required citation missing: " + tok for tok in BY_REQ[req][5] if tok not in text]


def commit_files(repo, sha):
    """Files a commit touches; --no-renames lists both sides of a rename (Phase 30 review WR-01)."""
    out = subprocess.run(["git", "-C", repo, "show", "--name-only", "--no-renames", "--format=", sha],
                         capture_output=True, text=True, env=clean_git_env()).stdout
    return [f for f in out.splitlines() if f]


def a7(commits, docs_on_disk, full_mode):
    """commits: list of (sha, subject, [files]); only subjects matching PHASE_SUBJ_RE are phase commits."""
    p = []
    banned_exact = {".claude/compaction-snapshot.md", ".planning/state.json"}
    phase = [c for c in commits if PHASE_SUBJ_RE.match(c[1])]
    for sha, subj, files in phase:
        for f in files:
            if (f.startswith(("plugins/", "modules/", ".claude/agent-memory/")) or f in banned_exact
                    or f.endswith("nielsen-dafx26.txt") or f.endswith("gate-report.json")):
                p.append("%s %s touches %s" % (sha[:8], subj.split(":")[0], f))
            elif f.startswith("research/") and f.endswith(".md") and f not in ELEVEN:
                p.append("%s %s edits an existing research doc %s (D-14)" % (sha[:8], subj.split(":")[0], f))
    if full_mode:
        for d in docs_on_disk:
            if not any(files == [d] for _, _, files in phase):
                p.append("no phase commit holds exactly " + d)
    return p


def a7_log(rc, err, n_phase, n_docs):
    """WR-06: a failing git log, or 0 phase commits while any of the eleven docs exists, is a FAIL (both modes)."""
    p = []
    if rc != 0:
        p.append("git log " + PIN + "..HEAD failed (exit %d): %s" % (rc, err.strip()[:300]))
    elif n_docs > 0 and n_phase == 0:
        p.append("0 phase commits while %d of the eleven docs exist on disk" % n_docs)
    return p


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
    p2, info = a2(t, req, skip_length)
    for line in info:
        print("INFO " + file + " " + line)
    case("A2 shape " + file, p2)
    case("A3 key numbers " + file, a3(t))
    case("A4 body hygiene " + file, a4(t, req))
    case("A5 externals " + file, a5(t, req))
    case("A6 required citations " + file, a6(t, req))

# ---------------------------------------------------------------- phase invariants
if not full:
    skip("A1u SC1 union", "--doc mode")
elif len(texts) < len(DOCS):
    skip("A1u SC1 union", "%d of %d docs missing" % (len(DOCS) - len(texts), len(DOCS)))
else:
    case("A1u SC1 union", a1u([plugins_of(t) for t in texts.values()]))

commits = []
glog = git("log", "--format=%H%x09%s", PIN + "..HEAD")
if glog.returncode == 0:
    for line in glog.stdout.splitlines():
        sha, _, subj = line.partition("\t")
        if PHASE_SUBJ_RE.match(subj):
            commits.append((sha, subj, commit_files(".", sha)))
print("INFO A7 %d phase commit(s) in %s..HEAD" % (len(commits), PIN))
n_docs_on_disk = sum(1 for d in ELEVEN if os.path.isfile(d))
case("A7 git log and phase-commit presence", a7_log(glog.returncode, glog.stderr, len(commits), n_docs_on_disk))
on_disk = [d for d in ELEVEN if os.path.isfile(d)] if full else []
case("A7 commit scope", a7(commits, on_disk, full))
if full:
    for d in ELEVEN:
        if not os.path.isfile(d):
            skip("A7 one-file commit " + d, "missing file (A1 fails it)")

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
              "- **A steeper network.** It trades latency for slope (https://example.org/primary, fetched 2026-11-20).", ""]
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
    pos = a1(s, preq, False) + a2(s, preq, False)[0] + a3(s) + a4(s, preq) + a5(s, preq) + a6(s, preq)
    label = "synthetic %s-profile doc (%s, stamped) passes A1-A6" % (pname, preq)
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


def run_neg(name, base, mutate, check, expect):
    """Mutate base (fall back to the synthetic of the same req when the mutation does not apply) and require a new
    problem containing expect."""
    m = mutate(base)
    b = base
    if m == base and base is not SBASE:
        b = SBASE
        m = mutate(SBASE)
    if m == b:
        not_applied(name)
        return
    negctl(name, check(b), check(m), expect)


# Stamp predicates are exercised with unstamped=False on a stamped base (WR-04).
STAMP_BASE = SBASE if any(p.startswith(("last_verified", "juce_version")) for p in a1(BASE, BREQ, False)) else BASE
A1chk = lambda t: a1(t, BREQ, BUNST)
A1stamp = lambda t: a1(t, BREQ, False)
neg_a1 = [
    ("A1 plugins emptied", lambda t: mutate_fm(t, _set("plugins", [])), A1chk, "plugins missing or empty"),
    ("A1 O-Nope added to plugins", lambda t: mutate_fm(t, _add_plugin("O-Nope")), A1chk, "not a PLUGINS.md name: O-Nope"),
    ("A1 status -> draft", lambda t: mutate_fm(t, _set("status", "draft")), A1chk, "status is not current"),
    ("A1 stages -> [3]", lambda t: mutate_fm(t, _set("stages", [3])), A1chk, "stages is not [2]"),
    ("A1 agents -> [dsp]", lambda t: mutate_fm(t, _set("agents", ["dsp"])), A1chk, "agents is not [dsp, research]"),
    ("A1 domain -> tooling", lambda t: mutate_fm(t, _set("domain", "tooling")), A1chk, "domain is not dsp"),
    ("A1 type swapped", lambda t: mutate_fm(t, _swap_type), A1chk, "type is not "),
    ("A1 promoted_from added", lambda t: mutate_fm(t, _set("promoted_from", "research/README.md@" + PIN)), A1chk,
     "promoted_from present"),
]
for name, mut, chk, expect in neg_a1:
    run_neg(name, BASE, mut, chk, expect)
for name, mut, expect in (("A1 juce_version -> \"8.0.14\"", lambda t: mutate_fm(t, _set("juce_version", "8.0.14")),
                           "juce_version missing or not"),
                          ("A1 last_verified removed", lambda t: mutate_fm(t, _del("last_verified")), "last_verified missing")):
    m = mut(STAMP_BASE)
    if m == STAMP_BASE:
        not_applied(name)
    else:
        negctl(name, A1stamp(STAMP_BASE), A1stamp(m), expect)
negctl("A1u synthetic union missing O-simpleBeatmaker", a1u([SC1]),
       a1u([[n for n in SC1 if n != "O-simpleBeatmaker"]]), "misses SC1 plugin O-simpleBeatmaker")


# ---- table and section mutation helpers (all return the text unchanged when they find nothing to change)
def into_section(text, heading, line):
    m = re.search(r"(?m)^## " + re.escape(heading) + r"\s*$", text)
    if not m:
        return text
    return text[:m.end()] + "\n\n" + line + "\n" + text[m.end():]


def _table_span(lines, header):
    """(first data-row index, end index) of the table whose header line is exactly header, else None."""
    for k, l in enumerate(lines):
        if l.strip() == header and k + 1 < len(lines) and lines[k + 1].strip().startswith("|"):
            e = k + 2
            while e < len(lines) and lines[e].strip().startswith("|"):
                e += 1
            return k + 2, e
    return None


def _cells(l):
    return [c.strip() for c in l.strip().strip("|").split("|")]


def _row(cells):
    return "| " + " | ".join(cells) + " |"


def insert_row(text, header, row):
    lines = text.split("\n")
    sp = _table_span(lines, header)
    if sp is None:
        return text
    lines.insert(sp[0], row)
    return "\n".join(lines)


def mutate_row(text, header, pred, fn):
    lines = text.split("\n")
    sp = _table_span(lines, header)
    if sp is None:
        return text
    for k in range(sp[0], sp[1]):
        c = _cells(lines[k])
        if pred(c):
            lines[k] = _row(fn(c))
            return "\n".join(lines)
    return text


def drop_rows(text, header, pred):
    lines = text.split("\n")
    sp = _table_span(lines, header)
    if sp is None:
        return text
    kept = [l for l in lines[sp[0]:sp[1]] if not pred(_cells(l))]
    return "\n".join(lines[:sp[0]] + kept + lines[sp[1]:])


def keep_rows(text, header, n):
    lines = text.split("\n")
    sp = _table_span(lines, header)
    if sp is None or sp[1] - sp[0] <= n:
        return text
    return "\n".join(lines[:sp[0] + n] + lines[sp[1]:])


def _set_cell(i, v):
    def f(c):
        c = list(c)
        c[i] = v
        return c
    return f


def move_problem_above_sources(text):
    m = re.search(r"(?ms)^## Problem[ \t]*\n.*?(?=^## )", text)
    if not m:
        return text
    t2 = text[:m.start()] + text[m.end():]
    s = re.search(r"(?m)^## Sources[ \t]*$", t2)
    return t2[:s.start()] + m.group(0) + t2[s.start():] if s else text


def _is_plugin_row(c):
    return len(c) >= 3 and subject_plugin(c[0]) is not None


def _other_plugin(t):
    have = set(plugins_of(t))
    for n in PLUGIN_NAMES:
        if n in VERSIONS and n not in have:
            return n
    return next(n for n in PLUGIN_NAMES if n not in have)


def _ext_row(k):
    return "| Example Author %d, Extra source (https://example.org/extra%d, fetched 2026-11-20) | external |" % (k, k)


def _four_externals(t):
    n = sum(1 for r in (src_rows(t) or []) if len(r) > 1 and strip_paren(r[1]) == "external")
    for k in range(max(1, 4 - n)):
        t = insert_row(t, SRC_HEADER, _ext_row(k))
    return t


def shrink_sections(text):
    """Every section kept; all but Sources, Module variant, Key numbers and As Built cut to one line (length control).
    Returns text unchanged when the kept sections alone reach 150 lines, so run_neg falls back to the synthetic doc."""
    m = re.match(r"---\n.*?\n---\n", text, re.S)
    head = m.group(0) if m else ""
    pre, secs = sections(text[len(head):])
    keep = ("Sources", "Module variant", "Key numbers", "As Built")
    out = head + "\n".join([pre] + ["## " + h + "\n" + (c if h in keep else "\nShortened for the length control.\n")
                                     for h, c in secs])
    return out if len(out.splitlines()) < 150 else text


def pad_pitfalls(text):
    """Filler lines right after the Pitfalls heading until the doc has 610 lines (length control)."""
    n = 610 - len(text.splitlines())
    m = re.search(r"(?m)^## Pitfalls[ \t]*$", text)
    if not m or n <= 0:
        return text
    return text[:m.end()] + "\n" + "\n".join(["Filler line for the length control."] * n) + text[m.end():]


HEAD_NOT_PIN = ".claude/scripts/tests/test-phase31-gap-docs.sh"
A2chk = lambda t: a2(t, BREQ, False)[0]
A3chk = a3
A4chk = lambda t: a4(t, BREQ)
A5chk = lambda t: a5(t, BREQ)
neg = [
    # A2 shape
    ("A2 length below 150 with every section kept", shrink_sections, A2chk, "outside 150-600"),
    ("A2 length above 600 with every section kept", pad_pitfalls, A2chk, "outside 150-600"),
    ("A2 '## Extra' appended after As Built", lambda t: t.rstrip("\n") + "\n\n## Extra\n\nMore.\n", A2chk, "## sequence"),
    ("A2 '## Problem' moved above Sources", move_problem_above_sources, A2chk, "## sequence"),
    ("A2 a Sources Role 'notes'", lambda t: insert_row(t, SRC_HEADER, "| `PLUGINS.md` | notes |"), A2chk,
     "not in the PD-2 vocabulary: notes"),
    ("A2 a memory Sources row without backticks",
     lambda t: insert_row(t, SRC_HEADER, "| (memory: pattern_gate_stimulus_below_threshold_is_vacuous) | memory slug |"), A2chk,
     "memory row is not exactly"),
    ("A2 external Sources row without a fetch date",
     lambda t: insert_row(t, SRC_HEADER, "| Example Author, Undated source (https://example.org/undated) | external |"), A2chk,
     "external row has neither a fetch date nor [UNVERIFIED]"),
    ("A2 JUCE Sources row without a modules/juce_ path",
     lambda t: insert_row(t, SRC_HEADER, "| juce_IIRFilter.h without a path | JUCE 8.0.15 source |"), A2chk,
     "JUCE row has no backticked modules/juce_ path"),
    ("A2 the 'All paths read' line removed", lambda t: t.replace("All paths read at `%s`.\n" % PIN, "", 1), A2chk,
     "lacks the line: All paths read at"),
    ("A2 wrong sha in the Verified line",
     lambda t: re.sub(r"(?m)^(Verified \d{4}-\d{2}-\d{2} at `)[0-9a-f]{12}(`\.)$", r"\g<1>0000000000ff\g<2>", t, count=1), A2chk,
     "As Built first line is not"),
    ("A2 an As Built Status cell 'done'", lambda t: mutate_row(t, AB_HEADER, lambda c: len(c) >= 2, _set_cell(1, "done")), A2chk,
     "Status cell invalid: done"),
    ("A2 As Built Subject with neither a plugin name nor a modules/ path",
     lambda t: insert_row(t, AB_HEADER, "| Example subject | shipped | 1.0.0 | none | `PLUGINS.md` (grep `O-`) | none |"), A2chk,
     "Subject starts with neither"),
    ("A2 an As Built row for a plugin not in plugins",
     lambda t: insert_row(t, AB_HEADER, "| %s | shipped | %s | none | `PLUGINS.md` (grep `O-`) | none |"
                          % (_other_plugin(t), shipped_cell(_other_plugin(t)))), A2chk, "but plugins does not list it"),
    ("A2 a plugins entry with no As Built row", lambda t: mutate_fm(t, _add_plugin(_other_plugin(t))), A2chk, "has no As Built row"),
    ("A2 a Shipped version changed to 0.0.1",
     lambda t: mutate_row(t, AB_HEADER, _is_plugin_row, lambda c: c[:2] + [SEMVER_RE.sub("0.0.1", c[2], count=1)] + c[3:]), A2chk,
     "lacks the version at PIN"),
    ("A2 'installed, not published' swapped for 'published' on an unpublished plugin",
     lambda t: mutate_row(t, AB_HEADER, lambda c: _is_plugin_row(c) and "installed, not published" in c[2],
                          lambda c: c[:2] + [c[2].replace("installed, not published", "published")] + c[3:]), A2chk,
     "must say installed, not published"),
    ("A2 Foo.h:120 line citation inserted", lambda t: into_section(t, "Algorithm", "See Foo.h:120 for the loop."), A2chk,
     "Foo.h:120"),
    ("A2 Foo.h#L120 line citation inserted", lambda t: into_section(t, "Algorithm", "See Foo.h#L120 for the loop."), A2chk,
     "Foo.h#L120"),
    ("A2 Foo.h line 120 citation inserted", lambda t: into_section(t, "Algorithm", "See Foo.h line 120 for the loop."), A2chk,
     "Foo.h line 120"),
    ("A2 Foo.h, line 120 citation inserted", lambda t: into_section(t, "Algorithm", "See Foo.h, line 120 for the loop."), A2chk,
     "Foo.h, line 120"),
    ("A2 (l. 120) citation inserted", lambda t: into_section(t, "Algorithm", "See the loop (l. 120) for the ramp."), A2chk,
     "(l. 120"),
    # A3 key numbers
    ("A3 one Kind -> target", lambda t: mutate_row(t, KN_HEADER, lambda c: len(c) >= 5, _set_cell(4, "target")), A3chk,
     "Kind invalid: target"),
    ("A3 rows cut to 3", lambda t: keep_rows(t, KN_HEADER, 3), A3chk, "needs >= 4"),
    ("A3 one Source emptied", lambda t: mutate_row(t, KN_HEADER, lambda c: len(c) >= 5, _set_cell(3, "")), A3chk, "empty Source"),
    ("A3 a URL in a Source cell",
     lambda t: mutate_row(t, KN_HEADER, lambda c: len(c) >= 5, _set_cell(3, "https://example.org/x (fetched 2026-11-20)")), A3chk,
     "Source is a URL or external"),
    ("A3 Source cell holds the word external and no URL",
     lambda t: mutate_row(t, KN_HEADER, lambda c: len(c) >= 5, _set_cell(3, "an external paper")), A3chk,
     "Source is a URL or external"),
    # A4 body hygiene
    ("A4 O-Comp inserted into Algorithm", lambda t: into_section(t, "Algorithm", "As in O-Comp."), A4chk, "plugin name in body: O-Comp"),
    ("A4 D-12 inserted into Problem", lambda t: into_section(t, "Problem", "Per D-12 this holds."), A4chk, "decision id in body: D-12"),
    ("A4 1.14.2 inserted into Problem", lambda t: into_section(t, "Problem", "Since 1.14.2 the network holds."), A4chk,
     "version triple in body: 1.14.2"),
    ("A4 plugins/X/y.h inserted into Pitfalls", lambda t: into_section(t, "Pitfalls", "See plugins/X/y.h for the ramp."), A4chk,
     "plugins/ path in body"),
    # A5 externals
    ("A5 a URL line without a fetch date",
     lambda t: into_section(t, "Algorithm", "See https://example.org/paper for the derivation."), A5chk, "URL without a fetch date"),
    ("A5 a fourth external Sources row", _four_externals, A5chk, "external Sources row(s), needs"),
    ("A5 body URL absent from Sources",
     lambda t: into_section(t, "Algorithm", "See https://example.org/not-in-sources (fetched 2026-11-20) for the derivation."), A5chk,
     "body URL not in Sources: https://example.org/not-in-sources"),
]
for name, mut, chk, expect in neg:
    run_neg(name, BASE, mut, chk, expect)

# Remaining predicates: frontmatter, section and table presence, row widths.
neg_rest = [
    ("A1 frontmatter removed", lambda t: re.sub(r"\A---\n.*?\n---\n", "", t, count=1, flags=re.S), A1chk,
     "frontmatter missing or not YAML"),
    ("A2 Sources heading renamed", lambda t: re.sub(r"(?m)^## Sources[ \t]*$", "## Source list", t, count=1), A2chk,
     "no Sources section"),
    ("A2 Sources table header renamed", lambda t: t.replace(SRC_HEADER, "| File | Role |", 1), A2chk, "Sources has no "),
    ("A2 Sources row with one cell", lambda t: insert_row(t, SRC_HEADER, "| only |"), A2chk, "Sources row has 1 cell(s)"),
    ("A2 Sources repo-role row with two backticked paths",
     lambda t: insert_row(t, SRC_HEADER, "| `PLUGINS.md` and `README.md` | shipped code |"), A2chk,
     "needs exactly one backticked path"),
    ("A2 As Built heading renamed", lambda t: re.sub(r"(?m)^## As Built[ \t]*$", "## As Shipped", t, count=1), A2chk,
     "no As Built section"),
    ("A2 As Built table header changed",
     lambda t: t.replace(AB_HEADER, AB_HEADER.replace("| Open items |", "| Notes |"), 1), A2chk,
     "lacks the Phase 29 table header"),
    ("A2 As Built row with two cells", lambda t: insert_row(t, AB_HEADER, "| X | shipped |"), A2chk, "As Built row has 2 cell(s)"),
    ("A3 Key numbers heading renamed", lambda t: re.sub(r"(?m)^## Key numbers[ \t]*$", "## Numbers", t, count=1), A3chk,
     "no Key numbers section"),
    ("A3 Key numbers header changed", lambda t: t.replace(KN_HEADER, KN_HEADER.replace("| Kind |", "| Type |"), 1), A3chk,
     "Key numbers lacks the header"),
    ("A3 Key numbers row with two cells", lambda t: insert_row(t, KN_HEADER, "| a | b |"), A3chk, "Key numbers row has 2 cells"),
]
for name, mut, chk, expect in neg_rest:
    run_neg(name, BASE, mut, chk, expect)

# A2 missing manifest row: a PLUGINS.md name with no versions row, listed in plugins and given an As Built row.
NOVER = next((n for n in PLUGIN_NAMES if n not in VERSIONS), None)
if NOVER is None:
    fails += 1
    print("FAIL NEGCTL A2 missing manifest row precondition: every PLUGINS.md name has a versions row")
else:
    run_neg("A2 plugin with no manifest versions row (" + NOVER + ")", BASE,
            lambda t: insert_row(mutate_fm(t, _add_plugin(NOVER)), AB_HEADER,
                                 "| %s | shipped | 1.0.0 (installed, not published; newest tag none) | none "
                                 "| `PLUGINS.md` (grep `O-`) | none |" % NOVER), A2chk,
            "no manifest versions row for " + NOVER)

# A2 published direction (PD-12): a manifest-published plugin's Shipped cell must say published.
PUB_REQ, PUB_NAME = next(((r, n) for r in BY_REQ for n in SYN_PLUGINS.get(r, SYN_DEFAULT_PLUGINS)
                          if VERSIONS.get(n, ("", "", ""))[2] == "yes"), (None, None))
if PUB_REQ is None:
    fails += 1
    print("FAIL NEGCTL A2 published-direction precondition: no synthetic doc lists a manifest-published plugin")
else:
    pb = SYN[PUB_REQ]
    pm = mutate_row(pb, AB_HEADER, lambda c: len(c) >= 3 and c[0] == PUB_NAME,
                    lambda c: c[:2] + [c[2].replace("(published", "(not published")] + c[3:])
    if pm == pb:
        not_applied("A2 published plugin's Shipped cell says not published")
    else:
        negctl("A2 published plugin's Shipped cell says not published (" + PUB_NAME + ")", a2(pb, PUB_REQ, False)[0],
               a2(pm, PUB_REQ, False)[0], "must say published (manifest: yes)")

# A2 Sources resolution at PIN, not at HEAD or on disk (WR-02, WR-03): the precondition is asserted first.
pre_ok = (os.path.exists(HEAD_NOT_PIN) and git("cat-file", "-e", "HEAD:" + HEAD_NOT_PIN).returncode == 0
          and not resolves(HEAD_NOT_PIN))
if not pre_ok:
    fails += 1
    print("FAIL NEGCTL A2 Sources row present at HEAD and on disk but absent at PIN  precondition: " + HEAD_NOT_PIN
          + " must exist on disk and at HEAD and not at PIN")
else:
    run_neg("A2 Sources row present at HEAD and on disk but absent at PIN (" + HEAD_NOT_PIN + ")", BASE,
            lambda t: insert_row(t, SRC_HEADER, "| `" + HEAD_NOT_PIN + "` | shipped test |"), A2chk,
            "does not resolve at PIN: " + HEAD_NOT_PIN)

# A5 minimum: every external row removed from a DSP-02-profile doc (DSP-02 needs at least one, PD-10).
D2 = texts.get("DSP-02", SYN["DSP-02"])
m = drop_rows(D2, SRC_HEADER, lambda c: len(c) > 1 and strip_paren(c[1]) == "external")
if m == D2:
    not_applied("A5 every external row removed from a DSP-02-profile doc")
else:
    negctl("A5 every external row removed from a DSP-02-profile doc", a5(D2, "DSP-02"), a5(m, "DSP-02"),
           "external Sources row(s), needs")

# A6: each required token of each doc removed is reported (one control per doc that has required tokens).
for req, file, _, _, _, toks in DOCS:
    if not toks:
        continue
    b = texts.get(req, SYN[req])
    base6 = a6(b, req)
    missed = []
    for tok in toks:
        mt = b.replace(tok, "")
        if mt == b or ("required citation missing: " + tok) not in [q for q in a6(mt, req) if q not in base6]:
            missed.append(tok)
    name = "A6 %s each of %d required token(s) removed is reported (%s)" % (
        req, len(toks), "real doc" if req in texts else "synthetic doc")
    if missed:
        fails += 1
        print("FAIL NEGCTL " + name + "  mutation not detected or not applied for: " + ", ".join(missed))
    else:
        print("PASS NEGCTL " + name)

# A7: synthetic commit lists
negctl("A7 phase commit touching plugins/O-Comp/CMakeLists.txt", a7([], [], False),
       a7([("f" * 40, "docs(31-02): x", [ELEVEN[0], "plugins/O-Comp/CMakeLists.txt"])], [], False),
       "touches plugins/O-Comp/CMakeLists.txt")
negctl("A7 phase commit touching modules/registry.yaml", a7([], [], False),
       a7([("e" * 40, "docs(31-03): x", ["modules/registry.yaml"])], [], False), "touches modules/registry.yaml")
negctl("A7 subject filter admits the (31-01b) scope", a7([], [], False),
       a7([("d" * 40, "docs(31-01b): x", ["modules/registry.yaml"])], [], False), "docs(31-01b) touches modules/registry.yaml")
negctl("A7 phase commit editing research/dynamics-processing-compression-limiting.md", a7([], [], False),
       a7([("c" * 40, "docs(31-04): x", ["research/dynamics-processing-compression-limiting.md"])], [], False),
       "edits an existing research doc")
negctl("A7 phase commit touching .claude/agent-memory/dsp-agent.md", a7([], [], False),
       a7([("b" * 40, "docs(31-05): x", [".claude/agent-memory/dsp-agent.md"])], [], False),
       "touches .claude/agent-memory/dsp-agent.md")
for k, f in enumerate((".claude/compaction-snapshot.md", ".planning/state.json", "docs/nielsen-dafx26.txt",
                       "docs/x/gate-report.json")):
    negctl("A7 phase commit touching " + f, a7([], [], False),
           a7([("%x" % (k + 1) * 40, "docs(31-06): x", [f])], [], False), "touches " + f)
negctl("A7 full mode: a doc on disk without its one-file commit", a7([], [], True), a7([], [ELEVEN[0]], True),
       "no phase commit holds exactly")
negctl("A7 git log failure is reported", a7_log(0, "", 1, 1), a7_log(128, "fatal: bad revision", 0, 1), "..HEAD failed")
negctl("A7 zero phase commits with docs on disk is reported", a7_log(0, "", 1, 1), a7_log(0, "", 0, 1),
       "0 phase commits while")


# A7 real extraction (WR-06): a rename commit in a temp repo under mkdtemp must list its source path.
def git_tmp(repo, *a):
    env = clean_git_env()
    env["GIT_CONFIG_NOSYSTEM"] = "1"
    env["GIT_CONFIG_GLOBAL"] = os.devnull
    return subprocess.run(["git", "-C", repo, "-c", "user.name=phase31-test", "-c", "user.email=phase31-test@example.invalid",
                           "-c", "commit.gpgsign=false", "-c", "core.hooksPath=" + os.devnull] + list(a),
                          capture_output=True, text=True, env=env)


def index_snapshot(path):
    """sha256 hex of the file bytes, or "absent"."""
    try:
        with open(path, "rb") as f:
            return hashlib.sha256(f.read()).hexdigest()
    except FileNotFoundError:
        return "absent"


@contextlib.contextmanager
def injected_env(values):
    """Set os.environ keys for the block; restore previous values (or delete keys that were absent) after it."""
    prev = {k: os.environ.get(k) for k in values}
    try:
        os.environ.update(values)
        yield
    finally:
        for k, v in prev.items():
            if v is None:
                os.environ.pop(k, None)
            else:
                os.environ[k] = v


def isolation_problems(index_now, index_before, head_now, head_before, gitdir, expected_gitdir):
    """CR-01: the decoy index and HEAD are unchanged and the temp repo's git dir is its own, under tmpd."""
    p = []
    if index_now != index_before:
        p.append("decoy index changed: %s vs %s" % (index_now, index_before))
    if head_now != head_before:
        p.append("decoy HEAD changed")
    if not gitdir or gitdir != expected_gitdir or not gitdir.startswith(os.path.realpath(tmpd) + os.sep):
        p.append("temp repo git dir not under the temp dir: " + gitdir)
    return p


# Decoy repo: the temp-repo block runs with GIT_DIR / GIT_INDEX_FILE / GIT_WORK_TREE pointed at it (CR-01).
decoy = os.path.join(tmpd, "env-decoy")
os.makedirs(decoy)
with open(os.path.join(decoy, "seed.txt"), "w", encoding="utf-8") as f:
    f.write("seed\n")
dsteps = [git_tmp(decoy, "init", "-q"), git_tmp(decoy, "add", "seed.txt"), git_tmp(decoy, "commit", "-q", "-m", "seed")]
decoy_index = os.path.join(decoy, ".git", "index")
dindex_before = index_snapshot(decoy_index)
dhead_before = git_tmp(decoy, "rev-parse", "HEAD").stdout.strip()

trepo = os.path.join(tmpd, "rename-repo")
os.makedirs(os.path.join(trepo, "plugins", "X"))
with open(os.path.join(trepo, "plugins", "X", "a.md"), "w", encoding="utf-8") as f:
    f.write("# A\n\nA plugin-local research file that a phase commit moves into research/.\n" * 3)
rfiles, gd_out = [], ""
with injected_env({"GIT_DIR": os.path.join(decoy, ".git"), "GIT_INDEX_FILE": decoy_index, "GIT_WORK_TREE": decoy}):
    steps = [git_tmp(trepo, "init", "-q"),
             git_tmp(trepo, "add", "plugins/X/a.md"),
             git_tmp(trepo, "commit", "-q", "-m", "docs(31-01): seed")]
    os.makedirs(os.path.join(trepo, "research"))
    steps += [git_tmp(trepo, "mv", "plugins/X/a.md", "research/a.md"),
              git_tmp(trepo, "commit", "-q", "-m", "docs(31-02): x")]
    rsha = git_tmp(trepo, "rev-parse", "HEAD").stdout.strip()
    gd = git_tmp(trepo, "rev-parse", "--git-dir")
    gd_out = gd.stdout.strip() if gd.returncode == 0 else ""
    if rsha:
        rfiles = commit_files(trepo, rsha)
tgitdir = os.path.realpath(os.path.join(trepo, gd_out)) if gd_out else ""
case("A7 temp repo isolated from inherited GIT_DIR, GIT_INDEX_FILE and GIT_WORK_TREE (CR-01)",
     isolation_problems(index_snapshot(decoy_index), dindex_before,
                        git_tmp(decoy, "rev-parse", "HEAD").stdout.strip(), dhead_before,
                        tgitdir, os.path.realpath(os.path.join(trepo, ".git"))))
if any(s.returncode for s in dsteps + steps) or not rsha or not dhead_before:
    fails += 1
    print("FAIL NEGCTL A7 real extraction on a temp-repo rename  temp repo setup failed: "
          + "; ".join(s.stderr.strip() for s in dsteps + steps if s.returncode)[:300])
else:
    negctl("A7 real extraction on a temp-repo rename lists plugins/X/a.md (WR-01, WR-06)", [],
           [q for q in a7([(rsha, "docs(31-02): x", rfiles)], [], False) if q.endswith("touches plugins/X/a.md")],
           "touches plugins/X/a.md")

# CR-01 detectors: the isolation case can fail on each of its three problems.
ISO_OK = isolation_problems("absent", "absent", "a" * 40, "a" * 40, tgitdir, tgitdir)
neg_index = os.path.join(tmpd, "neg-index")
with open(os.path.join(trepo, "research", "b.md"), "w", encoding="utf-8") as f:
    f.write("# B\n")
nidx_before = index_snapshot(neg_index)
nenv = clean_git_env()
nenv["GIT_INDEX_FILE"] = neg_index
subprocess.run(["git", "-C", trepo, "add", "research/b.md"], capture_output=True, text=True, env=nenv)
negctl("CR-01 detector: a kept GIT_INDEX_FILE writes the decoy index", ISO_OK,
       isolation_problems(index_snapshot(neg_index), nidx_before, "a" * 40, "a" * 40, tgitdir, tgitdir), "index changed")
negctl("CR-01 detector: decoy HEAD moved", ISO_OK,
       isolation_problems("absent", "absent", "b" * 40, "a" * 40, tgitdir, tgitdir), "decoy HEAD changed")
negctl("CR-01 detector: temp repo git dir outside the temp dir", ISO_OK,
       isolation_problems("absent", "absent", "a" * 40, "a" * 40, os.path.realpath(root) + "/.git", tgitdir),
       "git dir not under the temp dir")

footer()
PY
