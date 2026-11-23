#!/usr/bin/env bash
# Phase 28 HUB-01/02/03: per-entry structure of the three research hubs.
# Assertions lifted from 28-0{1,2,3}-PLAN.md <automated> commands. Read-only on the real tree;
# negative controls run the same checks on mktemp copies with one required element removed.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
cd "$ROOT" || exit 1
exec python3 -I - "$ROOT" <<'PY'
import re, sys, subprocess, tempfile, os
root = sys.argv[1]
os.chdir(root)
RT = "research/juce8-realtime-safety-traps.md"
LIC = "research/agpl-licensing-dependencies.md"
HOST = "research/host-format-quirks.md"
fails = 0
def case(name, problems):
    global fails
    if problems:
        fails += 1
        print("FAIL " + name + "  " + str(problems))
    else:
        print("PASS " + name)
def read(p): return open(p).read()
def run(*a): return subprocess.run(["python3", ".claude/scripts/research-lint.py", *a], capture_output=True, text=True, check=True).stdout
def anchors_for(hub):
    return [l.split()[0] for l in run("--list-anchors").split("\n") if l.strip() and l.split()[1] == hub]
def sections(t, prefix):
    p = re.split(r'(?m)^<a id="(' + prefix + r'-[a-z0-9-]+)"></a>\n', t)
    return {a: re.split(r'(?m)^## ', x)[0] for a, x in zip(p[1::2], p[2::2])}
def labels_bad(t, prefix, L, extra):
    s = sections(t, prefix)
    bad = []
    for a, x in s.items():
        got = [m for m in re.findall(r'(?m)^\*\*([A-Za-z ]+):\*\*', x) if m in L]
        if got != L or not extra(x): bad.append(a)
    return s, bad
def anchor_lines(t, names):
    L = t.split("\n"); bad = []
    for a in names:
        ix = [i for i, x in enumerate(L) if x == '<a id="%s"></a>' % a]
        if len(ix) != 1 or not re.match(r'#{2,6} \S', L[ix[0] + 1]): bad.append(a)
    return bad
def opening_bullets(t, required):
    b = re.split(r'(?m)^## ', re.split(r'(?m)^# .*\n', t.split('\n---\n', 1)[1], maxsplit=1)[1])[0]
    # a research-lint suppression line is an invisible HTML comment, not prose
    ls = [l for l in b.split('\n') if l.strip() and not l.strip().startswith('<!-- research-lint:')]
    bl = [l for l in ls if l.startswith('- ')]
    p = []
    if not 5 <= len(bl) <= 10: p.append("bullet count %d" % len(bl))
    if len(ls) != len(bl): p.append("non-bullet lines in opening")
    p += ["bad bullet: " + l[:50] for l in bl if not re.search(r'\]\(#[a-z]+-[a-z0-9-]+\)\.?$', l)]
    p += ["unlinked " + a for a in required if '](#' + a + ')' not in b]
    return p, b
def section_after(t, anchor):
    out, f = [], False
    for l in t.split("\n"):
        if l == '<a id="%s"></a>' % anchor: f = True; continue
        if f and (l.startswith('<a id="') or l.startswith('## ')): break
        if f: out.append(l)
    return "\n".join(out)

# ---------- HUB-01
RT_L = ['Symptom','Wrong','Right','Verified against','Detection gate','Applies to','Lint rule','Memory']
def rt_extra(x):
    return (re.search(r'Compiled against JUCE 8\.0\.15, \d{4}-\d{2}-\d{2}|Illustrative \(not compiled\)', x)
            and 'modules/juce_' in x
            and re.search(r'(?m)^As of `[0-9a-f]{7,40}` \(`\d{4}-\d{2}-\d{2}`\)', x))
