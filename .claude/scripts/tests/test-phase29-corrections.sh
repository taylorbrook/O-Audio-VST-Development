#!/usr/bin/env bash
# Phase 29 SC2/SC3/SC4 evidence, promoted from session-scratch scripts (sc2.py, sc34.sh).
#  FIX-02 / SC2: every `8.0.4` line removed from research/ since 8f348be1 maps to a merged FACT-CLASS row
#                of class `current claim` or `instruction`; class table is 1:1 with FACT-HITS.
#  FIX-03..06 / SC3: domain content assertions. SC4: non-current docs have `## As Built`; no needs-fix.
# Read-only on the real tree; negative controls run each assertion class on a mutated scratch copy.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
cd "$ROOT" || exit 1
exec python3 -I - "$ROOT" <<'PY'
import re, sys, os, subprocess, tempfile, csv
root = sys.argv[1]; os.chdir(root)
PH = ".planning/phases/29-correction-pass-by-cluster"
BASE = "8f348be1"
fails = 0
def case(name, probs):
    global fails
    if probs: fails += 1; print("FAIL " + name + "  " + str(probs)[:400])
    else: print("PASS " + name)
def negctl(name, probs):
    global fails
    if probs: print("PASS NEGCTL " + name)
    else: fails += 1; print("FAIL NEGCTL " + name + "  mutation not detected: check is vacuous")
def read(p): return open(p, encoding="utf-8").read()

# ---------- SC2 ----------
def tsv(p):
    with open(p, encoding="utf-8", newline="") as f:
        return list(csv.reader(f, delimiter="\t", quoting=csv.QUOTE_NONE))
def sc2(diff_text, class_rows):
    """returns (problems, counts). class_rows: list of dict."""
    idx = {}
    for r in class_rows: idx.setdefault((r["path"], r["line_8f348be1"]), []).append(r)
    probs, counts = [], {}
    cur, old = None, 0
    for l in diff_text.split("\n"):
        if l.startswith("+++ ") or l.startswith("--- "):
            if l.startswith("+++ "): cur = l[6:] if l.startswith("+++ b/") else None
            elif l.startswith("--- a/"): cur = l[6:]
            continue
        m = re.match(r'@@ -(\d+)(?:,(\d+))? ', l)
        if m: old = int(m.group(1)); continue
        if l.startswith("-") and not l.startswith("---"):
            if "8.0.4" in l:
                rows = idx.get((cur, str(old)), [])
                rows = [r for r in rows if "8.0.4" in r["match"] or "8.0.4" in r.get("text", "")] or rows
                if not rows: probs.append("unmapped %s:%d" % (cur, old))
                else:
                    c = rows[0]["class"]; counts[c] = counts.get(c, 0) + 1
                    if c not in ("current claim", "instruction"): probs.append("class %r at %s:%d" % (c, cur, old))
            old += 1
    return probs, counts
def load_class():
    rows = tsv(PH + "/29-FACT-CLASS.tsv"); h = rows[0]
    return h, [dict(zip(h, r)) for r in rows[1:] if r]
diff = subprocess.run(["git", "diff", "-U0", "--no-renames", BASE, "--", "research"], capture_output=True, text=True, check=True).stdout
h, crow = load_class()
probs, counts = sc2(diff, crow)
n = sum(counts.values())
print("INFO SC2 removed 8.0.4 lines: %d mapped, by class %s" % (n, counts))
if n == 0: probs.append("no removed 8.0.4 lines found: vacuous")
case("FIX-02 every removed 8.0.4 line maps to a current claim / instruction row", probs)

hits = tsv(PH + "/29-FACT-HITS.tsv"); hh = hits[0]
KEY = ["path", "line_8f348be1", "col", "type", "match"]
hk = [tuple(dict(zip(hh, r))[k] for k in KEY) for r in hits[1:] if r]
ck = [tuple(r[k] for k in KEY) for r in crow]
p = []
if len(ck) != len(hk): p.append("rows %d vs %d" % (len(ck), len(hk)))
if len(set(ck)) != len(ck): p.append("duplicate class keys")
if sorted(ck) != sorted(hk): p.append("key mismatch: %d differing" % len(set(ck) ^ set(hk)))
bad = [r["class"] for r in crow if r["class"] not in ("historical", "current claim", "instruction")]
if bad: p.append("unknown classes %s" % sorted(set(bad)))
print("INFO class rows %d, hit rows %d" % (len(ck), len(hk)))
case("FIX-02 merged class table has exactly one row per FACT-HITS row", p)

