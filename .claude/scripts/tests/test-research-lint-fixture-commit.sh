#!/usr/bin/env bash
# LINT-01 / SC2: prove every `audit: category-1` rule of research-lint on the
# fixture commit (8f348be1, the milestone-start tree that still holds the audit
# Category 1 positives) before Phases 29+ remove them. A later zero from the
# lint is trusted only as far as (g), (g2) and (h) reach: recall and severity
# on the audit rows, precision on the negative / refuted rows, and liveness
# of each rule (Pitfall 5: a lint that cannot fail reads as clean).
#
# Per category-1 rule, what each step proves:
#   (f) engine cross-check. research/ at SHA is extracted with git archive
#       into a temp dir and linted with --only <ids> --json. `git grep -n -P`
#       (PCRE, git's own line iteration) run on SHA with the rule's own
#       patterns (README files excluded, lines inside each file's frontmatter
#       dropped; closing '---' found with awk over `git show`) must give the
#       same path:line set as the lint (Python re, its frontmatter and README
#       scope). This proves the engine, not the patterns: both sides use the
#       same patterns, so (f) cannot see over-matching. reported must equal
#       matched (SHA holds no suppression, banner or callout line, asserted
#       in (c)).
#   (g) recall and severity: every confirmed / changed row of
#       fixtures/research-lint-known-positives.txt has its token on its stated
#       SHA line and is reported by the lint at that path:line under its rule
#       with a severity in {error, warn}: info (a caveat must not clear an
#       audit-confirmed defect), an empty or an unknown severity fails, and so
#       does a severity extraction that exits non-zero or reads nothing;
#       reported >= the rule's audit rows. Its PASS line prints only when no
#       row of the rule failed.
#   (g2) precision floor: every negative row of the fixture has its token on
#       its stated SHA line, and no negative row and no refuted row with a
#       numeric line is reported by the lint at that path:line under its
#       rule. Guards before the loop fail when the fixture holds no negative
#       row, or a negative or numeric-line refuted row names a rule the proof
#       does not run. The floor is non-empty overall, not per rule: a rule
#       with negative=0 has no precision check, and a NOTE line names it.
#   (h) liveness: the rule's first bad sample planted into the extracted tree
#       raises its matched count by at least 1.
#
# Env overrides (negative controls): SHA (default 8f348be1), RULES (default
# the repo registry; a pre-fix registry copy must go red in (g) and (g2)),
# KNOWN (default the repo known-positives fixture; one without negative rows,
# or with a negative row for a rule outside category-1, must go red).
# Reads the repo with git only; writes only under mktemp -d. Never touches
# research/. Prints PASS / FAIL lines and `rule <id>: lint=<n> grep=<n>
# audit=<n> negative=<n>`; exit 0 only with no FAIL.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../.." && pwd)"
LINT="$HERE/../research-lint.py"
SHA="${SHA:-8f348be1}"
RULES="${RULES:-$HERE/../research-lint-rules.yaml}"
KNOWN="${KNOWN:-$HERE/../fixtures/research-lint-known-positives.txt}"
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
FAILED=0
pass() { echo "PASS $1"; }
fail() { FAILED=$((FAILED+1)); echo "FAIL $1"; shift; for l in "$@"; do echo "     $l"; done; }
g() { git -C "$REPO" "$@"; }

# (a) the fixture commit must exist in this clone
if ! g cat-file -e "${SHA}^{commit}" 2>/dev/null; then
  fail "fixture commit $SHA is not in this clone (fetch it; the proof cannot run)"
  echo "research-lint fixture-commit proof: $FAILED FAIL"; exit 1
fi
pass "fixture commit $SHA present"

# (b) extract research/ at SHA
mkdir -p "$T/tree" "$T/meta"
if g archive "$SHA" research | tar -x -C "$T/tree"; then
  pass "research/ at $SHA extracted ($(find "$T/tree/research" -name '*.md' ! -name README.md | wc -l | tr -d ' ') docs)"