def rt_checks(path):
    t = read(path); out = []
    s, bad = labels_bad(t, "rt", RT_L, rt_extra)
    out.append(("HUB-01 every rt- entry has 8 ordered fields + verification stamp (9 entries)",
                bad + ([] if len(s) == 9 else ["section count %d" % len(s)])))
    w = anchors_for(RT)
    ab = anchor_lines(t, w)
    if len(w) != 9: ab.append("anchor count %d" % len(w))
    L = t.split("\n")
    def head(a):
        i = [k for k, x in enumerate(L) if x == '<a id="%s"></a>' % a]
        return L[i[0] + 1] if i else ""
    if not head("rt-latency-override").startswith("### "): ab.append("rt-latency-override not ###")
    if not head("rt-setlatency-outside-processor").startswith("#### "): ab.append("setlatency sub-entry not ####")
    out.append(("HUB-01 registered rt- anchors exist exactly once as headings; sub-entry is ####", ab))
    p, _ = opening_bullets(t, w)
    out.append(("HUB-01 opening bullet list links every anchor", p))
    rules = [l.split()[3] for l in run("--list-rules").split("\n") if len(l.split()) >= 4 and l.split()[3] != "-"]
    rb = [r for r in rules if t.split("\n").count('<a id="%s"></a>' % r) != 1]
    if not rules: rb.append("no rules listed")
    out.append(("HUB-01 every lint rule anchor exists exactly once in hub", rb))
    return out

# ---------- HUB-02
HDR = '| Dependency | SPDX id | Licence source | Version | Used by | Obligation |'
def lic_checks(path):
    t = read(path); out = []
    out.append(("HUB-02 two dependency tables with exact header row",
                [] if t.split("\n").count(HDR) >= 2 else ["header rows: %d" % t.split("\n").count(HDR)]))
    req = ['Linked today','Usable under AGPL-3.0, not linked','Essentia','IEM','Capicola','Hairball','project_juce_agplv3_election_pwyw','add-licensing']
    out.append(("HUB-02 required strings present", [s for s in req if s not in t]))
    sec = section_after(t, "lic-juce-security-releases")
    out.append(("HUB-02 lic-juce-security-releases deferred-decision strings",
                [s for s in ['8.0.16','8.0.17','.github/juce-version.txt','deferred','maintainer','fetched 20'] if s not in sec]))
    w = anchors_for(LIC)
    ab = anchor_lines(t, w)
    if len(w) != 7: ab.append("anchor count %d" % len(w))
    out.append(("HUB-02 7 registered lic- anchors exist once as headings", ab))
    p, b = opening_bullets(t, w + ['lic-agpl-position', 'lic-saf-module-licences'])
    if 'not legal advice' not in b: p.append("disclaimer 'not legal advice' missing")
    out.append(("HUB-02 opening bullets link all anchors + not-legal-advice disclaimer", p))
    return out

# ---------- HUB-03
HOST_L = ['Host and format','Symptom','Cause','What to do','How to detect','Applies to','Source']
def host_extra(x):
    return re.search(r'\(memory: `[A-Za-z0-9_-]+`\)|`(plugins|modules|scripts|vendored|research|\.claude|\.github)/[^`]+`', x)