# negctl: mutate class of one mapped row to historical; drop a row; drop a diff line
mapped = [r for r in crow if r["class"] == "current claim" and "8.0.4" in r["match"]]
m1 = [dict(r) for r in crow]
tgt = next(r for r in m1 if r["class"] == "current claim" and "8.0.4" in r["match"])
tgt["class"] = "historical"
negctl("sc2: flipping a mapped row to historical", sc2(diff, m1)[0])
m2 = [r for r in crow if not (r["path"] == mapped[0]["path"] and r["line_8f348be1"] == mapped[0]["line_8f348be1"])]
negctl("sc2: deleting a mapped class row (unmapped)", sc2(diff, m2)[0])
fake = diff + "\n--- a/research/x.md\n+++ b/research/x.md\n@@ -9999 +9999 @@\n-JUCE 8.0.4 is current\n"
negctl("sc2: an injected removed 8.0.4 line with no row", sc2(fake, crow)[0])
def keys_check(ck2):
    q = []
    if len(ck2) != len(hk) or sorted(ck2) != sorted(hk): q.append("diff")
    return q
negctl("1:1 check: dropping a class row", keys_check(ck[1:]))
negctl("1:1 check: duplicating a class row", keys_check(ck + ck[:1]))

# ---------- SC3 / SC4 ----------
R = "research/"
LIC6 = ["flucoma-core-integration-research", "saf-juce-integration-guide", "spatial-plugin-briefs",
        "spatial-audio-per-grain-spatialization", "plugin-development-without-juce", "licensing-distribution"]
CHK = []  # (name, doc, predicate(text)->bool)
for d in LIC6:
    CHK.append(("FIX-03 %s links agpl-licensing-dependencies.md#lic-" % d, d, lambda t: "agpl-licensing-dependencies.md#lic-" in t))
CHK += [
 ("FIX-04 umap doc states 3.3.2", "umap-dimensionality-reduction-audio-plugins", lambda t: "3.3.2" in t),
 ("FIX-04 ml-integration states 2.1.0", "ml-integration-juce-plugins", lambda t: "2.1.0" in t),
 ("FIX-04 ml-integration states 1.19.2", "ml-integration-juce-plugins", lambda t: "1.19.2" in t),
 ("FIX-04 ml-integration states Contents/Frameworks", "ml-integration-juce-plugins", lambda t: "Contents/Frameworks" in t),
 ("FIX-05 dorico states note-expression 1.1.2", "microtonal-dorico-integration", lambda t: re.search(r'note-expression.{0,12}v?1\.1\.2', t) is not None),
 ("FIX-05 dorico states 13 consumers", "microtonal-dorico-integration", lambda t: re.search(r'\b13 (plugins consume|consumers)', t) is not None),
 ("FIX-05 dorico links host-dorico-note-expression", "microtonal-dorico-integration", lambda t: "host-dorico-note-expression" in t),
 ("FIX-05 juce8-multichannel links host-logic-7-1-device-order", "juce8-multichannel-spatial-audio", lambda t: "host-logic-7-1-device-order" in t),
 ("FIX-05 logic-octaphonic-dbap links host-logic-7-1-device-order", "logic-pro-multichannel-octaphonic-dbap", lambda t: "host-logic-7-1-device-order" in t),
 ("FIX-05 sound-spatialization covers DBAP", "sound-spatialization-algorithms", lambda t: "DBAP" in t),
 ("FIX-06 webview doc shows withBackend", "cross-platform-webview-best-practices", lambda t: "withBackend" in t),
 ("FIX-06 webview doc shows withUserDataFolder", "cross-platform-webview-best-practices", lambda t: "withUserDataFolder" in t),
 ("FIX-06 webgl-spectrogram marks emitEventIfBrowserIsVisible [UNVERIFIED]", "webgl-spectrogram-patterns",
  lambda t: re.search(r'emitEventIfBrowserIsVisible[^\n]{0,400}\[UNVERIFIED\]|\[UNVERIFIED\][^\n]{0,400}emitEventIfBrowserIsVisible', t) is not None),
]
print("INFO SC3 content assertions: %d" % len(CHK))
for name, doc, pred in CHK:
    path = R + doc + ".md"
    if not os.path.isfile(path): case(name, ["missing file " + path]); continue
    case(name, [] if pred(read(path)) else ["assertion false"])

# SC4
docs = []
for dp, dn, fn in os.walk("research"):
    for f in fn:
        # the root research/README.md is the corpus index (no status); cluster READMEs are docs
        if f.endswith(".md") and os.path.join(dp, f) != os.path.join("research", "README.md"): docs.append(os.path.join(dp, f))
