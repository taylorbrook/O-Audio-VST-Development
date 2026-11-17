#!/bin/bash
# ==============================================================================
# check-research-corpus.sh — research corpus gate (D-13, TOOL-09)
#
# Usage:
#   bash .claude/scripts/check-research-corpus.sh              # run every check
#   bash .claude/scripts/check-research-corpus.sh --self-test  # reserved (Plan 26-07)
#
# WHAT THIS GATE CLAIMS
#   CHECK 1 (validator baseline): every non-README research/**/*.md is run
#     through validate-research-frontmatter.py in one call, and the set of
#     failing docs EQUALS the frozen baseline in
#     .claude/scripts/fixtures/research-validator-baseline.txt. A new failure
#     fails the gate; so does a listed doc that now passes, a listed path that
#     is not on disk, a duplicate, or an unsorted list. The list can only shrink.
#   CHECK 2 (validator fixtures): the invalid fixture exits 2 with exactly its
#     three named errors, the valid fixture exits 0 silently, hook mode stays
#     silent for a path outside <root>/research/, and the shared path predicate
#     rejects .planning/research/ while accepting research/.
#   CHECK 3 (generator count): the generator runs on the real tree with its
#     output shown, exits 0, reports 'Documents indexed: N' with N EQUAL to
#     docs on disk minus baseline entries, and skips exactly the baseline docs.
#   CHECK 4 (skip-and-report): on a temp root holding the research tree plus
#     the invalid fixture, the generator exits 0, names the fixture on stderr,
#     still writes the index, and leaves the fixture out of it.
#   CHECK 5 (no-op regen): a second generator run one second later leaves the
#     index and the issues file byte-identical (no timestamp churn).
#
# WHAT THIS GATE DOES NOT CLAIM
#   * It says nothing about whether a doc's CONTENT is correct. Frontmatter
#     that validates can still describe code that no longer exists.
#   * The content lint (research-lint.py) arrives in Phase 27, in the marked
#     slot before the final report.
#
# NOTES
#   Targets bash 3.2 (the macOS system bash) — no bash-4 constructs.
#   Never calls git, so it also runs inside a plain temp copy of the tree.
#   Docs are counted from disk with find.
#   Scratch output lives under a mktemp -d directory removed on exit.
#   By design, CHECKs 3 and 5 run the generator on the real tree, which
#   rewrites the two tracked outputs .claude/resource-index.json and
#   .claude/frontmatter-issues.txt when the corpus changed. Nothing else in
#   the real tree is written.
# ==============================================================================

set -euo pipefail

GREEN='\033[0;32m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
NC='\033[0m'

REPO_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TAG="[check-research-corpus]"

VALIDATOR=".claude/hooks/validators/validate-research-frontmatter.py"
GENERATOR=".claude/scripts/generate-resource-index.py"
FIXTURES=".claude/scripts/fixtures/research"
INDEX="$REPO_ROOT/.claude/resource-index.json"
ISSUES="$REPO_ROOT/.claude/frontmatter-issues.txt"
BASELINE="$REPO_ROOT/.claude/scripts/fixtures/research-validator-baseline.txt"

die() {
    echo -e "${RED}${TAG} $*${NC}" >&2
    exit 1
}

usage() {
    sed -n '3,7p' "$0" | sed 's/^# \{0,1\}//'
}

case "${1:-}" in
    "") ;;
    -h|--help) usage; exit 0 ;;
    --self-test)
        echo -e "${RED}${TAG} --self-test is not implemented yet (Plan 26-07).${NC}" >&2
        exit 1 ;;
    *) usage >&2; die "unknown argument: $1" ;;
esac

command -v python3 >/dev/null 2>&1 || die "python3 not found on PATH."
[ -d "$REPO_ROOT/research" ] || die "research directory not found: $REPO_ROOT/research"
[ -f "$REPO_ROOT/$VALIDATOR" ] || die "validator not found: $VALIDATOR"
[ -f "$REPO_ROOT/$GENERATOR" ] || die "generator not found: $GENERATOR"
[ -f "$REPO_ROOT/$FIXTURES/invalid-multi.md" ] || die "fixture not found: $FIXTURES/invalid-multi.md"
[ -f "$REPO_ROOT/$FIXTURES/valid-reference.md" ] || die "fixture not found: $FIXTURES/valid-reference.md"
[ -f "$BASELINE" ] || die "baseline not found: .claude/scripts/fixtures/research-validator-baseline.txt"

