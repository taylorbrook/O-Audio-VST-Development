#!/bin/bash
# Builds the interpolation harness against a source tree.
# usage: [OUT=..] build.sh                       tfi_new (working tree) + tfi_old (v1.9.1 backup)
#        [OUT=..] build.sh <dspDir> <name> [-DNEW_LOADER]   one binary, tfi_<name>
# then:  OUT=... python3 gate.py
set -e
H="$(cd "$(dirname "$0")" && pwd)"
R="$(cd "$H/../../../.." && pwd)"
OUT="${OUT:-${TMPDIR:-/tmp}/tfi}"; mkdir -p "$OUT"
J="${JUCE_DIR:-$HOME/JUCE}/modules"; D="$R/build/_deps"
FL=(-std=c++20 -O3 -DNDEBUG -D_LIBCPP_DISABLE_AVAILABILITY -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 -DJUCE_STANDALONE_APPLICATION=1
    -I "$H/shim" -I "$J" -I "$D/nanoflann-src/include" -I "$D/umappp-src/include" -I "$D/knncolle-src/include" -I "$D/irlba-src/include"
    -I "$D/aarand-src/include" -I "$D/subpar-src/include" -I "$D/sanisizer-src/include" -I "$D/eigen-src"
    -idirafter "$R/modules/synthesis/grain-engine/cpp")   # after -I: its GrainScheduler.h must not shadow ours
FW=(-framework Foundation -framework Accelerate -framework CoreAudio -framework CoreMIDI -framework AudioToolbox -framework IOKit -framework Security -framework AppKit)
for m in juce_core juce_events juce_data_structures juce_audio_basics juce_audio_formats juce_dsp; do
    [ -f "$OUT/tfimod_$m.o" ] || clang++ -w "${FL[@]}" -x objective-c++ -c "$J/$m/$m.mm" -o "$OUT/tfimod_$m.o"
done
one() {   # <dspDir> <name> <flags>
    local S="$1" N="$2"; shift 2
    local O=()
    for f in GrainScheduler KDTreeSearch CorpusLoader DescriptorExtractor MFCCExtractor PCAProjection UMAPProjection; do
        clang++ -w "${FL[@]}" "$@" -I "$S" -c "$S/$f.cpp" -o "$OUT/$N.$f.o" & O+=("$OUT/$N.$f.o")
        [ $(( ${#O[@]} % 4 )) -eq 0 ] && wait
    done
    wait
    clang++ -w "${FL[@]}" "$@" -I "$S" "$H/interp.cpp" "${O[@]}" "$OUT"/tfimod_*.o "${FW[@]}" -o "$OUT/tfi_$N"
}
if [ $# -ge 2 ]; then S="$1"; N="$2"; shift 2; one "$S" "$N" "$@"
else
    one "$R/plugins/O-TextureForge/Source/dsp" new -DNEW_LOADER
    one "$R/backups/O-TextureForge/v1.9.1/Source/dsp" old
fi
