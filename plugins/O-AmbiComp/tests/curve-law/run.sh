#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# O-AmbiComp G-CURVE and its negative control (Stage 3 plan T14, P16).
#   plugins/O-AmbiComp/tests/curve-law/run.sh [<O-AmbiComp-render-test binary>]
#   default binary: build/plugins/O-AmbiComp/tests/render-harness/
#                   O-AmbiComp-render-test_artefacts/Release/O-AmbiComp-render-test
#
#   1. dump: the harness writes GR(x) from Source/dsp/GainComputer.h
#   2. gate: curve.mjs, the shipping js/curve.js and js/app.js against the dump
#   3. control: the same against a SCRATCH copy of the js directory whose
#      curve.js has the knee term removed. It must FAIL the LAW row. The
#      source tree is never edited.
# Needs node and a built harness. Exit 0 = gate passed AND control failed.
set -uo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PLUGIN="$(cd "$HERE/../.." && pwd)"
REPO="$(cd "$PLUGIN/../.." && pwd)"
BIN="${1:-$REPO/build/plugins/O-AmbiComp/tests/render-harness/O-AmbiComp-render-test_artefacts/Release/O-AmbiComp-render-test}"
JS="$PLUGIN/Source/ui/public/js"

if [ ! -x "$BIN" ]; then echo "curve-law: harness binary not found: $BIN"; exit 2; fi

SCRATCH="$(mktemp -d "${TMPDIR:-/tmp}/oac-curve.XXXXXX")"
trap 'rm -rf "$SCRATCH"' EXIT

echo "== dump =="
"$BIN" --dump-curve "$SCRATCH/curve.json" || { echo "curve-law: --dump-curve failed"; exit 1; }

echo
echo "== gate =="
node "$HERE/curve.mjs" "$SCRATCH/curve.json" "$JS" || { echo "curve-law: GATE FAILED"; exit 1; }

mkdir -p "$SCRATCH/js"
cp "$JS/curve.js" "$JS/app.js" "$SCRATCH/js/"
TOKEN='if (k > 0 && 2 * Math.abs(d) <= k) return'
COUNT="$(grep -cF "$TOKEN" "$JS/curve.js")"
if [ "$COUNT" != "1" ]; then
    echo "curve-law: control is VACUOUS: the knee line was found $COUNT times in curve.js (want 1)"; exit 1
fi
grep -vF "$TOKEN" "$JS/curve.js" > "$SCRATCH/js/curve.js"

echo
echo "== negative control (scratch copy: knee term removed from curve.js) =="
OUT="$(node "$HERE/curve.mjs" "$SCRATCH/curve.json" "$SCRATCH/js")"; RC=$?
echo "$OUT"
if [ "$RC" != "1" ]; then
    echo "curve-law: CONTROL DID NOT FAIL (exit $RC): the gate cannot see a missing knee"; exit 1
fi
if ! echo "$OUT" | grep -q "\[FAIL\] LAW:"; then
    echo "curve-law: control failed, but not on the LAW row"; exit 1
fi
echo
echo "curve-law: PASS (gate passed; control failed on the LAW row, as required)"