WORK="$(mktemp -d)"
cleanup() {
    rm -rf "$WORK"
}
trap cleanup EXIT

FAILURES=0
fail_check() {
    echo -e "${RED}${TAG} $*${NC}" >&2
    FAILURES=$((FAILURES + 1))
}

# Print a list file indented, or "(none)" when it is empty.
indent_list() {
    if [ -s "$1" ]; then
        sed 's/^/    /' "$1"
    else
        echo "    (none)"
    fi
}

# ------------------------------------------------------------------------------
# CHECK 1 (validator baseline)
# ------------------------------------------------------------------------------
# Repo-relative doc list, counted from disk.
(cd "$REPO_ROOT" && find research -name '*.md' ! -name README.md) | LC_ALL=C sort > "$WORK/disk.txt"
DISK_COUNT="$(wc -l < "$WORK/disk.txt" | tr -d '[:space:]')"

# Baseline: comments and blank lines dropped, CR stripped (Windows checkouts).
tr -d '\r' < "$BASELINE" | { grep -v '^[[:space:]]*#' || true; } | sed '/^[[:space:]]*$/d' > "$WORK/base.txt"
LC_ALL=C sort -u "$WORK/base.txt" > "$WORK/base.sorted.txt"
BASE_COUNT="$(wc -l < "$WORK/base.sorted.txt" | tr -d '[:space:]')"

# One validator call over every doc. Exit 2 = some doc failed, which is the
# normal state while the baseline is non-empty; anything else but 0 is a crash.
: > "$WORK/val.err"
VAL_RC=0
if [ "$DISK_COUNT" -gt 0 ]; then
    DOC_ARGS=()
    while IFS= read -r p; do
        [ -n "$p" ] && DOC_ARGS+=("$p")
    done < "$WORK/disk.txt"
    (cd "$REPO_ROOT" && python3 "$VALIDATOR" "${DOC_ARGS[@]}" < /dev/null > "$WORK/val.out" 2> "$WORK/val.err") || VAL_RC=$?
fi

sed -n 's/^FRONTMATTER ERROR \[\([^]]*\)\].*/\1/p' "$WORK/val.err" | LC_ALL=C sort -u > "$WORK/failing.txt"

if [ "$VAL_RC" -ne 0 ] && [ "$VAL_RC" -ne 2 ]; then
    fail_check "CHECK 1 (validator baseline): validator exited $VAL_RC (expected 0 or 2). Its stderr:
$(sed 's/^/    /' "$WORK/val.err")"
fi
if [ "$VAL_RC" -eq 2 ] && [ ! -s "$WORK/failing.txt" ]; then
    fail_check "CHECK 1 (validator baseline): validator exited 2 but named no failing doc. Its stderr:
$(sed 's/^/    /' "$WORK/val.err")"
fi

# (a) Failing but not listed: new failures. Show the validator's reasons.
LC_ALL=C comm -23 "$WORK/failing.txt" "$WORK/base.sorted.txt" > "$WORK/new-failures.txt"
if [ -s "$WORK/new-failures.txt" ]; then
    sed 's/^/FRONTMATTER ERROR [/; s/$/]/' "$WORK/new-failures.txt" > "$WORK/new-failures.pat"
    fail_check "CHECK 1 (validator baseline): $(wc -l < "$WORK/new-failures.txt" | tr -d '[:space:]') doc(s) fail the validator but are not in the baseline.
  Fix the doc's frontmatter. Never add it to the baseline (the list only shrinks).
$(indent_list "$WORK/new-failures.txt")
  Validator output for these docs:
$(grep -F -f "$WORK/new-failures.pat" "$WORK/val.err" | sed 's/^/    /' || true)"
fi

# (b) Listed, on disk, but passing: the baseline must shrink.
LC_ALL=C comm -13 "$WORK/failing.txt" "$WORK/base.sorted.txt" | LC_ALL=C comm -12 - "$WORK/disk.txt" > "$WORK/listed-passing.txt"
if [ -s "$WORK/listed-passing.txt" ]; then
    fail_check "CHECK 1 (validator baseline): listed doc(s) now pass the validator. Remove them from
  .claude/scripts/fixtures/research-validator-baseline.txt:
$(indent_list "$WORK/listed-passing.txt")"
fi

# (c) Listed but not on disk.
LC_ALL=C comm -23 "$WORK/base.sorted.txt" "$WORK/disk.txt" > "$WORK/listed-missing.txt"
if [ -s "$WORK/listed-missing.txt" ]; then
    fail_check "CHECK 1 (validator baseline): listed path(s) are not on disk. Remove them from the baseline:
