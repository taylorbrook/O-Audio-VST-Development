#!/bin/bash
# v1.9.0 corpus-reference gate: state_gate rows + the cross-version null (row X):
# a 1.8.1-format session restored by the v1.8.1 backup build and by this build
# must render byte-identical audio.
#   usage: OUT=... gate_state.sh   (builds both, runs, prints PASS/FAIL)
set -e
H="$(cd "$(dirname "$0")" && pwd)"
R="$(cd "$H/../../../../.." && pwd)"
OUT="${OUT:-${TMPDIR:-/tmp}/tfr}"; mkdir -p "$OUT"
OUT="$OUT" TARGETS=state_gate "$H/build.sh"
OUT="$OUT" SRC="$R/backups/O-TextureForge/v1.8.1/Source" SUFFIX=_old EXTRA_FLAGS=-DOLD_API TARGETS=state_gate "$H/build.sh"
W="$OUT/xver"; rm -rf "$W"; mkdir -p "$W"
"$OUT/state_gate" "$OUT" | grep -E "^(PASS|FAIL)|failure"
"$OUT/state_gate" mkold "$W"
"$OUT/state_gate_old" render "$W/old_session.state" "$W/old.f32" | grep -v "^Corpus loaded"
"$OUT/state_gate"     render "$W/old_session.state" "$W/new.f32" | grep -v "^Corpus loaded"
if cmp -s "$W/old.f32" "$W/new.f32" && [ "$(stat -f%z "$W/new.f32")" -gt 400000 ]; then
    echo "PASS X. 1.8.1-format session: v1.8.1 build and this build render byte-identical ($(stat -f%z "$W/new.f32") bytes)"
else
    echo "FAIL X. 1.8.1-format session renders differently across versions"; exit 1
fi
