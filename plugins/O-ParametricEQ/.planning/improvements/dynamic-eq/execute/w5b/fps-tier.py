#!/usr/bin/env python3
"""E-dyn-fps two-tier (Taylor, 2026-11-17): repeated --onlyfps runs of the
editor bench on two scratch Source copies, alternated so drift hits both:
  cur  = the working tree's page,  w5 = the W5 page at 4754ea0c.
Each run: lockstate-gated, quiet machine, caffeinate. Writes fps-tier/<tag>-<k>.json
and fps-tier/summary.json (rAF median / p99 and draw() per row per run).
usage: fps-tier.py <scratch dir> <runs> [cur|w5 ...]"""
import json, os, shutil, subprocess, sys, time
REPO = "/Users/taylorbrook/Dev/VST-development"
PEQ = f"{REPO}/plugins/O-ParametricEQ"
HERE = os.path.dirname(os.path.abspath(__file__))
BENCH = os.path.abspath(os.path.join(HERE, "..", "editor-bench"))
LOCK = os.path.join(BENCH, "lockstate")
SCR = os.path.abspath(sys.argv[1]); N = int(sys.argv[2]); WHICH = sys.argv[3:] or ["cur", "w5"]
OUT = os.path.join(HERE, "fps-tier"); os.makedirs(OUT, exist_ok=True)
HTML = "ui/public/index.html"
pages = {"cur": open(f"{PEQ}/Source/{HTML}").read(),
         "w5": subprocess.run(["git", "-C", REPO, "show", "4754ea0c:plugins/O-ParametricEQ/Source/ui/public/index.html"], capture_output=True, text=True).stdout}

def sh(cmd, log):
    with open(log, "w") as f: return subprocess.call(cmd, shell=True, stdout=f, stderr=subprocess.STDOUT)
def lockstate(): return subprocess.run([LOCK], capture_output=True, text=True).stdout.strip()
def quiet():
    while any(subprocess.run(["pgrep", "-f", p], capture_output=True).returncode == 0 for p in ("pluginval", "render-harness", "designer-harness", "g9b.mjs", "EditorBench.app")) \
          or any(subprocess.run(["pgrep", "-x", p], capture_output=True).returncode == 0 for p in ("ninja", "auval")):
        time.sleep(15)

exe = {}
for w in WHICH:
    src = os.path.join(SCR, w, "Source"); build = os.path.join(SCR, w, "build")
    if os.path.exists(src): shutil.rmtree(src)
    shutil.copytree(f"{PEQ}/Source", src)
    open(os.path.join(src, HTML), "w").write(pages[w])
    if sh(f"cmake -S '{BENCH}' -B '{build}' -G Ninja -DCMAKE_BUILD_TYPE=Release -DPEQ_SRC='{src}' && ninja -C '{build}'", os.path.join(SCR, f"build-{w}.log")) != 0:
        sys.exit(f"build {w} failed")
    exe[w] = os.path.join(build, "EditorBench_artefacts/Release/EditorBench.app/Contents/MacOS/EditorBench")

summ = json.load(open(os.path.join(OUT, "summary.json"))) if os.path.exists(os.path.join(OUT, "summary.json")) else []
for k in range(N):
    for w in WHICH:
        quiet()
        while lockstate() != "0": time.sleep(20)
        out = os.path.join(OUT, f"{w}-{int(time.time())}.json")
        sh(f"caffeinate -d -u -i '{exe[w]}' --cycles 1 --reps 1 --idle 1 --nosize --onlyfps --out '{out}' -NSAppSleepDisabled YES", out[:-5] + ".log")
        locked = lockstate() != "0"
        rec = {"page": w, "file": os.path.basename(out), "lockedAfter": locked}
        try:
            rows = json.load(open(out))["rows"]
            for r in ("E-dyn-fps8", "E-dyn-fps24"):
                x = rows.get(r, {}); ref = x.get("unarmedReference", {})
                rec[r] = {"rafMedian": x.get("rafMedianMs"), "rafP99": x.get("rafP99Ms"), "drawMedian": x.get("drawMedianMs"), "drawP99": x.get("drawP99Ms"),
                          "refRafMedian": ref.get("median"), "refRafP99": ref.get("p99"),
                          "checks": {c: v["pass"] for c, v in x.items() if isinstance(v, dict) and "pass" in v}}
        except Exception as e:
            rec["error"] = str(e)
        summ.append(rec); print(json.dumps(rec), flush=True)
        json.dump(summ, open(os.path.join(OUT, "summary.json"), "w"), indent=1)
