#!/usr/bin/env bash
#  This file is part of O-simpleDrumMachine, an Ouaricon Audio plugin.
#  Copyright (C) 2026  Ouaricon Audio
#  SPDX-License-Identifier: AGPL-3.0-or-later
#
#  uitick-key-diff.sh — page onUiTick reads <-> C++ uiTick keys (PLAN-3.2 T11).
#
#  Page set = every `d.<key>` read inside `function onUiTick(d) { ... }` of
#             Source/ui/public/index.html (body = the opening line through the
#             first line that is exactly "}").
#  C++  set = every setProperty ("<key>", ...) literal inside
#             OSimpleDrumMachineAudioProcessorEditor::timerCallback() of
#             Source/PluginEditor.cpp (body through the first "^}").
#
#  PASS: both one-way differences are empty (a page-only key is a read that
#  is always undefined; a C++-only key is dead payload).
#  Non-vacuity: both sets must hold at least 8 keys (PLAN-3.2 Pitfall 10:
#  infoRevision triggers velocities lastSeq lastNote lastVelocity playheadPad
#  playheadPos); an extractor that matched nothing fails instead of passing
#  on an empty diff.
#
#  Usage: bash tests/ui-probes/uitick-key-diff.sh [index.html] [PluginEditor.cpp]
#         (arguments default to the plugin's own files; the negative control
#          passes scratch copies)
#  Exit:  0 pass, 1 key sets differ, 2 vacuous / missing input.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
PLUGIN="$(cd "$HERE/../.." && pwd)"
PAGE="${1:-$PLUGIN/Source/ui/public/index.html}"
EDITOR="${2:-$PLUGIN/Source/PluginEditor.cpp}"

for f in "$PAGE" "$EDITOR"; do
    [ -f "$f" ] || { echo "FAIL missing input: $f"; exit 2; }
done

TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT

awk '/^function onUiTick\(/ {on=1} on {print} on && /^}$/ {exit}' "$PAGE" \
    | grep -oE '\bd\.[A-Za-z]+' | sed 's/^d\.//' | LC_ALL=C sort -u > "$TMP/page"

awk '/::timerCallback\(\)/ {on=1} on {print} on && /^}$/ {exit}' "$EDITOR" \
    | grep -oE 'setProperty \("[A-Za-z]+"' | sed -E 's/^.*\("//; s/"$//' | LC_ALL=C sort -u > "$TMP/cpp"

NPAGE=$(wc -l < "$TMP/page" | tr -d ' ')
NCPP=$(wc -l < "$TMP/cpp" | tr -d ' ')
echo "page onUiTick reads ($NPAGE): $(tr '\n' ' ' < "$TMP/page")"
echo "C++ uiTick keys     ($NCPP): $(tr '\n' ' ' < "$TMP/cpp")"

LC_ALL=C comm -23 "$TMP/page" "$TMP/cpp" > "$TMP/pageonly"
LC_ALL=C comm -13 "$TMP/page" "$TMP/cpp" > "$TMP/cpponly"
echo "page-only: $(tr '\n' ' ' < "$TMP/pageonly")"
echo "C++-only:  $(tr '\n' ' ' < "$TMP/cpponly")"

if [ -s "$TMP/pageonly" ] || [ -s "$TMP/cpponly" ]; then
    echo "FAIL uiTick key sets differ"
    exit 1
fi
if [ "$NPAGE" -lt 8 ] || [ "$NCPP" -lt 8 ]; then
    echo "FAIL vacuous: page set $NPAGE / C++ set $NCPP (< 8) — the extractor matched too little"
    exit 2
fi
echo "PASS uiTick keys identical ($NPAGE)"
exit 0