def status(t):
    m = re.match(r'---\n(.*?)\n---\n', t, re.S)
    if not m: return None
    s = re.search(r'(?m)^status:\s*(\S+)', m.group(1)); return s.group(1).strip('"\'') if s else None
def asbuilt_bad(items):  # items: list of (path,text)
    return [p for p, t in items if status(t) not in ("current",) and not re.search(r'(?m)^## As Built\b', t)]
def needsfix(items): return [p for p, t in items if status(t) == "needs-fix"]
items = [(p, read(p)) for p in sorted(docs)]
noncur = sum(1 for p, t in items if status(t) != "current")
print("INFO SC4 docs %d, non-current %d" % (len(items), noncur))
p = asbuilt_bad(items)
if noncur == 0: p.append("no non-current docs: vacuous")
case("SC4 every non-current doc has a '## As Built' heading", p)
case("SC4 no doc has status: needs-fix", needsfix(items))

# negative controls for SC3/SC4 (mutated scratch copies, real files untouched)
tmpd = tempfile.mkdtemp()
def scratch(doc, f):
    q = os.path.join(tmpd, doc + ".md"); open(q, "w", encoding="utf-8").write(f(read(R + doc + ".md"))); return read(q)
seen = set()
for name, doc, pred in CHK:
    key = name
    if "agpl" in name and doc != LIC6[0]: continue
    mut = {"agpl-licensing-dependencies.md#lic-": lambda t: t.replace("agpl-licensing-dependencies.md#lic-", "agpl-x.md#zz-")}
    def m(t):
        for a, b in [("agpl-licensing-dependencies.md#lic-", "x#z-"), ("3.3.2", "9.9.9"), ("2.1.0", "9.9.9"), ("1.19.2", "9.9.9"),
                     ("Contents/Frameworks", "Contents/X"), ("1.1.2", "9.9.9"), ("13 plugins consume", "99 plugins eat"),
                     ("13 consumers", "99 eaters"), ("host-dorico-note-expression", "zz"), ("host-logic-7-1-device-order", "zz"),
                     ("DBAP", "XXXX"), ("withBackend", "wB"), ("withUserDataFolder", "wU"), ("[UNVERIFIED]", "[ok]")]:
            t = t.replace(a, b)
        return t
    negctl("sc3: '%s' fails on a mutated copy" % name, [] if pred(scratch(doc, m)) else ["x"])
negctl("sc4: stripping '## As Built' from a non-current doc is detected",
       asbuilt_bad([(p0, re.sub(r'(?m)^## As Built', '## Xs Built', t)) for p0, t in items if status(t) != "current"][:1]))
negctl("sc4: injecting status: needs-fix is detected",
       needsfix([(p0, re.sub(r'(?m)^status:.*$', 'status: needs-fix', t, count=1)) for p0, t in items][:1]))

# ---------- GWR-06 (29-29) ----------
# ~/JUCE/CHANGE_LIST.md adds juce_audio_processors_headless under Version 8.0.11; 8.0.15 has no module change.
# A: no research/**/*.md (root README included) credits JUCE 8.0.15 with the move.
# B: both spatial docs attribute the module to 8.0.11; the multichannel VST3Common Sources line ends "(same module)".
def blob(rev, path):
    return subprocess.run(["git", "show", "%s:%s" % (rev, path)], capture_output=True, text=True, check=True).stdout
GWR6_DOCS = [R + "juce8-multichannel-spatial-audio.md", R + "ambisonics-encoding-deep-dive.md"]
GWR6_ATTR = "since the module was added in JUCE 8.0.11"
def gwr6_a(items2):
    return [p0 for p0, t in items2 if re.search(r'8\.0\.15 moved it', t)]
def gwr6_b(path, t):
    q = []
    if GWR6_ATTR not in t: q.append("%s: no '%s'" % (path, GWR6_ATTR))
    if path.endswith("juce8-multichannel-spatial-audio.md"):
        vl = [l for l in t.split("\n") if l.startswith("- JUCE Source:") and "juce_VST3Common.h" in l]
        if len(vl) != 1 or not vl[0].endswith("(same module)"): q.append("%s: VST3Common Sources line %r" % (path, vl))
    return q
corpus = []
for dp, dn, fn in os.walk("research"):
    for f in fn:
        if f.endswith(".md"): corpus.append(os.path.join(dp, f))
