#!/bin/bash
# dynamic-eq W0 baseline and per-wave I1 check: the harness subset of
# stages/4-polish/verify-4.2/battery.sh (steps 14-15) on fresh objects.
# Usage: baseline.sh <evidence-dir> <scratch-dir> [label]
set -u
REPO=/Users/taylorbrook/Dev/VST-development
P=$REPO/plugins/O-ParametricEQ
E=$1
S=$2
BUILD=$REPO/build
R=$BUILD/plugins/O-ParametricEQ/O-ParametricEQ-render-harness_artefacts/Release/O-ParametricEQ-render-harness
mkdir -p "$E" "$S"; : > "$E/battery.txt"
step() { local name="$1"; shift; echo "== $name $(date +%T)" >> "$E/battery.txt"; "$@" > "$E/$name.log" 2>&1; local rc=$?; echo "$name rc $rc" >> "$E/battery.txt"; return $rc; }
echo "HEAD $(git -C $REPO rev-parse --short HEAD)" >> "$E/battery.txt"
cd "$BUILD"
find plugins/O-ParametricEQ/CMakeFiles -name '*.o' \( -path '*tests*' -o -path '*Source*' \) -delete
step build-harness ninja O-ParametricEQ-render-harness O-ParametricEQ-designer-harness
D=$(find plugins/O-ParametricEQ -type f -perm +111 -name O-ParametricEQ-designer-harness | head -1)
cd "$P"
rm -rf "$S/sessions"; mkdir -p "$S/sessions"
step dump "$R" --dump-sessions "$S/sessions"
(cd "$S/sessions" && shasum -a 256 *.f32) > "$E/sessions.sha"
step sessions-vs-050 diff <(awk '{print $1}' "$E/sessions.sha") <(awk '{print $1}' "$P/.planning/stages/4-polish/verify-4.1/sessions-0100.sha")
step designer "$BUILD/$D"
step render "$R" --lid-dir "$S/sessions"
"$R" --dump-params > "$E/params-dump.tsv" 2> "$E/params.err"
step params-golden cmp "$E/params-dump.tsv" "$P/tests/golden/params.tsv"
step probe-build env OUT_DIR=$S/probe bash "$P/.planning/stages/3-gui/research-3.3/probe/build.sh"
step probe-n "$S/probe/probe33" n
echo DONE >> "$E/battery.txt"
