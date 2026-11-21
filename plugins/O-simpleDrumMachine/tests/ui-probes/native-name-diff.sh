#!/usr/bin/env bash
#  This file is part of O-simpleDrumMachine, an Ouaricon Audio plugin.
#  Copyright (C) 2026  Ouaricon Audio
#  SPDX-License-Identifier: AGPL-3.0-or-later
#
#  native-name-diff.sh — page <-> C++ native-function name diff (PLAN-3.1 T10).
#
#  Page set  = every name the page asks for (callNative / getNativeFunction in
#              Source/ui/public/index.html) UNION the names the drop-streaming
#              module JS asks for.
#  C++ set   = every withNativeFunction ("...") in Source/PluginEditor.cpp
#              UNION the juce::Identifier ("...") names the module's
#              SessionManager::getNativeFunctions() registers (the editor
#              registers all of them in a loop).
#
#  PASS: page-only set is EMPTY (a page-only name is a bridge gap: a control
#  that silently does nothing in a DAW — pattern_webview_native_fn_bridge_gap).
#  C++-only names are printed for information.
#  Non-vacuity: both sets must be non-empty and the page set must hold at
#  least the 13 names (RESEARCH-3.1 §3 inventories 12; Stage 3.2 adds
#  resetPadToFactory); an extractor that matched
#  nothing fails rather than passing on an empty diff.
#
#  Usage: bash plugins/O-simpleDrumMachine/tests/ui-probes/native-name-diff.sh
#  Exit:  0 pass, 1 page-only names found, 2 vacuous / missing input.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
PLUGIN="$(cd "$HERE/../.." && pwd)"
REPO="$(cd "$PLUGIN/../.." && pwd)"
PAGE="$PLUGIN/Source/ui/public/index.html"
EDITOR="$PLUGIN/Source/PluginEditor.cpp"
MOD_JS="$REPO/modules/core/webview-drop-streaming/js/webview-drop-streaming.js"
MOD_H="$REPO/modules/core/webview-drop-streaming/cpp/WebViewDropStreaming.h"

for f in "$PAGE" "$EDITOR" "$MOD_JS" "$MOD_H"; do
    [ -f "$f" ] || { echo "FAIL missing input: $f"; exit 2; }
done

TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT

{ grep -oE "(callNative|getNativeFunction)\(['\"][A-Za-z]+" "$PAGE"
  grep -oE "(callNative|getNativeFunction)\(['\"][A-Za-z]+" "$MOD_JS"
} | sed -E "s/^.*\(['\"]//" | LC_ALL=C sort -u > "$TMP/page"

{ grep -oE 'withNativeFunction \("[A-Za-z]+"' "$EDITOR" | sed -E 's/^.*\("//; s/"$//'
  grep -oE 'juce::Identifier \("dropSession[A-Za-z]+"' "$MOD_H" | sed -E 's/^.*\("//; s/"$//'
} | LC_ALL=C sort -u > "$TMP/cpp"

NPAGE=$(wc -l < "$TMP/page" | tr -d ' ')
NCPP=$(wc -l < "$TMP/cpp" | tr -d ' ')
echo "page names ($NPAGE): $(tr '\n' ' ' < "$TMP/page")"
echo "C++  names ($NCPP): $(tr '\n' ' ' < "$TMP/cpp")"

if [ "$NPAGE" -lt 13 ] || [ "$NCPP" -lt 1 ]; then
    echo "FAIL vacuous: page set $NPAGE (< 13) or C++ set $NCPP empty — the extractor matched nothing useful"
    exit 2
fi

LC_ALL=C comm -23 "$TMP/page" "$TMP/cpp" > "$TMP/pageonly"
LC_ALL=C comm -13 "$TMP/page" "$TMP/cpp" > "$TMP/cpponly"
echo "C++-only (info): $(tr '\n' ' ' < "$TMP/cpponly")"

if [ -s "$TMP/pageonly" ]; then
    echo "FAIL page-only names (bridge gap): $(tr '\n' ' ' < "$TMP/pageonly")"
    exit 1
fi
echo "PASS page-only set empty ($NPAGE page names all registered)"
exit 0