corpus = [(p0, read(p0)) for p0 in sorted(corpus)]
print("INFO GWR-06 corpus docs %d" % len(corpus))
pa = gwr6_a(corpus)
if not corpus: pa.append("empty corpus: vacuous")
case("GWR-06 no research doc credits JUCE 8.0.15 with the headless module move", pa)
case("GWR-06 both spatial docs attribute the headless module to JUCE 8.0.11", sum((gwr6_b(d, read(d)) for d in GWR6_DOCS), []))
# negctl: the same predicates on each doc's pre-fix blob (parent of its 29-29 fix commit) must fail
GWR6_FIX = {GWR6_DOCS[0]: "102f7d5a", GWR6_DOCS[1]: "198a515b"}
for d in GWR6_DOCS:
    sha = GWR6_FIX[d]; t0 = blob(sha + "^", d)
    negctl("gwr-06: pre-fix blob of %s (%s^) is detected" % (d, sha), gwr6_a([(d, t0)]) + gwr6_b(d, t0))

# ---------- Ledger (29-30) ----------
# 29-REVIEW-DISPOSITION.md records every finding of 29-REVIEW.md (WR / IN), 29-GAPS-REVIEW.md (GWR / GIN),
# 29-GAPS2-REVIEW.md (G2CR / G2WR / G2IN) and 29-GAPS3-REVIEW.md (G3WR / G3IN).
# The GSD ledger regenerator parses only CR / BL / WR / IN ids, so a regeneration drops the gap rows: this catches it.
# Frontmatter entries and table rows are parsed with regular expressions only (no yaml import).
LEDGER = PH + "/29-REVIEW-DISPOSITION.md"
LEDGER_IDS = (["WR-%02d" % i for i in range(1, 10)] + ["IN-%02d" % i for i in range(1, 12)]
              + ["GWR-%02d" % i for i in range(1, 8)] + ["GIN-%02d" % i for i in range(1, 5)]
              + ["G2CR-01"] + ["G2WR-%02d" % i for i in range(1, 4)] + ["G2IN-%02d" % i for i in range(1, 7)]
              + ["G3WR-%02d" % i for i in range(1, 5)] + ["G3IN-%02d" % i for i in range(1, 5)])
LEDGER_FIXED = {"WR-04", "WR-05", "WR-06", "WR-07", "WR-08", "WR-09", "IN-09", "IN-10",
                "GWR-01", "GWR-02", "GWR-04", "GWR-05", "GWR-06", "G2CR-01", "G2WR-03"}
_sha_ok = {}
def is_commit(s):
    if s not in _sha_ok:
        _sha_ok[s] = subprocess.run(["git", "rev-parse", "--verify", "--quiet", s + "^{commit}"],
                                    capture_output=True, text=True).returncode == 0
    return _sha_ok[s]
def ledger(t):
    q = []
    m = re.match(r'---\n(.*?)\n---\n', t, re.S)
    if not m: return ["no frontmatter"]
    fm, body = m.group(1), t[m.end():]
    ents = re.findall(r'(?m)^  - id: (\S+)\n    severity: (\S+)\n    disposition: (\S+)$', fm)
    fids = [e[0] for e in ents]
    if len(fids) != len(LEDGER_IDS) or sorted(fids) != sorted(LEDGER_IDS):
        q.append("frontmatter ids %d, missing %s, extra %s" % (len(fids), sorted(set(LEDGER_IDS) - set(fids)), sorted(set(fids) - set(LEDGER_IDS))))
    o = re.search(r'(?m)^open: (\d+)$', fm); n = re.search(r'(?m)^total: (\d+)$', fm)
    if not o or o.group(1) != "0": q.append("open %r" % (o and o.group(1)))
    if not n or n.group(1) != str(len(LEDGER_IDS)): q.append("total %r" % (n and n.group(1)))
    rows = re.findall(r'(?m)^\| ([A-Z][A-Z0-9]*-\d+) \| (\w+) \| (\w+) \| (.*) \|$', body)
    tids = [r[0] for r in rows]
    if len(tids) != len(LEDGER_IDS) or sorted(tids) != sorted(LEDGER_IDS):
        q.append("table ids %d, missing %s, extra %s" % (len(tids), sorted(set(LEDGER_IDS) - set(tids)), sorted(set(tids) - set(LEDGER_IDS))))
    fd = {e[0]: (e[1], e[2]) for e in ents}
    td = {r[0]: (r[1], r[2]) for r in rows}
    for i in sorted(set(fd) & set(td)):
        if fd[i] != td[i]: q.append("%s frontmatter %s vs table %s" % (i, fd[i], td[i]))
    for i, (sev, disp) in list(fd.items()) + list(td.items()):
        if disp == "open": q.append("%s is open" % i)
    for src, dd in (("frontmatter", fd), ("table", td)):
        fx = {i for i, (s, dp) in dd.items() if dp == "fixed"}
        if fx != LEDGER_FIXED: q.append("%s fixed set: missing %s, extra %s" % (src, sorted(LEDGER_FIXED - fx), sorted(fx - LEDGER_FIXED)))
        other = sorted(i for i, (s, dp) in dd.items() if dp not in ("fixed", "deferred"))
        if other: q.append("%s neither fixed nor deferred: %s" % (src, other))
    for i, sev, disp, src in rows:
        if disp == "fixed":
            shas = [s for s in re.findall(r'\b[0-9a-f]{7,40}\b', src) if re.search(r'[a-f]', s)]
            if not any(is_commit(s) for s in shas): q.append("%s fixed without a commit sha (%s)" % (i, shas))
        if disp == "deferred" and not src.startswith("Phase 33"): q.append("%s deferred without 'Phase 33': %r" % (i, src[:60]))
    return q
