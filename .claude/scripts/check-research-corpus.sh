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
# ==============================================================================

set -euo pipefail

GREEN='\033[0;32m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
NC='\033[0m'

REPO_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TAG="[check-research-corpus]"

VALIDATOR=".claude/hooks/validators/validate-research-frontmatter.py"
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
# Final report
# ------------------------------------------------------------------------------
if [ "$FAILURES" -ne 0 ]; then
    echo -e "${RED}${TAG} FAILED — $FAILURES check(s) did not pass.${NC}" >&2
    exit 1
fi

echo -e "${GREEN}${TAG} PASS — $DISK_COUNT research docs checked against a baseline of $BASE_COUNT.${NC}"
exit 0
