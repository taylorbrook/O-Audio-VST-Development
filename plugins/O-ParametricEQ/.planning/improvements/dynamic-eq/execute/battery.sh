#!/bin/bash
# dynamic-eq Wave 9 (PLAN Task 9.1): the binding battery on fresh objects.
# Shape of stages/4-polish/verify-4.2/battery.sh: every step logs to $E/<step>.log and
# appends "<step> rc N" to $E/battery.txt; a FAIL does not stop the run. Additions for
# 0.12.0: every O-ParametricEQ object deleted (not only Source / tests), explicit
# checks on the render log (XR-lid, L1v1, N1e hash), the suite-wide fr / zh lints, S6b,
# Factory/ pinned to 14 + sentinels with bank-hash 188f32a6de5fe1f1, the bench build
# dirs cleaned and its stale results deleted, a bench verdict step, and --g10 last and
# alone with the C3 lines (G10j / k / l) checked on its log.
set -u
REPO=/Users/taylorbrook/Dev/VST-development
P=$REPO/plugins/O-ParametricEQ
X=$P/.planning/improvements/dynamic-eq/execute
E=$X/battery
S=${S:-/private/tmp/claude-501/-Users-taylorbrook-Dev-VST-development/f46d9dcb-6247-472b-9937-8e7045f79f64/scratchpad/battery}
BUILD=$REPO/build
R=$BUILD/plugins/O-ParametricEQ/O-ParametricEQ-render-harness_artefacts/Release/O-ParametricEQ-render-harness
PV=/Applications/pluginval.app/Contents/MacOS/pluginval
FAC="$HOME/Library/O-ParametricEQ/Presets/Factory"
USR="$HOME/Library/O-ParametricEQ/Presets/User"
B=$X/editor-bench
mkdir -p "$E" "$S"; : > "$E/battery.txt"
step() { local name="$1"; shift; echo "== $name $(date +%T)" >> "$E/battery.txt"; "$@" > "$E/$name.log" 2>&1; local rc=$?; echo "$name rc $rc" >> "$E/battery.txt"; return $rc; }
facsha() { (cd "$FAC" && ls -A | sort && cat .bank-hash .factory-version && shasum -a 256 *.json) | shasum -a 256 | cut -c1-16; }
usrsha() { [ -d "$USR" ] && (cd "$USR" && find . -type f -exec shasum -a 256 {} \; | sort) | shasum -a 256 | cut -c1-16 || echo none; }
echo "HEAD $(git -C $REPO rev-parse --short HEAD); plugin tree dirty: $(git -C $REPO status --short -- plugins/O-ParametricEQ | wc -l | tr -d ' ') paths" >> "$E/battery.txt"

# 1. fresh rebuild: EVERY object of this plugin's targets and harnesses
cd "$BUILD"
echo "objects deleted: $(find plugins/O-ParametricEQ/CMakeFiles -name '*.o' | wc -l | tr -d ' ')" >> "$E/battery.txt"
find plugins/O-ParametricEQ/CMakeFiles -name '*.o' -delete
step build-harness ninja O-ParametricEQ-render-harness O-ParametricEQ-designer-harness O-ParametricEQ-param-dump
D=$(find plugins/O-ParametricEQ -type f -perm +111 -name O-ParametricEQ-designer-harness | head -1)
cd "$P"

# 2. harness battery
rm -rf "$S/sessions"; mkdir -p "$S/sessions"
step dump "$R" --dump-sessions "$S/sessions"
(cd "$S/sessions" && shasum -a 256 *.f32) > "$E/sessions.sha"
step sessions-vs-050 diff <(awk '{print $1}' "$E/sessions.sha") <(awk '{print $1}' "$P/.planning/stages/4-polish/verify-4.1/sessions-0100.sha")
step designer "$BUILD/$D"
step designer-count grep -q '^150 PASS, 0 FAIL, 18 INFO$' "$E/designer.log"
step render "$R" --lid-dir "$S/sessions"
step render-zero-fail grep -qE '^[0-9]+ PASS, 0 FAIL$' "$E/render.log"
step xr-lid grep -qE '\[PASS\] XR-lid .* plain 16/16; analyzer on 16/16' "$E/render.log"
step l1v1 grep -qE '\[PASS\] L1v1 .* 196 / 196 rows' "$E/render.log"
"$R" --dump-params > "$E/params-dump.tsv" 2> "$E/params.err"
step params-golden cmp "$E/params-dump.tsv" "$P/tests/golden/params.tsv"
step params-count bash -c "[ \$(grep -cvE '^(#|index)' '$E/params-dump.tsv') -eq 316 ]"
step probe-build env OUT_DIR=$S/probe bash "$P/.planning/stages/3-gui/research-3.3/probe/build.sh"
step probe-n "$S/probe/probe33" n
step n1e-hash grep -q 'HASH .* 6274ff9b5b0e488a' "$E/probe-n.log"

# 3. S6b (0.11.0 build round trip): needs the W0 backup
if [ -d "$REPO/backups/O-ParametricEQ/v0.11.0/Source" ]; then
  rm -rf "$S/s6b"; step s6b bash "$X/s6b/run.sh" "$S/s6b"
else
  echo "s6b SKIPPED (no backups/O-ParametricEQ/v0.11.0/Source)" >> "$E/battery.txt"
fi

# 4. G9 (b) incl. control 7, meter ballistics
step g9b "$P/tests/g9b/run.sh"
step meter-ballistics "$P/tests/meter-ballistics/run.sh"