lt = read(LEDGER)
print("INFO ledger rows %d" % len(re.findall(r'(?m)^\| [A-Z][A-Z0-9]*-\d+ \|', lt)))
case("ledger: %d findings dispositioned, open 0" % len(LEDGER_IDS), ledger(lt))
# negctls on in-memory copies (the real ledger is never written)
m_open = lt.replace("  - id: GWR-06\n    severity: warning\n    disposition: fixed\n",
                    "  - id: GWR-06\n    severity: warning\n    disposition: open\n").replace(
                    "| GWR-06 | warning | fixed |", "| GWR-06 | warning | open |")
negctl("ledger: GWR-06 flipped to open in frontmatter and table is detected", ledger(m_open) if m_open != lt else [])
m_drop = re.sub(r'(?m)^\| GIN-04 \|.*\n', '', re.sub(r'  - id: GIN-04\n(    .*\n){3}', '', lt))
negctl("ledger: the GIN-04 entry and row removed is detected", ledger(m_drop) if m_drop.count("GIN-04") == 0 else [])
m_strip = lt.replace("| GWR-03 | warning | deferred | Phase 33: ", "| GWR-03 | warning | deferred | ")
negctl("ledger: a deferred row's 'Phase 33' prefix stripped is detected", ledger(m_strip) if m_strip != lt else [])
# 29-32: digit-bearing G2 ids (29-GAPS2-REVIEW.md); the table-only flip proves the widened table regex parses them
m_g2open = lt.replace("| G2WR-02 | warning | deferred |", "| G2WR-02 | warning | open |")
negctl("ledger: a G2 row flipped to open in the table only is detected", ledger(m_g2open) if m_g2open != lt else [])
m_g2drop = re.sub(r'(?m)^\| G2CR-01 \|.*\n', '', re.sub(r'  - id: G2CR-01\n(    .*\n){3}', '', lt))
negctl("ledger: the G2CR-01 entry and row removed is detected", ledger(m_g2drop) if m_g2drop.count("G2CR-01") == 0 else [])
m_g2nosha = re.sub(r'(?m)^(\| G2CR-01 \| critical \| fixed \| ).*( \|)$', r'\g<1>29-32 (no sha)\g<2>', lt)
negctl("ledger: G2CR-01 fixed without a resolvable sha is detected", ledger(m_g2nosha) if m_g2nosha != lt else [])

# ---------- Gap fix-text assertions (29-30) ----------
# One predicate per gap fix of 29-25..27 and 29-29 (GWR-06 is asserted above). Each case runs on the working-tree doc;
# its negative control runs the SAME predicate on the doc's real pre-fix blob (git show <fix sha>^:<doc>) and must fail,
# so reverting any gap fix turns a committed check red. Region helpers mirror the 29-29 scratch fence.py.
def klass(text, token):
    """lines from the one line that starts with token through the next line that is exactly '};'"""
    lines = text.split("\n")
    st = [i for i, l in enumerate(lines) if l.startswith(token)]
    if len(st) != 1: return "", ["%d lines start with %r" % (len(st), token)]
    out = []
    for l in lines[st[0]:]:
        out.append(l)
        if l == "};": return "\n".join(out) + "\n", []
    return "", ["no closing '};' after %r" % token]
