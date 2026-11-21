#!/usr/bin/env bash
#  This file is part of O-simpleDrumMachine, an Ouaricon Audio plugin.
#  Copyright (C) 2026  Ouaricon Audio
#  SPDX-License-Identifier: AGPL-3.0-or-later
#
#  prefs-check.sh — Load... chooser last-folder prefs round trip (PLAN-3.2 T15).
#  Extracts the real helpers from Source/PluginEditor.cpp (kLastSampleFolderKey
#  through the end of storeLastFolder), compiles them with juce_core /
#  juce_events / juce_data_structures as a JUCE_DEBUG console, and runs it
#  under CFFIXED_USER_HOME=<scratch>. Any "JUCE Assertion failure" on stderr
#  fails the gate (File (relative path) asserts; startFolder guards it).
#  macOS only. Usage: bash tests/chooser-prefs/prefs-check.sh [JUCE dir]
#  Exit: 0 pass, 1 failures, 2 setup error.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
PLUGIN="$(cd "$HERE/../.." && pwd)"
REPO="$(cd "$PLUGIN/../.." && pwd)"
JUCE="${1:-$(sed -n 's/^JUCE_SOURCE_DIR:STATIC=//p' "$REPO/build/CMakeCache.txt" 2>/dev/null)}"
[ -d "$JUCE/modules/juce_core" ] || { echo "FAIL JUCE modules not found ($JUCE)"; exit 2; }

WORK="$(mktemp -d)"; trap 'rm -rf "$WORK"' EXIT
awk '/const char\* const kLastSampleFolderKey/ {on=1}
     on {print}
     on && /^    void storeLastFolder/ {inStore=1}
     inStore && /^    }$/ {exit}' "$PLUGIN/Source/PluginEditor.cpp" > "$WORK/prefs-helpers.inc"
for sym in kLastSampleFolderKey makeUiPrefsOptions startFolder storeLastFolder; do
    grep -q "$sym" "$WORK/prefs-helpers.inc" || { echo "FAIL extract: $sym not found in PluginEditor.cpp block"; exit 2; }
done
echo "extracted $(wc -l < "$WORK/prefs-helpers.inc" | tr -d ' ') lines from Source/PluginEditor.cpp (sha256 $(shasum -a 256 "$WORK/prefs-helpers.inc" | cut -c1-16))"

DEFS="-DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 -DJUCE_STANDALONE_APPLICATION=1 -DJUCE_USE_CURL=0 -DJUCE_DEBUG=1 -DDEBUG=1 -DJUCE_MODULE_AVAILABLE_juce_core=1 -DJUCE_MODULE_AVAILABLE_juce_events=1 -DJUCE_MODULE_AVAILABLE_juce_data_structures=1"
if ! clang++ -std=c++17 -O0 -w $DEFS -I"$JUCE/modules" -I"$WORK" \
        "$HERE/main.cpp" "$JUCE/modules/juce_core/juce_core.mm" "$JUCE/modules/juce_core/juce_core_CompilationTime.cpp" "$JUCE/modules/juce_events/juce_events.mm" \
        "$JUCE/modules/juce_data_structures/juce_data_structures.mm" \
        -framework Foundation -framework AppKit -framework IOKit -framework Security -framework CoreServices \
        -o "$WORK/chooser-prefs" > "$WORK/cc.log" 2>&1; then
    echo "FAIL compile"; tail -20 "$WORK/cc.log"; exit 2
fi

mkdir -p "$WORK/home/Music"
CFFIXED_USER_HOME="$WORK/home" "$WORK/chooser-prefs" "$WORK/home" 2> "$WORK/stderr.txt"
RC=$?
if grep -q "JUCE Assertion failure" "$WORK/stderr.txt"; then
    echo "FAIL JUCE assertion(s):"; grep "JUCE Assertion failure" "$WORK/stderr.txt"; RC=1
else
    echo "PASS 0 JUCE assertions (JUCE_DEBUG console)"
fi
echo "EXIT $RC"
exit $RC