else
  fail "git archive $SHA research failed"; echo "research-lint fixture-commit proof: $FAILED FAIL"; exit 1
fi

# (c) no suppression / banner / callout line at SHA, so lint scope == grep scope
forms=$(g grep -c -E -e 'research-lint:|lint-allow:' -e '^[[:space:]]*> \*\*Status: ' \
          -e '^[[:space:]]*> \*\*Corrected ' "$SHA" -- 'research/*.md' 2>/dev/null \
        | awk -F: '{s+=$NF} END {print s+0}')
if [ "$forms" -eq 0 ]; then pass "$SHA holds 0 suppression / banner / callout lines"
else fail "$SHA holds $forms suppression / banner / callout lines; lint and grep scopes differ"; fi

# (d) category-1 ids, patterns and first bad samples from RULES
if ! python3 - "$RULES" "$T/meta" <<'PY'
import sys, yaml
from pathlib import Path
data = yaml.safe_load(open(sys.argv[1], encoding="utf-8"))
meta = Path(sys.argv[2])
ids = []
for rule in data.get("rules") or []:
    if rule.get("audit") != "category-1":
        continue
    ids.append(rule["id"])
    (meta / f"{rule['id']}.pats").write_text("".join(p + "\n" for p in rule["patterns"]), encoding="utf-8")
    (meta / f"{rule['id']}.bad").write_text(rule["samples"]["bad"][0], encoding="utf-8")
(meta / "ids").write_text("".join(i + "\n" for i in ids), encoding="utf-8")
PY
then fail "cannot read category-1 rules from $RULES"; echo "research-lint fixture-commit proof: $FAILED FAIL"; exit 1; fi
IDS=$(tr '\n' ',' < "$T/meta/ids" | sed 's/,$//')
NIDS=$(grep -c . "$T/meta/ids")
if [ "$NIDS" -ge 1 ]; then pass "$NIDS category-1 rules in $(basename "$RULES"): $IDS"
else fail "no 'audit: category-1' rule in $RULES"; echo "research-lint fixture-commit proof: $FAILED FAIL"; exit 1; fi

# (e) lint the extracted tree
if python3 "$LINT" --root "$T/tree" --rules "$RULES" --only "$IDS" --json "$T/lint.json" > "$T/lint.out" 2> "$T/lint.err"
then pass "lint on $SHA exits 0"
else fail "lint on $SHA exits non-zero" "$(head -3 "$T/lint.err")"; echo "research-lint fixture-commit proof: $FAILED FAIL"; exit 1; fi

# frontmatter end per file at SHA: the closing '---' line, 0 when line 1 is not '---'
fm_end() {
  g show "${SHA}:$1" | awk 'NR==1 { if ($0 != "---") { print 0; exit } next }
                            $0 == "---" { print NR; exit }
                            END { if (NR <= 1) print 0 }' | head -1
}

# lint findings for one rule as sorted path:line
lint_lines() {
  python3 - "$T/lint.json" "$1" <<'PY'
import json, sys
d = json.load(open(sys.argv[1], encoding="utf-8"))
for f in sorted({(f["path"], f["line"]) for f in d["findings"] if f["rule"] == sys.argv[2]}):
    print(f"{f[0]}:{f[1]}")
PY
}

# lint findings for one rule as path:line<TAB>severity, one python3 pass per
# rule; a line hit at both info and a louder level counts as the louder one
lint_sev() {
  python3 - "$T/lint.json" "$1" <<'PY'
import json, sys
d = json.load(open(sys.argv[1], encoding="utf-8"))
rank = {"info": 0, "warn": 1, "error": 2}
sev = {}
for f in d["findings"]:
    if f["rule"] != sys.argv[2]:
        continue
    k = f"{f['path']}:{f['line']}"
    # an unknown severity ranks below info, so it never shadows a known level
    if k not in sev or rank.get(f["severity"], -1) > rank.get(sev[k], -1):
        sev[k] = f["severity"]
for k in sorted(sev):
    print(f"{k}\t{sev[k]}")
PY
}

