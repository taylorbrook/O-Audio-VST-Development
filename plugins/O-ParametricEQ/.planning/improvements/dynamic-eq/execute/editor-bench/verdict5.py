"""dynamic-eq Task 5.3 + W5 polish: verdicts for the E-dyn-* rows from one bench JSON.

usage: python3 verdict5.py <bench.json> [--quiet]

  E-dyn-ring    rings only on armed bands: b03 (live) one solid ring r + 4.5,
                b07 (armed, idle) one dashed ring r + 4.5, b05 (unarmed) none.
  E-dyn-sel     (polish 1) selected b03: node r 11.5, selection ring r + 3,
                dyn ring r + 5.5 (>= 2.4 px outside it); unselected b07 r + 4.5.
  E-dyn-static  (polish 2) one static line (pigment 0.45, 1 px, solid) within
                1 px of the static response, under the live line (0.72, within
                1 px of the live response, > 5 px away); none on b05 / b07.
  E-dyn-ghost   (polish 4) one hollow r 4.5 ghost within 1 px of gain + liveDb
                and of the live response at f0, > 20 px from the node, painted
                under it, none on b05 / b07; hover on it is not 'grab' (node:
                'grab'); a press on it goes to the plot (b03 unchanged, +1 band).
  E-dyn-halo    (polish 3) listened b03: the ring is painted after the halo, the
                halo clipped (even-odd) out of the ring's annulus (r +- 1).
  E-dyn-live    the composite at f0 within 1 px of the live composition (> 5 px
                from static); C++ emits b03 >= 100 times in 2.8 s, median <= 20 ms;
                >= 150 draws in 3 s, live line in >= 90 %, moved on >= 90 % of
                the b03 packets, over >= 20 px.
  E-dyn-off     8 types: gain types enabled, gainless hatched / aria-disabled /
                em dash, row 2 visible in all 8.
  E-dyn-auto    5 checks: page text = host text, "rel" follows Auto, survives a
                language re-apply both ways.
  E-dyn-fps8    8 armed bands moving + the node drag: the 3.3 line, rAF
                median <= 17.5 ms, p99 <= 25 ms; all 8 bands re-sent and
                every live offset spans >= 0.5 dB over the drag (W6).
  E-dyn-fps24   the 24-band stress case: no regression vs the W5 reference
                (kFps24MedianMs / kFps24P99Ms in Rows5.inc); >= 23 re-sent.
Prints one line per row, then ALL-PASS or FAIL <rows>. Exit 0 / 1.
"""
import json, sys

d = json.load(open(sys.argv[1]))
quiet = "--quiet" in sys.argv
r = d.get("rows", {})
MIN = {"E-dyn-ring": 4, "E-dyn-sel": 2, "E-dyn-static": 4, "E-dyn-ghost": 6, "E-dyn-halo": 3,
       "E-dyn-live": 3, "E-dyn-off": 8, "E-dyn-auto": 5, "E-dyn-fps8": 2, "E-dyn-fps24": 2}
fails, lines = [], []
for name, need in MIN.items():
    cs = {k: v for k, v in r.get(name, {}).items() if isinstance(v, dict) and "pass" in v}
    bad = [k for k, v in cs.items() if not v["pass"]]
    ok = len(cs) >= need and not bad
    note = f"{len(cs) - len(bad)}/{len(cs)}"
    if name in ("E-dyn-fps8", "E-dyn-fps24"):
        det = next((c.get("detail", {}) for k, c in cs.items() if not k.startswith("liveness")), {})
        dr = det.get("drag", {})
        note += f"  rAF median {dr.get('median')} / p99 {dr.get('p99')} ms; draw() {dr.get('drawMedian')} / {dr.get('drawP99')} ms; bands re-sent {det.get('bandsInEmits')}"
    if bad:
        note += "  failing: " + "; ".join(bad)
    lines.append(f"  [{'PASS' if ok else 'FAIL'}] {name}  {note}")
    if not ok:
        fails.append(name)
if d.get("timeouts"):
    lines.append(f"  [info] timeouts: {d.get('timeouts')}")
if not quiet:
    print("\n".join(lines))
print("FAIL " + ",".join(fails) if fails else "ALL-PASS")
sys.exit(1 if fails else 0)
