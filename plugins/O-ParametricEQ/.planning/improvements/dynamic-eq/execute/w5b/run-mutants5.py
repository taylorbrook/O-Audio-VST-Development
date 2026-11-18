#!/usr/bin/env python3
"""dynamic-eq Task 5.3 page mutants (PLAN's 4 + one per W5 polish item, + P4b).

Shape of stages/4-polish/execute-4.1/mutants/run-mutants41-page.py. Each
mutant is ONE textual edit (asserted to apply exactly once) to a scratch copy
of Source/ (never the repo tree). The editor bench is rebuilt against the copy
(-DPEQ_SRC) and run with --onlydyn (1 cycle, the E-dyn-* rows). verdict5.py
names the failing rows; a mutant is CAUGHT when its target row fails. The
unmodified copy runs first as the control and must pass every E-dyn row.
'w5head' (not a mutant) runs the W5 page at HEAD for reference numbers.

usage: run-mutants5.py <scratch dir> [ids...]
"""
import json, os, re, shutil, subprocess, sys, time

REPO = "/Users/taylorbrook/Dev/VST-development"
PEQ = f"{REPO}/plugins/O-ParametricEQ"
HERE = os.path.dirname(os.path.abspath(__file__))
BENCH = os.path.abspath(os.path.join(HERE, "..", "editor-bench"))
SCR = os.path.abspath(sys.argv[1])
ONLY = sys.argv[2:]
SRC = os.path.join(SCR, "Source")
BUILD = os.path.join(SCR, "build-mut")
LOCK = os.path.join(BENCH, "lockstate")
HTML = "ui/public/index.html"
OUT = os.path.join(HERE, "mutants5-results.json")

pristine_text = open(os.path.join(PEQ, "Source", HTML)).read()

def halo_swap(t):
    """P3: the listen halo painted AFTER (above) the dyn ring, and unclipped."""
    a = t.index("    if (ui.listen === b) {                      // listening: halo")
    b = t.index("    if (sel) { cx.strokeStyle = '#3C2F2F';", a)
    c = t.index("    if (dyn) {                                  // dynamic band: pigment ring", b)
    e = t.index("        cx.stroke(); cx.setLineDash([]);\n    }\n", c) + len("        cx.stroke(); cx.setLineDash([]);\n    }\n")
    halo = t[a:b].replace("        if (dyn) {                              // everything but the ring's annulus (even-odd)", "        if (false) {")
    return t[a:e], t[b:e] + halo

H_OLD, H_NEW = halo_swap(pristine_text)

# (id, description, row, old, new)
MUTANTS = [
    ("control", "unmodified Source copy, same runner", None, None, None),
    ("w5head", "the W5 page at HEAD (reference numbers only)", None, "__HEAD__", None),
    # cost probes (reference only, not mutants): which part of draw() the WKWebView frame pays for
    ("xNoLive", "probe: live response not evaluated (static drawn)", None, "                live.set(b, L);\n", ""),
    ("xNoSpanStatic", "probe: no span fill and no static line", None, "            if (SP && !byp) {                   // span", "            if (false) {                   // span"),
    # E-dyn-fps24's control (Taylor's two-tier call): a planted slowdown. Run with RUNFLAGS=--onlyfps.
    ("XD", "planted slowdown: draw() twice per frame", "E-dyn-fps24",
     "    try { draw(); } catch (e) { console.error('draw failed:', e); }",
     "    try { draw(); draw(); } catch (e) { console.error('draw failed:', e); }"),
    ("M1", "ring on unarmed: bandDyn reports every band as armed (idle)", "E-dyn-ring",
     "if (!d || !d.armed) return null;",
     "if (!pk) return null; if (!d || !d.armed) return { armed: true, rangeDb: 0, liveDb: 0, auto: false };"),
    ("M2", "static composite with live present: composeSum without the live map", "E-dyn-live",
     "const sum = composeSum(globalBypass ? [] : running, responses, n, sumView(), live);",
     "const sum = composeSum(globalBypass ? [] : running, responses, n, sumView());"),
    ("M3", "row 2 hidden instead of disabled on the gainless types", "E-dyn-off",
     "        for (const k of DYN_SLIDERS) paintField(k, sliderState[bid(s, k)], hasGain);",
     "        for (const k of DYN_SLIDERS) paintField(k, sliderState[bid(s, k)], true);\n        $('dyn-row').style.display = hasGain ? '' : 'none';"),
    ("M4", "suffix stale: paintUnit keeps the 'dB rel' label binding when Auto goes off", "E-dyn-auto",
     "    if (u.dataset.i18n) { delete u.dataset.i18n; delete u.dataset.i18nVars; delete u.dataset.label; }\n", ""),
    ("P1", "polish 1 undone: the selected dyn ring at r + 4.5", "E-dyn-sel",
     "const DYN_RING_PX = 4.5, DYN_RING_SEL_PX = 5.5;", "const DYN_RING_PX = 4.5, DYN_RING_SEL_PX = 4.5;"),
    ("P2", "polish 2 undone: no static line under a live curve", "E-dyn-static",
     "            if (R !== S && !byp) {", "            if (false) {"),
    ("P3", "polish 3 undone: the halo painted above the dyn ring (and unclipped)", "E-dyn-halo", H_OLD, H_NEW),
    ("P4", "polish 4: the ghost is a handle (hitNode reads ghostPos)", "E-dyn-ghost",
     "        const [nx, ny] = nodePos(b);\n        const dd", "        const [nx, ny] = ghostPos(b) || nodePos(b);\n        const dd"),
    ("P4b", "polish 4: the ghost at the static gain (liveDb dropped)", "E-dyn-ghost",
     "    const y = clamp(gy(bandValue(b, 'gain') * gainScale() + dyn.liveDb), PLOT_MARGIN.t, PLOT_MARGIN.t + plotH);",
     "    const y = clamp(gy(bandValue(b, 'gain') * gainScale()), PLOT_MARGIN.t, PLOT_MARGIN.t + plotH);"),
]