def host_checks(path):
    t = read(path); out = []
    s, bad = labels_bad(t, "host", HOST_L, host_extra)
    out.append(("HUB-03 every host- entry has 7 ordered fields + source (11 entries)",
                bad + ([] if len(s) == 11 else ["section count %d" % len(s)])))
    sec = re.split(r'(?m)^## ', t)[1]
    rows = [l for l in sec.split('\n') if l.startswith('|')]
    hdr = rows[0] if rows else ''
    cols = ['Logic AU','Dorico VST3','any VST3 host','any AU host']
    data = [r for r in rows if '](#host-' in r]
    cells = [c.strip() for r in data for c in r.strip().strip('|').split('|')[-4:]]
    ok = ('observed','not tested','n/a')
    p = ["missing column " + c for c in cols if c not in hdr]
    p += ["bad cell %r" % c for c in sorted(set(cells)) if c not in ok]
    if len(data) != 11: p.append("summary rows %d" % len(data))
    linked = set(re.findall(r'\]\(#(host-[a-z0-9-]+)\)', "\n".join(data)))
    if linked != set(s): p.append("rows/anchors mismatch %s" % sorted(linked ^ set(s)))
    out.append(("HUB-03 summary table: 4 host columns, cell vocabulary, one row per anchor", p))
    tail = t[t.index('## Related traps (memory only)'):] if '## Related traps (memory only)' in t else ''
    slugs = ['pattern_stale_host_instance_vs_offline_repro','pattern_generation_reaper_freezes_when_host_idles_audio_thread',
             'critical_dorico_microtonal_top_level_fields','pattern_cold_auval_after_install_rescans_registry']
    p = ["missing section"] if not tail else []
    p += [x for x in slugs if '(memory: `%s`)' % x not in tail]
    if len(re.findall(r'(?m)^## ', tail)) != 1: p.append("extra ## headings in tail")
    out.append(("HUB-03 Related traps (memory only) lists required slugs", p))
    d = section_after(t, "host-dorico-note-expression")
    out.append(("HUB-03 host-dorico-note-expression has [UNVERIFIED] + citations",
                [x for x in ['[UNVERIFIED]','.planning/research/questions.md','pattern_note_expression_module_same_block_pitch_keyed','vendored/JUCE-overrides/'] if x not in d]))
    a = section_after(t, "host-au-cache"); b = section_after(t, "host-logic-au-io-config-cache")
    out.append(("HUB-03 host-au-cache and host-logic-au-io-config-cache cross-link",
                ([] if '](#host-logic-au-io-config-cache)' in a else ["au-cache lacks link"]) +
                ([] if '](#host-au-cache)' in b else ["logic-cache lacks link"])))
    return out

HUBS = [("HUB-01", RT, rt_checks), ("HUB-02", LIC, lic_checks), ("HUB-03", HOST, host_checks)]
for tag, path, fn in HUBS:
    for name, probs in fn(path): case(name, probs)

# ---------- negative controls: same checks must FAIL on mutated copies
tmpd = tempfile.mkdtemp()
def mutated(path, f):
    t = f(read(path)); q = os.path.join(tmpd, os.path.basename(path)); open(q, "w").write(t); return q
def drop_line(pat):
    return lambda t: re.sub(pat, '', t, count=1, flags=re.M)
def must_fail(name, fn, path, mut, idx):
    q = mutated(path, mut)
    res = fn(q)
    probs = res[idx][1]
    case("NEGCTL " + name + " (check detects mutation)", [] if probs else ["mutation not detected: check is vacuous"])
    if not probs: pass
# invert: case() marks FAIL when probs non-empty, so wrap above
def negctl(name, fn, path, mut, idx):
    global fails
    q = mutated(path, mut)
    probs = fn(q)[idx][1]
    if probs: print("PASS NEGCTL " + name)
    else: fails += 1; print("FAIL NEGCTL " + name + "  mutation not detected: check is vacuous")
# NB: checks read the real hub for anchors_for (lint registry); mutated copy only changes the text under test.
negctl("rt: removing a **Detection gate:** field", rt_checks, RT, drop_line(r'^\*\*Detection gate:\*\*.*\n'), 0)
negctl("rt: removing an anchor line", rt_checks, RT, drop_line(r'^<a id="rt-iir-default-ctor"></a>\n'), 3)
negctl("lic: removing Capicola mentions", lic_checks, LIC, lambda t: t.replace("Capicola", "XXX"), 1)
negctl("lic: breaking the table header row", lic_checks, LIC, lambda t: t.replace(HDR, "| Dependency | SPDX id |"), 0)
negctl("lic: dropping 'deferred' from security-releases section", lic_checks, LIC,
       lambda t: t.replace("deferred", "dxferred"), 2)
negctl("host: removing a **Cause:** field", host_checks, HOST, drop_line(r'^\*\*Cause:\*\*.*\n'), 0)
negctl("host: deleting a summary-table row", host_checks, HOST,
       drop_line(r'^\|[^\n]*\]\(#host-au-variant-shadowing\)[^\n]*\n'), 1)
negctl("host: removing [UNVERIFIED] marker", host_checks, HOST, lambda t: t.replace("[UNVERIFIED]", "[X]"), 3)
print("PASS" if fails == 0 else "FAILED: %d assertion(s)" % fails)
sys.exit(1 if fails else 0)
PY