def fence_with(text, token):
    """the one ``` fenced block whose body contains token (fence lines excluded)"""
    blocks, cur = [], None
    for l in text.split("\n"):
        if l.lstrip().startswith("```"):
            if cur is None: cur = []
            else: blocks.append(cur); cur = None
            continue
        if cur is not None: cur.append(l)
    hits = [b for b in blocks if any(token in l for l in b)]
    if len(hits) != 1: return "", ["%d fences contain %r" % (len(hits), token)]
    return "\n".join(hits[0]) + "\n", []
def nlines(region, s): return sum(1 for l in region.split("\n") if s in l)
D_DELAY = R + "delay-effects-comprehensive-guide.md"
D_DYN = R + "dynamics-processing-compression-limiting.md"
D_MICRO = R + "microtonality-implementation-juce.md"
D_MULTI = R + "juce8-multichannel-spatial-audio.md"
D_BIN = R + "ambisonics-binaural-decoding-deep-dive.md"
JUCE_HOME = os.path.expanduser("~/JUCE")
JUCE_OK = os.path.isdir(os.path.join(JUCE_HOME, "modules"))
def g_wr04(t):
    r, q = klass(t, "class BBDDelay {")
    if not q and r.count("setMaximumDelayInSamples") != 1: q.append("setMaximumDelayInSamples x%d in BBDDelay, want 1" % r.count("setMaximumDelayInSamples"))
    return q
def g_wr05(t):
    r, q = klass(t, "class TapeDelay {")
    if q: return q
    for s in ("void advanceModulation()", "void process (juce::AudioBuffer<float>& buffer)"):
        if s not in r: q.append("TapeDelay lacks %r" % s)
    if nlines(r, "advanceModulation") < 2: q.append("advanceModulation on %d lines, want >= 2" % nlines(r, "advanceModulation"))
    return q
def g_in09(t):
    r, q = klass(t, "class LookAheadCompressor")
    s = "juce::jmax(1, static_cast<int>(lookAheadMs * 0.001f * sampleRate))"
    if not q and s not in r: q.append("LookAheadCompressor lacks %r" % s)
    return q
def g_wr06(t):
    r, q = klass(t, "class MicrotonalVocoder {")
    if q: return q
    for s in ("std::min(carrierFrequencies.size(), envelopes.size())", "n > 0 ?"):
        if s not in r: q.append("MicrotonalVocoder lacks %r" % s)
    return q
VA = "plugins/O-GranulatorInstrument/Source/dsp/VoiceAllocator.h"
def g_wr09(t):
    q = []
    if "O-simpleWavetable and O-GranulatorInstrument" in t: q.append("As Built row still says WtSynthesiser.h ships in both plugins")
    if VA not in t: q.append("As Built row lacks %s" % VA)
    return q
def g_wr09_repo():  # checked once against the repo, outside the negative control
    q = []
    if not os.path.isfile(VA): q.append("%s missing" % VA)
    elif "struct VoiceAllocator" not in read(VA): q.append("%s has no struct VoiceAllocator" % VA)
    w = subprocess.run(["git", "ls-files", "plugins/O-GranulatorInstrument/*WtSynthesiser*"], capture_output=True, text=True, check=True).stdout.strip()
    if w: q.append("WtSynthesiser tracked in O-GranulatorInstrument: %s" % w.split())
    return q
def g_wr08(t):
    q = []
    if t.count("/Users/"): q.append("%d absolute home paths" % t.count("/Users/"))
    n = sum(1 for l in t.split("\n") if l.startswith("- JUCE Source"))
    if n != 7: q.append("%d '- JUCE Source' lines, want 7" % n)
    if JUCE_OK:
        miss = sorted(p0 for p0 in set(re.findall(r'modules/juce_[A-Za-z0-9_/.]+\.(?:h|cpp|mm)', t)) if not os.path.exists(os.path.join(JUCE_HOME, p0)))
        if miss: q.append("paths missing under ~/JUCE: %s" % miss)
    return q
def g_wr07(t):
    q = [s for s in ("static_cast<int>(std::log2(fftSize))", "fftSize = blockSize * 2;", "roundToInt (std::log2 (2 * blockSize))",
                     "must be exactly 2 * blockSize") if s in t]
    if "| FFT size for UPOLS | 2 x blockSize |" in t.split("\n"): q.append("table row '| FFT size for UPOLS | 2 x blockSize |'")
    if t.count("nextPowerOfTwo (2 *") < 2: q.append("nextPowerOfTwo (2 * x%d, want >= 2" % t.count("nextPowerOfTwo (2 *"))
    return q
def g_in10(t):
    n = len(re.findall(r'std::min \(decodingFilter(Left|Right)\[n\]\.size\(\),\s*\(size_t\) blockSize \+ 1\)', t))
    return [] if n == 2 else ["filter-load clamp x%d, want 2" % n]
