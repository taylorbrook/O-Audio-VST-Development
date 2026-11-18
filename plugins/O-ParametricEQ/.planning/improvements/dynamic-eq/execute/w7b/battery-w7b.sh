#!/bin/bash
# dynamic-eq W7 + W8: harness battery on fresh objects (battery-harness.sh), render --long,
# G9 (b), param-dump (refreshes the REAL Factory/), UI gates + PN1.
set -u
REPO=/Users/taylorbrook/Dev/VST-development; P=$REPO/plugins/O-ParametricEQ
X=$P/.planning/improvements/dynamic-eq/execute; E=$X/w7b; S=/private/tmp/claude-501/-Users-taylorbrook-Dev-VST-development/f46d9dcb-6247-472b-9937-8e7045f79f64/scratchpad/w7b
R=$REPO/build/plugins/O-ParametricEQ/O-ParametricEQ-render-harness_artefacts/Release/O-ParametricEQ-render-harness
bash $X/battery-harness.sh $E $S
cd $P; "$R" --long --lid-dir "$S/sessions" > $E/render-long.log 2>&1; echo "render-long rc $?" >> $E/battery.txt
bash $P/tests/g9b/run.sh > $E/g9b.log 2>&1; echo "g9b rc $?" >> $E/battery.txt
cd $REPO/build && ninja O-ParametricEQ-param-dump > $E/param-dump-build.log 2>&1; echo "param-dump-build rc $?" >> $E/battery.txt
PD=$(find $REPO/build/plugins/O-ParametricEQ -type f -perm +111 -name O-ParametricEQ-param-dump | head -1)
"$PD" > $E/param-dump.tsv 2> $E/param-dump.err; echo "param-dump rc $? ($PD)" >> $E/battery.txt
bash $X/w6/ui-gates.sh $E/gates pn1; echo "ui-gates done" >> $E/battery.txt
echo ALLDONE >> $E/battery.txt
