#!/bin/bash
# VERIFY 4.2: copy of execute-4.2/battery.sh on fresh objects; evidence in verify-4.2/battery, bench copy in verify-4.2/editor-bench (configured fresh).
# Shape of verify-4.1/run-harness.sh, extended with the install, validators, UI
# gates, the editor bench and --g10 (last and alone, D6). Every step logs to
# $E/<step>.log and appends "<step> rc N" to $E/battery.txt; a FAIL does not stop
# the run (the summary reads them all). Scratch (session dumps, probe build) in $S.
set -u
REPO=/Users/taylorbrook/Dev/VST-development
P=$REPO/plugins/O-ParametricEQ
E=$P/.planning/stages/4-polish/verify-4.2/battery
S=${S:-/private/tmp/claude-501/-Users-taylorbrook-Dev-VST-development/c14370aa-adbd-4553-917e-32e258e28321/scratchpad/battery}
BUILD=$REPO/build
R=$BUILD/plugins/O-ParametricEQ/O-ParametricEQ-render-harness_artefacts/Release/O-ParametricEQ-render-harness
PV=/Applications/pluginval.app/Contents/MacOS/pluginval
FAC="$HOME/Library/O-ParametricEQ/Presets/Factory"
USR="$HOME/Library/O-ParametricEQ/Presets/User"
mkdir -p "$E" "$S"; : > "$E/battery.txt"
step() { local name="$1"; shift; echo "== $name $(date +%T)" >> "$E/battery.txt"; "$@" > "$E/$name.log" 2>&1; local rc=$?; echo "$name rc $rc" >> "$E/battery.txt"; return $rc; }
facsha() { (cd "$FAC" && ls -A | sort && cat .bank-hash .factory-version && shasum -a 256 *.json) | shasum -a 256 | cut -c1-16; }
usrsha() { [ -d "$USR" ] && (cd "$USR" && find . -type f -exec shasum -a 256 {} \; | sort) | shasum -a 256 | cut -c1-16 || echo none; }

# 14. fresh rebuild: harness + designer objects, plugin objects
cd "$BUILD"
find plugins/O-ParametricEQ/CMakeFiles -name '*.o' \( -path '*tests*' -o -path '*Source*' \) -delete
step build-harness ninja O-ParametricEQ-render-harness O-ParametricEQ-designer-harness
D=$(find plugins/O-ParametricEQ -type f -perm +111 -name O-ParametricEQ-designer-harness | head -1)
cd "$P"

# 15. harness battery
rm -rf "$S/sessions"; mkdir -p "$S/sessions"
step dump "$R" --dump-sessions "$S/sessions"
(cd "$S/sessions" && shasum -a 256 *.f32) > "$E/sessions.sha"
step sessions-vs-050 diff <(awk '{print $1}' "$E/sessions.sha") <(awk '{print $1}' "$P/.planning/stages/4-polish/verify-4.1/sessions-0100.sha")
step designer "$BUILD/$D"
step render "$R" --lid-dir "$S/sessions"
"$R" --dump-params > "$S/params.tsv" 2> "$E/params.err"
step params-golden cmp "$S/params.tsv" "$P/tests/golden/params.tsv"
step probe-build env OUT_DIR=$S/probe bash "$P/.planning/stages/3-gui/research-3.3/probe/build.sh"
step probe-n "$S/probe/probe33" n

# 16. G9 (b), meter ballistics
step g9b "$P/tests/g9b/run.sh"
step meter-ballistics "$P/tests/meter-ballistics/run.sh"