count_of() {  # count_of <json> <rule> <field>
  python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["counts"].get(sys.argv[2],{}).get(sys.argv[3],0))' "$1" "$2" "$3"
}

# known-positive rows: status<TAB>rule<TAB>path<TAB>line<TAB>token-or-reason
grep -v '^#' "$KNOWN" | grep -v '^[[:space:]]*$' > "$T/known" 2>/dev/null || : > "$T/known"

# precision-floor guards: an empty negative set, or a negative or numeric-line
# refuted row for a rule the proof does not run (or a misspelled one), would
# let (g2) pass without checking anything
awk -F'\t' '$1 == "negative"' "$T/known" > "$T/neg.all"
if [ ! -s "$T/neg.all" ]; then
  fail "known-positives fixture has no negative row (the precision floor would be vacuous)"
fi
awk -F'\t' '$1 == "negative" || ($1 == "refuted" && $4 ~ /^[0-9]+$/)' "$T/known" > "$T/prec.all"
while IFS="$(printf '\t')" read -r status krule path line token; do
  if ! grep -qx -- "$krule" "$T/meta/ids"; then
    fail "$status row $krule $path:$line names a rule the proof does not run"
  fi
done < "$T/prec.all"

while read -r rule; do
  [ -n "$rule" ] || continue
  # (f) engine cross-check: git grep -P with the same patterns
  g grep -n -P -f "$T/meta/$rule.pats" "$SHA" -- 'research/*.md' ':(exclude,glob)**/README.md' \
    > "$T/grep.$rule" 2>"$T/grep.$rule.err"
  grc=$?
  if [ $grc -gt 1 ]; then fail "rule $rule: git grep -P failed (rc $grc)" "$(head -2 "$T/grep.$rule.err")"; fi
  : > "$T/indep.$rule"
  cut -d: -f2,3 "$T/grep.$rule" | while IFS=: read -r path line; do
    end=$(awk -F'\t' -v p="$path" '$1 == p { print $2; exit }' "$T/meta/fm" 2>/dev/null)
    if [ -z "$end" ]; then
      end=$(fm_end "$path"); end=${end:-0}   # unclosed frontmatter: the lint lints from line 1
      printf '%s\t%s\n' "$path" "$end" >> "$T/meta/fm"
    fi
    [ "$line" -gt "$end" ] && echo "$path:$line"
  done | sort -u > "$T/indep.$rule"
  indep=$(grep -c . "$T/indep.$rule")
  matched=$(count_of "$T/lint.json" "$rule" matched)
  reported=$(count_of "$T/lint.json" "$rule" reported)
  lint_lines "$rule" | sort -u > "$T/lint.$rule"
  if ! lint_sev "$rule" > "$T/sev.$rule"; then
    fail "rule $rule: cannot read finding severities from the lint JSON"
  elif [ ! -s "$T/sev.$rule" ]; then
    fail "rule $rule: the severity extraction read no finding"
  fi
  if [ "$matched" -eq "$indep" ] && diff -q "$T/lint.$rule" "$T/indep.$rule" > /dev/null
  then pass "rule $rule: lint matched $matched == git grep -P with the same patterns $indep (same path:line set)"
  else fail "rule $rule: lint matched $matched != git grep -P with the same patterns $indep" \
       "only in lint:  $(comm -23 "$T/lint.$rule" "$T/indep.$rule" | tr '\n' ' ')" \
       "only in grep:  $(comm -13 "$T/lint.$rule" "$T/indep.$rule" | tr '\n' ' ')"; fi
  if [ "$reported" -eq "$matched" ]; then pass "rule $rule: reported $reported == matched $matched"
  else fail "rule $rule: reported $reported != matched $matched on a tree with no suppression"; fi

  # (g) known positives for this rule: reported, and never at info
  audit=0; gfail=$FAILED
  awk -F'\t' -v r="$rule" '$2 == r && ($1 == "confirmed" || $1 == "changed")' "$T/known" > "$T/kp.$rule"
  while IFS="$(printf '\t')" read -r status krule path line token; do
    audit=$((audit+1))
    text=$(g show "${SHA}:$path" 2>/dev/null | sed -n "${line}p")
    case "$text" in
      *"$token"*) ;;
      *) fail "known positive $status $rule $path:$line: token '$token' not on that $SHA line" "line: $text";;
    esac
    if grep -qx "$path:$line" "$T/lint.$rule"; then
      sev=$(awk -F'\t' -v k="$path:$line" '$1 == k { print $2; exit }' "$T/sev.$rule")
      case "$sev" in
        error|warn) ;;
        info) fail "known positive $status $rule $path:$line reported at info (a caveat cleared an audit-confirmed defect)";;
        *)    fail "known positive $status $rule $path:$line has severity '$sev' (expected error / warn)";;
      esac
    else fail "known positive $status $rule $path:$line not reported by the lint"; fi
  done < "$T/kp.$rule"
  if [ "$audit" -ge 1 ] && [ "$FAILED" -eq "$gfail" ]; then
    pass "rule $rule: all $audit audit rows reported at error / warn"
  fi

  # (g2) negative rows and numeric-line refuted rows must not be reported
  negative=0; g2fail=$FAILED
  awk -F'\t' -v r="$rule" '$2 == r && ($1 == "negative" || ($1 == "refuted" && $4 ~ /^[0-9]+$/))' \
    "$T/known" > "$T/neg.$rule"
  while IFS="$(printf '\t')" read -r status krule path line token; do
    negative=$((negative+1))
    if [ "$status" = "negative" ]; then
      text=$(g show "${SHA}:$path" 2>/dev/null | sed -n "${line}p")
      case "$text" in
        *"$token"*) ;;
        *) fail "negative row $rule $path:$line: token '$token' not on that $SHA line" "line: $text";;
      esac
    fi
    if grep -qx "$path:$line" "$T/lint.$rule"; then
      fail "$status row $rule $path:$line is reported but must not be reported"
    fi
  done < "$T/neg.$rule"
  echo "rule $rule: lint=$reported grep=$indep audit=$audit negative=$negative"
  if [ "$negative" -eq 0 ]; then echo "NOTE rule $rule: no precision rows (negative=0), precision unchecked"; fi
  if [ "$negative" -ge 1 ] && [ "$FAILED" -eq "$g2fail" ]; then
    pass "rule $rule: $negative negative / refuted rows not reported"
  fi
  if [ "$reported" -ge "$audit" ] && [ "$audit" -ge 1 ]; then pass "rule $rule: lint $reported >= audit rows $audit"
  else fail "rule $rule: lint $reported < audit rows $audit (or no audit row)"; fi

  # (h) planted control
  cp "$T/meta/$rule.bad" "$T/tree/research/zz-planted.md"
  if python3 "$LINT" --root "$T/tree" --rules "$RULES" --only "$rule" --json "$T/plant.json" > /dev/null 2>&1; then
    planted=$(count_of "$T/plant.json" "$rule" matched)
    if [ "$planted" -ge $((matched+1)) ]; then pass "rule $rule: planted bad sample raises matched $matched -> $planted"
    else fail "rule $rule: planted bad sample does not raise matched ($matched -> $planted)"; fi
  else fail "rule $rule: lint with the planted sample exits non-zero"; fi
  rm -f "$T/tree/research/zz-planted.md"
done < "$T/meta/ids"

if [ ! -s "$T/known" ]; then fail "known-positives fixture $KNOWN is empty or missing"; fi
if [ "$FAILED" -eq 0 ]; then echo "research-lint fixture-commit proof: PASS"; exit 0; fi
echo "research-lint fixture-commit proof: $FAILED FAIL"; exit 1
