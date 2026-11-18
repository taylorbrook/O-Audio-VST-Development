#!/bin/bash
# dynamic-eq VERIFY, steps 9 (editor bench) and 10 (--g10) of execute/battery.sh, split
# out of verify/battery.sh. Run by the orchestrator on a quiet machine with the screen
# unlocked (heavy apps closed: the open item is E-dyn-fps24 p99, 2/3 execute runs over
# 32 ms on a loaded machine). Appends to verify/battery/battery.txt.
#   - bench: verify-4.2 precedent, a fresh copy of execute/editor-bench (sources,
#     verdict scripts, run-all.sh; no build dirs, no results) in verify/editor-bench,
#     configured fresh against the repo Source tree.
#   - the full bench (1 Release process + the Debug --live pass) is looped 3 times;
#     each run's results are kept in verify/battery/bench-run{1,2,3}/ and each gets
#     its own verdict line (bench-verdict-runN).
#   - --g10 last and alone, C3 lines (G10j / k / l) checked on its log.
# Usage: bash verify/bench-g10.sh        (about 25 min; run it in the background)
set -u
REPO=/Users/taylorbrook/Dev/VST-development
P=$REPO/plugins/O-ParametricEQ
X=$P/.planning/improvements/dynamic-eq/execute
V=$P/.planning/improvements/dynamic-eq/verify
E=$V/battery
BUILD=$REPO/build
R=$BUILD/plugins/O-ParametricEQ/O-ParametricEQ-render-harness_artefacts/Release/O-ParametricEQ-render-harness
B=$V/editor-bench
mkdir -p "$E"; touch "$E/battery.txt"
step() { local name="$1"; shift; echo "== $name $(date +%T)" >> "$E/battery.txt"; "$@" > "$E/$name.log" 2>&1; local rc=$?; echo "$name rc $rc" >> "$E/battery.txt"; return $rc; }
echo "--- bench-g10.sh $(date '+%F %T'); HEAD $(git -C $REPO rev-parse --short HEAD); plugin tree dirty: $(git -C $REPO status --short -- plugins/O-ParametricEQ | wc -l | tr -d ' ') paths" >> "$E/battery.txt"

# 9a. fresh bench copy + fresh configure (never execute's build dirs)
rm -rf "$B"; mkdir -p "$B"
rsync -a --exclude build-rel --exclude build-dbg --exclude results --exclude lockstate "$X/editor-bench/" "$B/"
step bench-lockstate-build swiftc -O -o "$B/lockstate" "$B/lockstate.swift"
step bench-cfg-rel cmake -S "$B" -B "$B/build-rel" -G Ninja -DCMAKE_BUILD_TYPE=Release
step bench-cfg-dbg cmake -S "$B" -B "$B/build-dbg" -G Ninja -DCMAKE_BUILD_TYPE=Debug
step bench-build-rel cmake --build "$B/build-rel"
step bench-build-dbg cmake --build "$B/build-dbg"

# 9b. the full bench, 3 times; each run kept
verdict() { local L="$1"; grep -q '^rel-1 exit 0 lockedAfter 0$' "$L" && grep -q '^dbg exit 0 lockedAfter 0$' "$L" && grep -q '^dbg assertions: 0$' "$L" && grep -q '^dbg leak lines: 0$' "$L" && [ "$(grep -c '^== .*json: 3.3 rows ALL-PASS | 4.1 rows ALL-PASS | 4.2 rows ALL-PASS | 5.3 rows ALL-PASS$' "$L")" -eq 2 ] && ! grep -q VOID "$L"; }
for i in 1 2 3; do
  rm -rf "$B/results"; mkdir -p "$B/results" "$E/bench-run$i"
  { echo "before: $(uptime)"; ps -Ao pcpu,comm -r | head -8; } > "$E/bench-run$i/load.txt"
  echo "lockstate before bench-run$i $("$B/lockstate")" >> "$E/battery.txt"
  step "bench-run$i" bash "$B/run-all.sh"
  echo "lockstate after bench-run$i $("$B/lockstate")" >> "$E/battery.txt"
  { echo "after: $(uptime)"; ps -Ao pcpu,comm -r | head -8; } >> "$E/bench-run$i/load.txt"
  cp "$B"/results/* "$E/bench-run$i/" 2>/dev/null
  cp "$E/bench-run$i.log" "$E/bench-run$i/bench.log"
  step "bench-verdict-run$i" verdict "$E/bench-run$i.log"
  for f in rel-1 dbg; do
    echo "bench-run$i $f E-dyn rows: $(python3 "$B/verdict5.py" "$B/results/$f.json" 2>&1 | grep -E 'E-dyn-fps' | tr '\n' ';' | cut -c1-600)" >> "$E/battery.txt"
  done
done

# 10. --g10 last and alone: nothing else running, screen unlocked, one re-run on a FAIL
until ! pgrep -f "pluginval|render-harness|designer-harness|EditorBench.app" >/dev/null && ! pgrep -x auval >/dev/null && ! pgrep -x ninja >/dev/null; do sleep 15; done
until [ "$("$B/lockstate")" = "0" ]; do sleep 20; done
uptime > "$E/g10-load.txt"
if ! step g10 caffeinate -i "$R" --g10; then
  sleep 120; uptime >> "$E/g10-load.txt"
  step g10-rerun caffeinate -i "$R" --g10
fi
uptime >> "$E/g10-load.txt"
G=$E/g10.log; [ -f "$E/g10-rerun.log" ] && G=$E/g10-rerun.log
grep -E 'G10[a-l]|PASS, .* FAIL' "$G" | cut -c1-220 >> "$E/battery.txt"
echo "DONE bench-g10 $(date +%T)" >> "$E/battery.txt"