# 17. install (cache clear + dual-variant sweep), then diff and Factory/
U0=$(usrsha)
cd "$REPO"
step install ./scripts/build-and-install.sh O-ParametricEQ
A=$BUILD/plugins/O-ParametricEQ/OuariconParametricEQ_artefacts/Release
step diff-vst3 diff -rq "$A/VST3/O-ParametricEQ-dev.vst3" "$HOME/Library/Audio/Plug-Ins/VST3/O-ParametricEQ-dev.vst3"
step diff-au   diff -rq "$A/AU/O-ParametricEQ-dev.component" "$HOME/Library/Audio/Plug-Ins/Components/O-ParametricEQ-dev.component"
{ ls -d "$HOME/Library/Audio/Plug-Ins/VST3/O-ParametricEQ"* "$HOME/Library/Audio/Plug-Ins/Components/O-ParametricEQ"*; /usr/libexec/PlistBuddy -c "Print CFBundleShortVersionString" "$HOME/Library/Audio/Plug-Ins/VST3/O-ParametricEQ-dev.vst3/Contents/Info.plist"; } > "$E/installed.txt" 2>&1
# The constructor writes the bank on first instance: auval instantiates it once.
auval -v aufx OuPQ OuDv > "$S/auval-prime.log" 2>&1
{ ls -A "$FAC"; echo "bank-hash $(cat "$FAC/.bank-hash")"; echo "factory-version $(cat "$FAC/.factory-version")"; echo "json $(ls "$FAC"/*.json | wc -l)"; } > "$E/factory.txt"

# 18. validators on the installed bundles; Factory/ and User/ hashed around them
F0=$(facsha)
step pluginval-vst3 "$PV" --strictness-level 10 --validate "$HOME/Library/Audio/Plug-Ins/VST3/O-ParametricEQ-dev.vst3"
step pluginval-au   "$PV" --strictness-level 10 --validate "$HOME/Library/Audio/Plug-Ins/Components/O-ParametricEQ-dev.component"
step auval auval -v aufx OuPQ OuDv
F1=$(facsha); U1=$(usrsha)
echo "factory before $F0 after $F1; user before-install $U0 after-validators $U1" >> "$E/factory.txt"

# 19. five UI gates + PN1 + WebView2 static gate
step check-i18n   node scripts/check-i18n.js
step fr-lint      node scripts/i18n-fr-lint.js --plugin O-ParametricEQ
step zh-lint      node scripts/i18n-zh-lint.js --plugin O-ParametricEQ
step ui-labels    node scripts/check-ui-labels.js --plugin O-ParametricEQ
step boot         node scripts/boot-all-uis.js --strict-tips
step pn1          node "$P/tests/preset-name-fit/preset_name_fit.js"
step wv2          bash "$P/tests/windows-webview2-gate.sh"

# render --long here (its own step, before the bench so the bench's quiet() waits for nothing)
cd "$P"
step render-long "$R" --long --lid-dir "$S/sessions"

# 20. editor bench, rebuilt against the final tree
B=$P/.planning/stages/4-polish/verify-4.2/editor-bench
[ -d "$B/build-rel" ] || cmake -S "$B" -B "$B/build-rel" -G Ninja -DCMAKE_BUILD_TYPE=Release > "$E/bench-cfg-rel.log" 2>&1
step bench-build-rel cmake --build "$B/build-rel"
[ -d "$B/build-dbg" ] || cmake -S "$B" -B "$B/build-dbg" -G Ninja -DCMAKE_BUILD_TYPE=Debug > "$E/bench-cfg-dbg.log" 2>&1
step bench-build-dbg cmake --build "$B/build-dbg"
step bench bash "$B/run-all.sh"

# 21. --g10 alone (D6): nothing else running, screen unlocked, one re-run on a FAIL
until ! pgrep -f "pluginval|render-harness|designer-harness|EditorBench.app" >/dev/null && ! pgrep -x auval >/dev/null && ! pgrep -x ninja >/dev/null; do sleep 15; done
until [ "$("$B/lockstate")" = "0" ]; do sleep 20; done
uptime > "$E/g10-load.txt"
if ! step g10 caffeinate -i "$R" --g10; then
  sleep 120; uptime >> "$E/g10-load.txt"
  step g10-rerun caffeinate -i "$R" --g10
fi
echo DONE >> "$E/battery.txt"
