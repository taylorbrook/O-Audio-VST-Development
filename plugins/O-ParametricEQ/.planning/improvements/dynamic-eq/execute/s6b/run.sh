#!/bin/bash
# S6b (dynamic-eq PLAN Task 1.3): a 0.12.0 state opened by the frozen 0.11.0
# build keeps the 120 bNN_dyn_* children through its save.
#   1. build s6b against backups/O-ParametricEQ/v0.11.0/Source (0.11.0) and the
#      working Source (0.12.0)
#   2. 0.12.0: make a blob with every parameter random (dyn included)
#   3. 0.11.0: load it, save it            -> blob011
#   4. 0.12.0: load blob011, save it       -> blob012b (the values come home)
#      0.12.0: load blob012, save it       -> blob012self (a direct reopen)
#   5. check.py: blob011 holds the 120 dyn children with blob012's values,
#      stateVersion 1; blob012b's 316 values equal blob012self's exactly (the
#      0.11.0 hop changes nothing a direct reopen does not) and blob012's within
#      1e-6 relative (a skewed float can move one ULP on any reopen); and the control
#      (blob011 with one dyn child removed) FAILS the same check.
# Usage: run.sh <scratch-dir>. Everything runs under CFFIXED_USER_HOME=<scratch>/home.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO=/Users/taylorbrook/Dev/VST-development
S="${1:?scratch dir}"
mkdir -p "$S/home"
export CFFIXED_USER_HOME="$S/home"

SRC_DIR=$REPO/backups/O-ParametricEQ/v0.11.0/Source OUT_DIR=$S/b011 bash "$HERE/build.sh"
OUT_DIR=$S/b012 bash "$HERE/build.sh"

cd "$S"
"$S/b012/s6b" make blob012.bin 20261117
"$S/b011/s6b" roundtrip blob012.bin blob011.bin
"$S/b012/s6b" roundtrip blob011.bin blob012b.bin
"$S/b012/s6b" roundtrip blob012.bin blob012self.bin
# The fake home took the factory bank (the constructor's write), not ~/Library.
ls "$S/home/Library/O-ParametricEQ/Presets/Factory" > /dev/null
python3 -I "$HERE/check.py" blob012.bin blob011.bin blob012b.bin blob012self.bin