def sh(cmd, log):
    with open(log, "w") as f:
        return subprocess.call(cmd, shell=True, stdout=f, stderr=subprocess.STDOUT)


def lockstate():
    return subprocess.run([LOCK], capture_output=True, text=True).stdout.strip()


def quiet():
    pats = ["pluginval", "render-harness", "designer-harness", "g9b.mjs", "EditorBench.app"]
    while True:
        busy = [p for p in pats if subprocess.run(["pgrep", "-f", p], capture_output=True).returncode == 0]
        busy += [p for p in ("ninja", "auval") if subprocess.run(["pgrep", "-x", p], capture_output=True).returncode == 0]
        if not busy:
            return
        print("waiting for", busy, flush=True)
        time.sleep(15)


def main():
    os.makedirs(SCR, exist_ok=True)
    if os.path.exists(SRC):
        shutil.rmtree(SRC)
    shutil.copytree(f"{PEQ}/Source", SRC)
    head = subprocess.run(["git", "-C", REPO, "show", "HEAD:plugins/O-ParametricEQ/Source/ui/public/index.html"],
                          capture_output=True, text=True).stdout
    if sh(f"cmake -S '{BENCH}' -B '{BUILD}' -G Ninja -DCMAKE_BUILD_TYPE=Release -DPEQ_SRC='{SRC}'", os.path.join(SCR, "cfg.log")) != 0:
        print("configure failed"); sys.exit(2)

    results = []
    for mid, desc, row, old, new in MUTANTS:
        if ONLY and mid not in ONLY:
            continue
        t = pristine_text
        rec = {"id": mid, "description": desc, "row": row}
        if old == "__HEAD__":
            t = head
        elif old is not None:
            if t.count(old) != 1:
                rec.update(caught=False, evidence=f"anchor count {t.count(old)} (not applied)")
                results.append(rec); print(json.dumps(rec), flush=True); continue
            t = t.replace(old, new)
        open(os.path.join(SRC, HTML), "w").write(t)
        if sh(f"ninja -C '{BUILD}'", os.path.join(SCR, f"build-{mid}.log")) != 0:
            rec.update(caught=False, evidence="bench build failed")
            results.append(rec); print(json.dumps(rec), flush=True); continue
        exe = os.path.join(BUILD, "EditorBench_artefacts/Release/EditorBench.app/Contents/MacOS/EditorBench")
        out = os.path.join(SCR, f"{mid}.json")
        quiet()
        while lockstate() != "0":
            time.sleep(20)
        sh(f"caffeinate -d -u -i '{exe}' --cycles 1 --reps 1 --idle 1 --nosize {os.environ.get('RUNFLAGS', '--onlydyn')} --out '{out}' -NSAppSleepDisabled YES",
           os.path.join(SCR, f"{mid}.log"))
        locked = lockstate() != "0"
        v = subprocess.run([sys.executable, os.path.join(BENCH, "verdict5.py"), out], capture_output=True, text=True).stdout
        last = v.strip().splitlines()[-1] if v.strip() else "no output"
        failing = last[5:].split(",") if last.startswith("FAIL ") else []
        rowLines = {m.group(2): m.group(0).strip() for m in re.finditer(r"\[(PASS|FAIL)\] (\S+).*", v)}
        rec.update(verdict5=last, failing=failing, lockedDuringRun=locked)
        try:
            rec["failedChecks"] = json.load(open(out)).get("failedChecks", [])
        except Exception as e:
            rec["failedChecks"] = [f"no json: {e}"]
        if row is None:
            rec["caught"] = None
            rec["controlPass"] = last == "ALL-PASS" and not locked
            rec["evidence"] = " | ".join(rowLines.values())
        else:
            rec["caught"] = row in failing and not locked
            rec["evidence"] = rowLines.get(row, "row missing") + " | failing checks: " + "; ".join(rec["failedChecks"])
        results.append(rec)
        print(json.dumps(rec), flush=True)

    open(os.path.join(SRC, HTML), "w").write(pristine_text)
    merged = {r["id"]: r for r in (json.load(open(OUT)) if os.path.exists(OUT) else [])}
    for r in results:
        merged[r["id"]] = r
    order = [m[0] for m in MUTANTS]
    allr = sorted(merged.values(), key=lambda r: order.index(r["id"]) if r["id"] in order else 99)
    json.dump(allr, open(OUT, "w"), indent=1, ensure_ascii=False)
    real = [r for r in allr if r["row"] is not None]
    print("caught", sum(1 for r in real if r.get("caught")), "of", len(real),
          "| control", next((r.get("controlPass") for r in allr if r["id"] == "control"), None))


if __name__ == "__main__":
    main()