$(indent_list "$WORK/listed-missing.txt")"
fi

# (d) Duplicates, then order.
LC_ALL=C sort "$WORK/base.txt" | uniq -d > "$WORK/listed-dupes.txt"
if [ -s "$WORK/listed-dupes.txt" ]; then
    fail_check "CHECK 1 (validator baseline): path(s) listed more than once:
$(indent_list "$WORK/listed-dupes.txt")"
elif ! cmp -s "$WORK/base.txt" "$WORK/base.sorted.txt"; then
    fail_check "CHECK 1 (validator baseline): the baseline is not LC_ALL=C sorted. Expected order:
$(indent_list "$WORK/base.sorted.txt")"
fi

FAIL_COUNT="$(wc -l < "$WORK/failing.txt" | tr -d '[:space:]')"
echo -e "${YELLOW}${TAG} CHECK 1: $DISK_COUNT docs validated, $FAIL_COUNT failing, baseline $BASE_COUNT.${NC}"

# ------------------------------------------------------------------------------
# CHECK 2 (validator fixtures)
# ------------------------------------------------------------------------------
# Negative fixture: exit 2, exactly three errors, each one named.
FX_RC=0
(cd "$REPO_ROOT" && python3 "$VALIDATOR" "$FIXTURES/invalid-multi.md" < /dev/null > /dev/null 2> "$WORK/fx-invalid.err") || FX_RC=$?
FX_ERRORS="$(awk '/^FRONTMATTER ERROR \[/{n++} END{print n+0}' "$WORK/fx-invalid.err")"
if [ "$FX_RC" -ne 2 ]; then
    fail_check "CHECK 2 (validator fixtures): invalid-multi.md exited $FX_RC, expected 2."
fi
if [ "$FX_ERRORS" -ne 3 ]; then
    fail_check "CHECK 2 (validator fixtures): invalid-multi.md gave $FX_ERRORS FRONTMATTER ERROR line(s), expected exactly 3."
fi
for needle in "'not-a-domain'" "501 chars exceeds maxLength 500" "'zh-Hans'"; do
    if ! grep -qF -- "$needle" "$WORK/fx-invalid.err"; then
        fail_check "CHECK 2 (validator fixtures): invalid-multi.md stderr does not name: $needle"
    fi
done
if [ "$FX_RC" -ne 2 ] || [ "$FX_ERRORS" -ne 3 ]; then
    echo "  invalid-multi.md stderr:" >&2
    sed 's/^/    /' "$WORK/fx-invalid.err" >&2
fi

# Positive fixture: exit 0, nothing on stderr.
FX_RC=0
(cd "$REPO_ROOT" && python3 "$VALIDATOR" "$FIXTURES/valid-reference.md" < /dev/null > /dev/null 2> "$WORK/fx-valid.err") || FX_RC=$?
if [ "$FX_RC" -ne 0 ] || [ -s "$WORK/fx-valid.err" ]; then
    fail_check "CHECK 2 (validator fixtures): valid-reference.md exited $FX_RC (expected 0) or wrote stderr:
$(sed 's/^/    /' "$WORK/fx-valid.err")"
fi

# Hook mode (stdin JSON, no argv) must stay silent for a path outside
# <root>/research/, even though that file is invalid.
hook_payload() {
    python3 -c 'import json, sys; print(json.dumps({"tool_input": {"file_path": sys.argv[1]}}))' "$1"
}
FX_RC=0
hook_payload "$REPO_ROOT/$FIXTURES/invalid-multi.md" \
    | (cd "$REPO_ROOT" && python3 "$VALIDATOR" > /dev/null 2> "$WORK/fx-hook.err") || FX_RC=$?
if [ "$FX_RC" -ne 0 ] || [ -s "$WORK/fx-hook.err" ]; then
    fail_check "CHECK 2 (validator fixtures): hook mode on an out-of-root path exited $FX_RC (expected 0) or wrote stderr:
$(sed 's/^/    /' "$WORK/fx-hook.err")"
fi