def g_gwr01(t):
    r, q = klass(t, "class TapeDelay {")
    if q: return q
    if nlines(r, "preparedChannels") < 5: q.append("preparedChannels on %d lines, want >= 5" % nlines(r, "preparedChannels"))
    if "channel < (int) lowpassFilters.size()" in r: q.append("channel still bounded by lowpassFilters.size()")
    return q
def g_gwr04(t):
    q = []
    for tok in ("class LookAheadCompressor", "class CustomCompressor"):
        r, q1 = klass(t, tok); q += q1
        if q1: continue
        if r.count(".assign(") != 1: q.append("%s: .assign( x%d, want 1" % (tok, r.count(".assign(")))
        if ".resize(" in r: q.append("%s: .resize( present" % tok)
    return q
def g_gwr02(t):
    return ["lacks %r" % s for s in ("blockSize = juce::jmax (1, samplesPerBlock);", "nextPowerOfTwo (2 * juce::jmax (1, blockSize))") if s not in t]
def g_gwr05(t):
    r, q = fence_with(t, "void BinauralAmbisonicsDecoder::prepareToPlay")
    if q: return q
    if "prevInputBlocks[n].assign(" not in r: q.append("prepareToPlay lacks prevInputBlocks[n].assign(")
    if "prevInputBlocks[n].resize(" in r: q.append("prepareToPlay still has prevInputBlocks[n].resize(")
    return q
# 29-31: G2CR-01 (dynamics RMSDetector / GainSmoother) and G2WR-03 (binaural block size 0)
def member(region, token):
    """lines from the one line containing token through the next line that is exactly four spaces and '}'"""
    lines = region.split("\n")
    st = [i for i, l in enumerate(lines) if token in l]
    if len(st) != 1: return "", ["%d lines contain %r" % (len(st), token)]
    out = []
    for l in lines[st[0]:]:
        out.append(l)
        if l == "    }": return "\n".join(out) + "\n", []
    return "", ["no closing '    }' after %r" % token]
def g_g2cr01(t):
    r, q = klass(t, "class RMSDetector")
    if q: return q
    p, q1 = member(r, "void prepare("); q += q1
    for s in ("buffer.assign((size_t) juce::jmax(1, windowSamples), 0.0f);", "writeIndex = 0;", "sum = 0.0;"):
        if not q1 and s not in p: q.append("RMSDetector::prepare lacks %r" % s)
    if ".resize(" in r: q.append("RMSDetector: .resize( present")
    if "double sum = 0.0;" not in r: q.append("RMSDetector lacks 'double sum = 0.0;'")
    p, q1 = member(r, "float process("); q += q1
    if not q1 and "juce::jmax(0.0, sum)" not in p: q.append("RMSDetector::process lacks 'juce::jmax(0.0, sum)'")
    g, q1 = klass(t, "class GainSmoother"); q += q1
    if q1: return q
    p, q1 = member(g, "void prepare("); q += q1
    if not q1 and "smoothedGain = 1.0f;" not in p: q.append("GainSmoother::prepare lacks 'smoothedGain = 1.0f;'")
    return q
def in_order(region, where, steps):
    """each step's first line in region comes before the next step's; a missing step is a problem"""
    def first(s):
        for i, l in enumerate(region.split("\n")):
            if s in l: return i
        return -1
    at = [(s, first(s)) for s in steps]
    q = ["%s lacks %r" % (where, s) for s, i in at if i < 0]
    if not q:
        q = ["%s: %r (line %d) not before %r (line %d)" % (where, a, i, b, j) for (a, i), (b, j) in zip(at, at[1:]) if not i < j]
    return q
def g_g2wr03(t):
    r, q = fence_with(t, "void BinauralAmbisonicsDecoder::prepareToPlay")
    if not q: q += in_order(r, "prepareToPlay", ("if (samplesPerBlock <= 0)", "blockSize = 0;", "return;", "fftSize = "))
    r, q1 = fence_with(t, "void BinauralAmbisonicsDecoder::processBlock"); q += q1
    if not q1: q += in_order(r, "processBlock", ("if (blockSize == 0)", "buffer.clear();", "jassert (buffer.getNumSamples() == blockSize);", "fft->"))
    return q
def drop_block(text, token):
    """text without the lines from the one line containing token through the next line that is exactly four spaces and '}'"""
    lines = text.split("\n")
    st = [i for i, l in enumerate(lines) if token in l]
    if len(st) != 1: return text
    for j in range(st[0], len(lines)):
        if lines[j] == "    }": return "\n".join(lines[:st[0]] + lines[j + 1:])
    return text
