#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# O-AmbiComp meter ballistics gate and its negative control (Stage 3 plan T13).
#   plugins/O-AmbiComp/tests/meter-ballistics/run.sh
#
#   1. gate: ballistics.mjs against the shipping Source/ui/public/js/meters.js
#   2. control: the same file against a SCRATCH copy of meters.js whose
#      release is a per-frame constant (rate / 60) instead of rate x the
#      frame's time delta. It must FAIL, and fail on the 60 / 120 comparison.
#      The source tree is never edited.
# Needs node. Exit 0 = gate passed AND control failed as required.
set -uo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PLUGIN="$(cd "$HERE/../.." && pwd)"
SRC="$PLUGIN/Source/ui/public/js/meters.js"

echo "== gate =="
node "$HERE/ballistics.mjs" "$SRC" || { echo "meter-ballistics: GATE FAILED"; exit 1; }

SCRATCH="$(mktemp -d "${TMPDIR:-/tmp}/oac-ballistics.XXXXXX")"
trap 'rm -rf "$SCRATCH"' EXIT
TOKEN='ratePerSecond * dtSeconds'
COUNT="$(grep -cF "$TOKEN" "$SRC")"
if [ "$COUNT" != "1" ]; then
    echo "meter-ballistics: control is VACUOUS: \"$TOKEN\" found $COUNT times in meters.js (want 1)"; exit 1
fi
sed "s|ratePerSecond \* dtSeconds|ratePerSecond / 60|" "$SRC" > "$SCRATCH/meters.js"
if cmp -s "$SRC" "$SCRATCH/meters.js"; then
    echo "meter-ballistics: control is VACUOUS: the scratch copy is unchanged"; exit 1
fi

echo
echo "== negative control (scratch copy: per-frame constant instead of the time delta) =="
OUT="$(node "$HERE/ballistics.mjs" "$SCRATCH/meters.js")"; RC=$?
echo "$OUT"
if [ "$RC" != "1" ]; then
    echo "meter-ballistics: CONTROL DID NOT FAIL (exit $RC): the gate cannot see a per-frame decay"; exit 1
fi
if ! echo "$OUT" | grep -q "\[FAIL\] level release at"; then
    echo "meter-ballistics: control failed, but not on the 60 / 120 release comparison"; exit 1
fi
echo
echo "meter-ballistics: PASS (gate passed; control failed on the 60 / 120 comparison, as required)"
