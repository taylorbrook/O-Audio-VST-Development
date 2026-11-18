#!/bin/bash
# dynamic-eq W6: the five UI gates (+ PN1 optional), from verify-4.2/battery.sh step 19.
# usage: ui-gates.sh <evidence dir> [pn1]
REPO=/Users/taylorbrook/Dev/VST-development; P=$REPO/plugins/O-ParametricEQ; E=$1
mkdir -p "$E"; : > "$E/ui-gates.txt"; cd "$REPO"
step() { local n="$1"; shift; "$@" > "$E/$n.log" 2>&1; echo "$n rc $?" >> "$E/ui-gates.txt"; }
step check-i18n node scripts/check-i18n.js
step fr-lint    node scripts/i18n-fr-lint.js --plugin O-ParametricEQ --strict
step fr-lint-all node scripts/i18n-fr-lint.js --strict
step zh-lint    node scripts/i18n-zh-lint.js --plugin O-ParametricEQ
step zh-lint-all node scripts/i18n-zh-lint.js
step ui-labels  node scripts/check-ui-labels.js --plugin O-ParametricEQ
step boot       node scripts/boot-all-uis.js --strict-tips
[ "${2:-}" = pn1 ] && step pn1 node "$P/tests/preset-name-fit/preset_name_fit.js"
echo DONE >> "$E/ui-gates.txt"
