#!/bin/bash
# Stage 1 (Foundation) gate battery — PLAN.md T12.
# Every step logs to $E/<step>.log and appends "<step> rc N" plus start/end
# timestamps to $E/battery.txt; a FAIL does not stop the run. Run in the
# background (600 s executor watchdog; pluginval L10 × 193 params is slow).
set -u
REPO=/Users/taylorbrook/Dev/VST-development
P=$REPO/plugins/O-simpleDrumMachine
E=$P/.planning/stages/1-foundation/gates
BUILD=$REPO/build
PV=/Applications/pluginval.app/Contents/MacOS/pluginval
SC=$(find "$BUILD/plugins/O-simpleDrumMachine" -type f -perm +111 -name O-simpleDrumMachine-state-check | head -1)
mkdir -p "$E"; : > "$E/battery.txt"
step() {
  local name="$1"; shift
  local t0=$(date +%s)
  echo "== $name start $(date +%T)" >> "$E/battery.txt"
  "$@" > "$E/$name.log" 2>&1; local rc=$?
  echo "$name rc $rc wall $(( $(date +%s) - t0 ))s end $(date +%T)" >> "$E/battery.txt"
  return $rc
}

cd "$REPO"
step state-check "$SC"
step install ./scripts/build-and-install.sh O-simpleDrumMachine
step pluginval-vst3 "$PV" --strictness-level 10 --timeout-ms 600000 --validate "$HOME/Library/Audio/Plug-Ins/VST3/O-simpleDrumMachine-dev.vst3"
step pluginval-au   "$PV" --strictness-level 10 --timeout-ms 600000 --validate "$HOME/Library/Audio/Plug-Ins/Components/O-simpleDrumMachine-dev.component"
step auval auval -v aumu OsDm OuDv
step check-i18n node scripts/check-i18n.js
step i18n-fr-lint node scripts/i18n-fr-lint.js
step i18n-zh-lint node scripts/i18n-zh-lint.js
echo "== done $(date +%T)" >> "$E/battery.txt"
