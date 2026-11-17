"""PLAN-4.2 (Taylor's sitting): verdict for E-listen42 from one bench JSON.

usage: python3 verdict42.py <bench.json> [--quiet]

  E-listen42  listen on a held node needs Shift:
              (a) a plain drag past the threshold: listen off during, 0
                  setListenBand writes, off after;
              (b) Shift-press, no movement: on while held, off on release;
              (c) plain press + drag: off; Shift down -> on; up -> off; down ->
                  on; release -> off; Shift up after release -> still off;
              (d) Shift-press on, a move with shiftKey false -> off, release off.
              Every check passes, and at least 13 checks are present.
Also confirms E-listen33 and E-listen33-aria still pass with Shift-drags
(scored by verdict33.py / verdict41.py; repeated here as a cross-check).
Prints one line per row, then ALL-PASS or FAIL <rows>. Exit 0 / 1.
"""
import json, sys

d = json.load(open(sys.argv[1]))
quiet = "--quiet" in sys.argv
r = d.get("rows", {})
MIN = {"E-listen42": 13, "E-listen33": 10, "E-listen33-aria": 2}
fails, lines = [], []
for name, need in MIN.items():
    cs = {k: v for k, v in r.get(name, {}).items() if isinstance(v, dict) and "pass" in v}
    bad = [k for k, v in cs.items() if not v["pass"]]
    ok = len(cs) >= need and not bad
    if not ok:
        fails.append(name)
    lines.append(f"{'PASS' if ok else 'FAIL'} {name}: {len(cs) - len(bad)}/{len(cs)}" + (f"  bad: {bad[:3]}" if bad else ""))
if not quiet:
    print("\n".join(lines))
print("ALL-PASS" if not fails else "FAIL " + " ".join(fails))
sys.exit(0 if not fails else 1)