# Control for the silence above: hook mode on an in-root failing doc must
# fire, or the silence proves nothing. Uses the first baseline doc on disk;
# skipped once the baseline is empty (Phase 33).
HOOK_CONTROL="$(LC_ALL=C comm -12 "$WORK/base.sorted.txt" "$WORK/disk.txt" | head -1)"
if [ -n "$HOOK_CONTROL" ]; then
    FX_RC=0
    hook_payload "$REPO_ROOT/$HOOK_CONTROL" \
        | (cd "$REPO_ROOT" && python3 "$VALIDATOR" > /dev/null 2> "$WORK/fx-hook-ctl.err") || FX_RC=$?
    if [ "$FX_RC" -ne 2 ] || ! grep -q '^FRONTMATTER ERROR \[' "$WORK/fx-hook-ctl.err"; then
        fail_check "CHECK 2 (validator fixtures): hook mode on in-root failing doc $HOOK_CONTROL exited $FX_RC (expected 2 with errors), so out-of-root silence is not evidence of scoping."
    fi
fi

# Shared path predicate: .planning/research/ is out, research/ is in.
if ! (cd "$REPO_ROOT" && python3 - "$REPO_ROOT" <<'PY'
import sys
sys.path.insert(0, ".claude/scripts")
import research_frontmatter as rf
root = sys.argv[1]
planning = rf.is_research_doc_path(root + "/.planning/research/x.md")
corpus = rf.is_research_doc_path(root + "/research/x.md")
print(f"  is_research_doc_path: .planning/research/x.md={planning} research/x.md={corpus}")
sys.exit(0 if (planning is False and corpus is True) else 1)
PY
) > "$WORK/fx-pred.out" 2>&1; then
    fail_check "CHECK 2 (validator fixtures): is_research_doc_path must be False for .planning/research/x.md and True for research/x.md:
$(sed 's/^/    /' "$WORK/fx-pred.out")"
fi

echo -e "${YELLOW}${TAG} CHECK 2: validator fixtures, hook scope and path predicate checked.${NC}"

# ------------------------------------------------------------------------------
# CHECK 3 (generator count)
# ------------------------------------------------------------------------------
# Real tree, output shown: stdout to stdout, stderr to stderr.
GEN_RC=0
(cd "$REPO_ROOT" && python3 "$GENERATOR" < /dev/null > "$WORK/gen.out" 2> "$WORK/gen.err") || GEN_RC=$?
cat "$WORK/gen.out"
cat "$WORK/gen.err" >&2

# Snapshot the two tracked outputs now, before CHECK 4, so CHECK 5 also
# catches a temp-root run that leaked into the real tree.
snapshot_outputs() {
    local f
    for f in "$INDEX" "$ISSUES"; do
        if [ -f "$f" ]; then
            shasum -a 256 "$f"
        else
            echo "absent  $f"
        fi
    done
}
snapshot_outputs > "$WORK/outputs.before"

if [ "$GEN_RC" -ne 0 ]; then
    fail_check "CHECK 3 (generator count): generator exited $GEN_RC, expected 0 (its stderr is shown above)."
fi

EXPECTED_INDEXED=$((DISK_COUNT - BASE_COUNT))
INDEXED_LINE="$(grep 'Documents indexed:' "$WORK/gen.out" | head -1 || true)"
INDEXED="$(printf '%s\n' "$INDEXED_LINE" | sed -n 's/^[[:space:]]*Documents indexed: \([0-9][0-9]*\)[[:space:]]*$/\1/p')"
if [ -z "$INDEXED_LINE" ]; then
    fail_check "CHECK 3 (generator count): generator printed no 'Documents indexed: N' line."
elif [ -z "$INDEXED" ]; then
    fail_check "CHECK 3 (generator count): 'Documents indexed:' value is not an integer: $INDEXED_LINE"
elif [ "$INDEXED" -ne "$EXPECTED_INDEXED" ]; then
    fail_check "CHECK 3 (generator count): $INDEXED docs indexed, expected exactly $EXPECTED_INDEXED ($DISK_COUNT on disk - $BASE_COUNT baseline)."
fi

# Skipped set must equal the baseline (on-disk entries; missing ones are CHECK 1's).
sed -n 's/^Warning: skipped \(research\/[^:]*\): .*/\1/p' "$WORK/gen.err" | LC_ALL=C sort -u > "$WORK/gen-skipped.txt"
LC_ALL=C comm -12 "$WORK/base.sorted.txt" "$WORK/disk.txt" > "$WORK/base.ondisk.txt"
LC_ALL=C comm -23 "$WORK/gen-skipped.txt" "$WORK/base.ondisk.txt" > "$WORK/skipped-unlisted.txt"
LC_ALL=C comm -13 "$WORK/gen-skipped.txt" "$WORK/base.ondisk.txt" > "$WORK/listed-not-skipped.txt"
if [ -s "$WORK/skipped-unlisted.txt" ]; then
    fail_check "CHECK 3 (generator count): generator skipped doc(s) not in the baseline:
$(indent_list "$WORK/skipped-unlisted.txt")"
fi
if [ -s "$WORK/listed-not-skipped.txt" ]; then
    fail_check "CHECK 3 (generator count): baseline doc(s) with no 'Warning: skipped' line (indexed although listed as failing):
$(indent_list "$WORK/listed-not-skipped.txt")"
fi

echo -e "${YELLOW}${TAG} CHECK 3: ${INDEXED:-?} indexed, expected $EXPECTED_INDEXED.${NC}"

# ------------------------------------------------------------------------------
# CHECK 4 (skip-and-report)
# ------------------------------------------------------------------------------
T="$WORK/skiproot"
mkdir -p "$T"
cp -R "$REPO_ROOT/research" "$T/research"
cp "$REPO_ROOT/$FIXTURES/invalid-multi.md" "$T/research/invalid-multi.md"

SKIP_RC=0
(cd "$REPO_ROOT" && python3 "$GENERATOR" --root "$T" < /dev/null > "$WORK/skip.out" 2> "$WORK/skip.err") || SKIP_RC=$?
if [ "$SKIP_RC" -ne 0 ]; then
    fail_check "CHECK 4 (skip-and-report): generator --root exited $SKIP_RC, expected 0. Its stderr:
$(sed 's/^/    /' "$WORK/skip.err")"
fi
if ! grep -q '^Warning: skipped research/invalid-multi\.md: ' "$WORK/skip.err"; then
    fail_check "CHECK 4 (skip-and-report): generator stderr does not name research/invalid-multi.md."
fi
if [ ! -f "$T/.claude/resource-index.json" ]; then
    fail_check "CHECK 4 (skip-and-report): no index written at <temp root>/.claude/resource-index.json."
elif ! python3 - "$T/.claude/resource-index.json" "$EXPECTED_INDEXED" > "$WORK/skip-index.out" 2>&1 <<'PY'
import json, sys
with open(sys.argv[1], encoding="utf-8") as f:
    docs = json.load(f)["documents"]
paths = [d.get("path") for d in docs]
expected = int(sys.argv[2])
problems = []
if "research/invalid-multi.md" in paths:
    problems.append("index contains research/invalid-multi.md")
if len(docs) != expected:
    problems.append(f"index holds {len(docs)} docs, expected {expected}")
for p in problems:
    print(p)
sys.exit(1 if problems else 0)
PY
then
    fail_check "CHECK 4 (skip-and-report): temp-root index is wrong:
$(sed 's/^/    /' "$WORK/skip-index.out")"
fi

echo -e "${YELLOW}${TAG} CHECK 4: invalid fixture skipped and reported on a temp root.${NC}"

# ------------------------------------------------------------------------------
# CHECK 5 (no-op regen)
# ------------------------------------------------------------------------------
# The 1 s gap makes a `generated` timestamp churn visible.
sleep 1
REGEN_RC=0
(cd "$REPO_ROOT" && python3 "$GENERATOR" < /dev/null > /dev/null 2>&1) || REGEN_RC=$?
snapshot_outputs > "$WORK/outputs.after"
if [ "$REGEN_RC" -ne 0 ]; then
    fail_check "CHECK 5 (no-op regen): second generator run exited $REGEN_RC, expected 0."
fi
if ! cmp -s "$WORK/outputs.before" "$WORK/outputs.after"; then
    fail_check "CHECK 5 (no-op regen): index or issues file changed on a no-op regeneration:
$(diff "$WORK/outputs.before" "$WORK/outputs.after" | sed 's/^/    /' || true)"
fi

echo -e "${YELLOW}${TAG} CHECK 5: no-op regeneration compared byte for byte.${NC}"

# --- PHASE 27 LINT SLOT (report mode) ---
# Phase 27 appends `python3 .claude/scripts/research-lint.py --report` here.

# ------------------------------------------------------------------------------
# Final report
# ------------------------------------------------------------------------------
if [ "$FAILURES" -ne 0 ]; then
    echo -e "${RED}${TAG} FAILED — $FAILURES check(s) did not pass.${NC}" >&2
    exit 1
fi

echo -e "${GREEN}${TAG} PASS — $DISK_COUNT research docs, baseline $BASE_COUNT, $INDEXED indexed.${NC}"
exit 0