GAP = [
 ("WR-04 BBDDelay sizes its delay line once (setMaximumDelayInSamples)", D_DELAY, "8c7d60c9", g_wr04),
 ("WR-05 TapeDelay advances its LFOs once per frame and has process()", D_DELAY, "1869415e", g_wr05),
 ("IN-09 LookAheadCompressor keeps at least one look-ahead slot", D_DYN, "25def2b6", g_in09),
 ("WR-06 MicrotonalVocoder loop bounded by min(carriers, envelopes)", D_MICRO, "05ac0a9b", g_wr06),
 ("WR-09 voice-allocation As Built row cites VoiceAllocator.h, not WtSynthesiser.h in both", D_MICRO, "27923ee1", g_wr09),
 ("WR-08 multichannel doc: no home paths, 7 JUCE Source lines", D_MULTI, "0feebe0b", g_wr08),
 ("WR-07 binaural UPOLS FFT is nextPowerOfTwo (2 * blockSize), no fixed 2 x blockSize", D_BIN, "b5bd443b", g_wr07),
 ("IN-10 binaural filter load clamped to blockSize + 1 taps per ear", D_BIN, "5352cda7", g_in10),
 ("GWR-01 TapeDelay bounded by the prepared channel count", D_DELAY, "916a09d3", g_gwr01),
 ("GWR-04 both look-ahead rings assigned, never resized, in prepare", D_DYN, "315e8ac9", g_gwr04),
 ("GWR-02 binaural block size clamped to at least 1", D_BIN, "2f2e7f6b", g_gwr02),
 ("GWR-05 binaural overlap-save history assigned on prepareToPlay", D_BIN, "2f2e7f6b", g_gwr05),
 ("G2CR-01 RMSDetector and GainSmoother reset on every prepare; RMS sum a double clamped at 0", D_DYN, "6a1487bd26d512c872ae919e25d69d9f2fc556b6", g_g2cr01),
 ("G2WR-03 binaural decoder stays unprepared on a non-positive block size", D_BIN, "2cfe194757670b6190be672d3fbd6e680e2f57a5", g_g2wr03),
]
print("INFO gap fix-text assertions: %d" % len(GAP))
if not JUCE_OK: print("INFO WR-08 JUCE path check skipped: ~/JUCE/modules absent")
for name, doc, sha, pred in GAP:
    extra = g_wr09_repo() if name.startswith("WR-09") else []
    case(name, pred(read(doc)) + extra)
    negctl("gap: '%s' fails on the pre-fix blob (%s^)" % (name, sha), pred(blob(sha + "^", doc)))

# ---------- Partial-revert negative controls (29-31) ----------
# Each mutation reverts ONE part of a 29-31 fix on an in-memory copy of the working-tree doc; the fix-text predicate
# must report it, so a partial revert turns a committed check red, not only a full one (the G2WR-01 lesson).
t_dyn = read(D_DYN)
for name, m in (
    ("(window resized, not assigned)", t_dyn.replace(
        "        buffer.assign((size_t) juce::jmax(1, windowSamples), 0.0f);   // size AND clear: prepare() can run more than once\n",
        "        buffer.resize(windowSamples, 0.0f);\n", 1)),
    ("(writeIndex not reset in prepare)", t_dyn.replace("\n        writeIndex = 0;\n", "\n", 1)),
    ("(sum not clamped at 0)", t_dyn.replace("juce::jmax(0.0, sum)", "sum", 1)),
    ("(smoothedGain not reset in prepare)", t_dyn.replace(
        "        smoothedGain = 1.0f;   // no stale gain reduction across a second prepare()\n", "", 1)),
):
    negctl("g2cr-01: partial revert %s is detected" % name, g_g2cr01(m) if m != t_dyn else [])
t_bin = read(D_BIN)
for name, m in (
    ("(processBlock early return removed)", drop_block(t_bin, "if (blockSize == 0)")),
    ("(prepareToPlay guard removed)", drop_block(t_bin, "if (samplesPerBlock <= 0)")),
    ("(guard leaves blockSize 1)", t_bin.replace("\n        blockSize = 0;", "\n        blockSize = 1;", 1)),
):
    negctl("g2wr-03: partial revert %s is detected" % name, g_g2wr03(m) if m != t_bin else [])

print("PASS" if fails == 0 else "FAILED: %d assertion(s)" % fails)
sys.exit(1 if fails else 0)
PY