# 5. install (cache clear + dual-variant sweep), then diff and Factory/
U0=$(usrsha)
cd "$REPO"
step install ./scripts/build-and-install.sh O-ParametricEQ
A=$BUILD/plugins/O-ParametricEQ/OuariconParametricEQ_artefacts/Release
step diff-vst3 diff -rq "$A/VST3/O-ParametricEQ-dev.vst3" "$HOME/Library/Audio/Plug-Ins/VST3/O-ParametricEQ-dev.vst3"
step diff-au   diff -rq "$A/AU/O-ParametricEQ-dev.component" "$HOME/Library/Audio/Plug-Ins/Components/O-ParametricEQ-dev.component"
{ ls -d "$HOME/Library/Audio/Plug-Ins/VST3/O-ParametricEQ"* "$HOME/Library/Audio/Plug-Ins/Components/O-ParametricEQ"*; /usr/libexec/PlistBuddy -c "Print CFBundleShortVersionString" "$HOME/Library/Audio/Plug-Ins/VST3/O-ParametricEQ-dev.vst3/Contents/Info.plist"; /usr/libexec/PlistBuddy -c "Print CFBundleShortVersionString" "$HOME/Library/Audio/Plug-Ins/Components/O-ParametricEQ-dev.component/Contents/Info.plist"; } > "$E/installed.txt" 2>&1
step no-orphan bash -c "[ ! -e '$HOME/Library/Audio/Plug-Ins/VST3/O-ParametricEQ.vst3' ] && [ ! -e '$HOME/Library/Audio/Plug-Ins/Components/O-ParametricEQ.component' ]"
# The constructor writes the bank on first instance: auval instantiates it once.
auval -v aufx OuPQ OuDv > "$S/auval-prime.log" 2>&1
{ ls -A "$FAC"; echo "bank-hash $(cat "$FAC/.bank-hash")"; echo "factory-version $(cat "$FAC/.factory-version")"; echo "json $(ls "$FAC"/*.json | wc -l)"; } > "$E/factory.txt"

# 6. validators on the installed bundles; Factory/ and User/ hashed around them
F0=$(facsha)
step pluginval-vst3 "$PV" --strictness-level 10 --validate "$HOME/Library/Audio/Plug-Ins/VST3/O-ParametricEQ-dev.vst3"
step pluginval-au   "$PV" --strictness-level 10 --validate "$HOME/Library/Audio/Plug-Ins/Components/O-ParametricEQ-dev.component"
step auval auval -v aufx OuPQ OuDv
F1=$(facsha); U1=$(usrsha)
echo "factory before $F0 after $F1; user before-install $U0 after-validators $U1" >> "$E/factory.txt"
step factory-unchanged bash -c "[ '$F0' = '$F1' ] && [ \"\$(cat '$FAC/.bank-hash')\" = 188f32a6de5fe1f1 ] && [ \"\$(cat '$FAC/.factory-version')\" = 0.12.0 ] && [ \$(ls '$FAC'/*.json | wc -l) -eq 14 ] && [ '$U0' = '$U1' ]"

# 7. five UI gates (+ suite-wide fr / zh lints) + PN1 + WebView2 static gate
step check-i18n   node scripts/check-i18n.js
step fr-lint      node scripts/i18n-fr-lint.js --plugin O-ParametricEQ --strict
step fr-lint-all  node scripts/i18n-fr-lint.js --strict
step zh-lint      node scripts/i18n-zh-lint.js --plugin O-ParametricEQ
step zh-lint-all  node scripts/i18n-zh-lint.js
step ui-labels    node scripts/check-ui-labels.js --plugin O-ParametricEQ
step boot         node scripts/boot-all-uis.js --strict-tips
step pn1          node "$P/tests/preset-name-fit/preset_name_fit.js"
step wv2          bash "$P/tests/windows-webview2-gate.sh"

# 8. render --long
cd "$P"
step render-long "$R" --long --lid-dir "$S/sessions"
step render-long-zero-fail grep -qE '^[0-9]+ PASS, 0 FAIL$' "$E/render-long.log"

# 9. editor bench: build dirs cleaned (fresh objects), stale results deleted, lockstate first
step bench-clean-rel cmake --build "$B/build-rel" --target clean
step bench-clean-dbg cmake --build "$B/build-dbg" --target clean
step bench-build-rel cmake --build "$B/build-rel"
step bench-build-dbg cmake --build "$B/build-dbg"
rm -f "$B"/results/*.json "$B"/results/*.log
echo "lockstate before bench $("$B/lockstate")" >> "$E/battery.txt"
step bench bash "$B/run-all.sh"
echo "lockstate after bench $("$B/lockstate")" >> "$E/battery.txt"
cp "$B"/results/rel-1.json "$B"/results/dbg.json "$E/" 2>/dev/null
step bench-verdict bash -c "L='$E/bench.log'; grep -q '^rel-1 exit 0 lockedAfter 0$' \$L && grep -q '^dbg exit 0 lockedAfter 0$' \$L && grep -q '^dbg assertions: 0$' \$L && grep -q '^dbg leak lines: 0$' \$L && [ \$(grep -c '^== .*json: 3.3 rows ALL-PASS | 4.1 rows ALL-PASS | 4.2 rows ALL-PASS | 5.3 rows ALL-PASS$' \$L) -eq 2 ] && ! grep -q VOID \$L"

# 10. --g10 last and alone: nothing else running, screen unlocked, one re-run on a FAIL
until ! pgrep -f "pluginval|render-harness|designer-harness|EditorBench.app" >/dev/null && ! pgrep -x auval >/dev/null && ! pgrep -x ninja >/dev/null; do sleep 15; done
until [ "$("$B/lockstate")" = "0" ]; do sleep 20; done
uptime > "$E/g10-load.txt"
if ! step g10 caffeinate -i "$R" --g10; then
  sleep 120; uptime >> "$E/g10-load.txt"
  step g10-rerun caffeinate -i "$R" --g10
fi
uptime >> "$E/g10-load.txt"
echo DONE >> "$E/battery.txt"
