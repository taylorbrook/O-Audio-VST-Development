#!/usr/bin/env bash
# TOOL-06: verify-freshness.py reads the JUCE pin from .github/juce-version.txt,
# --all refuses (exit 1, no doc modified), and the old hard-coded default is gone.
# Everything runs on a temp copy of the script. Env SCRIPT overrides the script under test
# (used by negative controls).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SCRIPT="${SCRIPT:-$HERE/../verify-freshness.py}"
REAL_PIN="$(tr -d ' \n' < "$HERE/../../../.github/juce-version.txt")"
W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
FAILED=0
pass() { echo "PASS $1"; }
fail() { FAILED=$((FAILED+1)); echo "FAIL $1"; shift; for l in "$@"; do echo "     $l"; done; }
sha() { shasum -a 256 "$1" | awk '{print $1}'; }
mk() {  # mk <pin-content|__MISSING__> -> sets T
  T="$W/t$RANDOM$RANDOM"; mkdir -p "$T/.claude/scripts" "$T/research" "$T/.github"
  cp "$SCRIPT" "$T/.claude/scripts/verify-freshness.py"
  cp "$HERE/../research_frontmatter.py" "$T/.claude/scripts/research_frontmatter.py"
  printf -- '---\ntitle: "x"\nlast_verified: 2020-01-01\njuce_version: "8.0.0"\n---\nbody\n' > "$T/research/a.md"
  printf -- '---\ntitle: "y"\nlast_verified: 2020-01-02\njuce_version: "8.0.0"\n---\nbody\n' > "$T/research/b.md"
  [ "$1" = "__MISSING__" ] || printf '%s' "$1" > "$T/.github/juce-version.txt"
}
run() { (cd "$T" && python3 .claude/scripts/verify-freshness.py "$@" >"$T/out" 2>"$T/err"); }
hashes() { sha "$T/research/a.md"; sha "$T/research/b.md"; }
TODAY=$(date +%Y-%m-%d)

# (a) pin comes from the file
mk $'9.9.9\n'; run research/a.md; rc=$?
if [ $rc -eq 0 ] && grep -q '^juce_version: "9.9.9"$' "$T/research/a.md" && grep -q "^last_verified: $TODAY\$" "$T/research/a.md"
then pass "stamp uses pin 9.9.9 from a temp pin file (not repo pin, not old default)"
else fail "stamp uses pin 9.9.9 from temp pin file" "rc=$rc" "$(grep '^juce_version' "$T/research/a.md")"; fi

mk $'8.1.2\n'; run --check; 
if grep -q 'JUCE pin: 8.1.2' "$T/out"; then pass "--check prints the pin read from the temp file (8.1.2)"
else fail "--check prints pin from file" "out: $(head -1 "$T/out")"; fi

mk $'7.7.7\n'; run --juce-version 5.5.5 research/a.md
if grep -q '^juce_version: "5.5.5"$' "$T/research/a.md"; then pass "--juce-version overrides the pin for one run"
else fail "--juce-version override" "$(grep '^juce_version' "$T/research/a.md")"; fi

mk "$REAL_PIN"; run research/a.md
if grep -q "^juce_version: \"$REAL_PIN\"\$" "$T/research/a.md"; then pass "real repo pin ($REAL_PIN) is what is stamped"
else fail "real repo pin stamped" "$(grep '^juce_version' "$T/research/a.md")"; fi

for pin in "" "__MISSING__" $'8.0\n' $'latest\n'; do
  mk "$pin"; before="$(hashes)"; run research/a.md; rc=$?
  if [ $rc -eq 1 ] && grep -q 'juce-version\.txt' "$T/err" && [ "$before" = "$(hashes)" ]
  then pass "bad pin $(printf %q "$pin") exits 1 naming the file, nothing stamped"
  else fail "bad pin $(printf %q "$pin")" "rc=$rc" "stderr: $(head -1 "$T/err")"; fi
done

# (b) --all refused in many orderings, no doc changes
for variant in "--all" "--all research/a.md" "research/a.md --all" "--check --all" "--all --check" \
               "--juce-version 9.9.9 --all" "--all --juce-version 9.9.9 research/a.md research/b.md" \
               "--threshold 1 --all" "--all --bogus-flag" "--al" "--all --threshold abc"; do
  mk $'8.0.15\n'; before="$(hashes)"; run $variant; rc=$?
  if [ $rc -eq 1 ] && grep -q -- '--all is disabled' "$T/err" && [ "$before" = "$(hashes)" ]
  then pass "'$variant' refused exit 1, docs unchanged"
  else fail "'$variant' refused" "rc=$rc (want 1)" "docs changed: $([ "$before" = "$(hashes)" ] && echo no || echo YES)" "stderr: $(head -1 "$T/err")"; fi
done

# (c) old hard-coded default gone
if grep -q 'DEFAULT_JUCE_VERSION' "$SCRIPT" || grep -q '8\.0\.4' "$SCRIPT"
then fail "old default (DEFAULT_JUCE_VERSION / 8.0.4) removed" "still present in script"
else pass "old default (DEFAULT_JUCE_VERSION / 8.0.4) not in script"; fi
if grep -nE '["'"'"'][0-9]+\.[0-9]+\.[0-9]+["'"'"']' "$SCRIPT" | grep -v '^.*#' | grep -q .
then fail "no hard-coded version literal in script" "$(grep -nE '["'"'"'][0-9]+\.[0-9]+\.[0-9]+["'"'"']' "$SCRIPT")"
else pass "no hard-coded MAJOR.MINOR.PATCH literal in script"; fi

[ $FAILED -eq 0 ]
