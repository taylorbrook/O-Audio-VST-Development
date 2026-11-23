#!/bin/bash
# ==============================================================================
# check-research-corpus.sh — research corpus gate (D-13, TOOL-09)
#
# Usage:
#   bash .claude/scripts/check-research-corpus.sh              # run CHECKs 1-16 (~7 s)
#   bash .claude/scripts/check-research-corpus.sh --self-test  # prove each CHECK can fail (~5 min)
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
#     rejects .planning/research/ while accepting research/. The impossible-date
#     fixture (created: 2026-02-30) exits 2 with one 'invalid YAML value:
#     ValueError' error on its own, a CLI call with it first still reports
#     invalid-multi.md's three errors after it (4 in total), and hook mode on an
#     in-root copy (temp root) exits 2 with the same named error. A copy of
#     the valid fixture with its status: line removed (built under the scratch
#     directory) exits 2 with exactly one FRONTMATTER ERROR line, naming
#     status: the schema requires status (33-16, D-09).
#   CHECK 3 (generator count): the generator runs on the real tree with its
#     output shown, exits 0, reports 'Documents indexed: N' with N EQUAL to
#     docs on disk minus baseline entries, and skips exactly the baseline docs.
#   CHECK 4 (skip-and-report): on a temp root holding the research tree plus
#     the invalid fixture and the impossible-date fixture, the generator exits
#     0, names both on stderr (the date one as 'invalid YAML value: ValueError'),
#     still writes the index, and leaves both out of it. A probe that makes the
#     parser raise RuntimeError proves read_entry() turns any per-doc exception
#     into an 'unexpected error: RuntimeError' skip. On a temp hook root the
#     regen hook exits 0 for the impossible-date doc (index documents []),
#     exits 2 with 'generator exited 1' and 'may be stale' once the schema is
#     removed, and stays silent with exit 0 for an out-of-root path. On a
#     separate temp hook root holding a one-document index, PyYAML shadowed
#     through PYTHONPATH and then a keywords pattern that is not a valid regex
#     each make the generator exit 1 with its pre-flight error ('PyYAML is
#     required' / 'Cannot use schema at') and the regen hook exit 2 with 'may
#     be stale', and leave that index byte-identical. A probe that makes every
#     doc with frontmatter raise proves generate_manifest() exits 1 and writes
#     neither output when nothing is indexed and a doc failed with 'unexpected
#     error:', and still writes a one-doc index when one doc survives.
#   CHECK 5 (no-op regen): a second generator run one second later leaves the
#     index and the issues file byte-identical (no timestamp churn).
#   CHECK 6 (discovery smoke): inject-context.py --stage 2 --agent dsp-agent
#     --plugin O-ParametricEQ exits 0, prints <research_context> with a
#     MUST-READ tier, and puts no 'failed' text (any case) on stderr (D-12).
#     discover-resources.py --stage 2 --role dsp exits 0 with a non-empty
#     JSON list.
#   CHECK 7 (status exclusion): all 20 stage (0-4) x role (dsp, ui, build,
#     research) queries at --threshold 0 return no needs-fix or superseded
#     doc, and each returns exactly indexed minus excluded results. The
#     exclusion set is spelled out in this script, not imported.
#   CHECK 8 (determinism): the CHECK 6 injection query and a plugin
#     discovery query each run twice and must print byte-identical output.
#   CHECK 9 (ranking + tags): on a temp root indexed from the five rank-*.md
#     fixtures, discovery (--manifest) orders rank-b-plugin-tagged,
#     rank-a-untagged, rank-0-snapshot; injection (--root) shows
#     [SNAPSHOT 2026-03], puts fixture B before fixture A, and never mentions
#     fixture C (needs-fix) or fixture D (superseded).
#   CHECK 10 (freshness confinement): verify-freshness.py stamps three temp
#     docs under the scratch directory (never research/). F1's empty
#     'last_verified:' becomes 'last_verified: <today>' and its juce_version
#     line 'juce_version: "<pin>"' with the line count and body unchanged; F2,
#     whose keys sit only in a body YAML fence, stays byte-identical and
#     parse_last_verified() reads nothing from it; F3's frontmatter is stamped
#     and its body fence left alone (review CR-02).
#   CHECK 11 (contract README): research/README.md exists with an H1 on line
#     1 and no README.md is in the index. The generator on a temp root holding
#     README.md and valid-reference.md exits 0, indexes 1 doc and never names
#     README.md on stderr (skipped before it is read). The README's reserved
#     hub-anchor table, as (anchor, hub file) pairs, equals research-lint.py
#     --list-anchors (D-41, 27-REVIEW IN-06: a row naming the wrong hub file
#     fails) and its lint-rules table (id, severity) equals --list-rules, as
#     sets with no duplicate id (TOOL-08, SC1).
#   CHECK 12 (lint report): research-lint.py --self-test exits 0, and the lint
#     run on the corpus in report mode exits 0, lints exactly the CHECK 1 disk
#     count, reads the JUCE pin in .github/juce-version.txt and resolves every
#     dependency pin ('Pins unresolved: 0'). Its summary block is printed.
#     Finding counts never fail this check: report mode stays warn-only, and
#     strict enforcement (LINT-04) is CHECK 15's job.
#     The lint fixtures, all with --today 2026-11-17 and the memory stub dir
#     .claude/scripts/fixtures/lint-memory: lint-suppression.md equals its
#     .expected file; cite-bad.md gives exactly one repo-path-missing,
#     memory-slug-missing and dep-version-mismatch, and with an absent memory
#     dir exactly the two non-memory findings with empty stderr; cite-clean.md
#     gives none; stale-juce.md, stale-age.md and stale-never.md give exactly
#     one juce-version-stale, age-stale and never-verified. A temp doc stamped
#     today with the pin, linted on the system date, gives no staleness
#     finding. Every fixture run exits 0.
#   CHECK 13 (hub anchors): every anchor research-lint.py --list-anchors
#     prints appears exactly once across the non-README research docs, only
#     in its own hub file, as a line matching the registry forms.anchor
#     pattern outside a code fence (the lint's fence rule, scanned from the
#     line after the frontmatter as the lint does), with a heading
#     (## to ######) as the very next line; and no anchor-form line in
#     research/ is unregistered (D-40). The registry loader already rejects a
#     rule whose hub anchor is not reserved, so this proves every lint rule
#     points at an existing hub anchor (SC1).
#   CHECK 14 (promoted_from resolves): every non-README research/**/*.md whose
#     frontmatter (yaml.safe_load) carries promoted_from holds a '<path>@<sha>'
#     value, and 'git cat-file -e <sha>:<path>' succeeds for it against the
#     repository's git dir (30 D-06). Three fixtures keep the check from being
#     vacuous: promoted-resolves.md must resolve; promoted-missing.md (path
#     absent at the sha) and promoted-sha-absent.md (path on disk and at HEAD,
#     absent at the named sha, so a resolve that ignores the sha is caught)
#     must be reported. No git dir resolvable = fail.
#   CHECK 15 (strict lint): research-touched-docs.py lists every non-README
#     research/**/*.md whose 'git hash-object --no-filters' blob differs from,
#     or is absent in, 'git ls-tree -r $LINT_BASELINE -- research/' (8f348be1,
#     the v1.6 milestone start; committed and uncommitted edits alike), in
#     LC_ALL=C order, against the git dir CHECK 14 resolves (none = fail). The
#     helper must exit 0, and research-lint.py --strict on that set must exit 0
#     (33 D-07, D-08(a), LINT-04). An empty set is reported as '0 touched docs'
#     and the lint is not called (zero paths would lint the whole corpus). In
#     every case research-lint.py --strict on fixtures/research/strict-fail.md
#     must exit 2, or the check is vacuous.
#   CHECK 16 (coverage audit): generate-coverage-audit.py --root <repo>
#     --check exits 0 (33 D-13, PD-8, LINT-05, STAT-04): every generated fence
#     of research/coverage-audit.md equals a fresh render (date masked), and
#     every PLUGINS.md '## Plugin Registry' plugin is named in at least one
#     research doc's plugins: list. Exit 1 (fenced drift or an unmapped
#     plugin) and exit 2 (config: no PLUGINS.md, no registry rows, a missing
#     or misordered fence, an unreadable schema) both fail. --check is
#     read-only.
#
# SELF-TEST (--self-test)
#   Proves every CHECK above can go red (Pitfall 5: a gate that cannot fail
#   reads the same as a clean corpus). For each case it copies the inputs this
#   script reads into a fresh tree under its own mktemp directory, applies one
#   single-point mutation there, and runs this script's default mode on the
#   copy. S0 is the unmutated positive control and must exit 0, or the run is
#   SELF-TEST INVALID. S1-S41 must each exit non-zero AND print their CHECK
#   label on stderr. A mutation token must match exactly once in its copy, or
#   the case reports MUTATION NOT APPLIED and the self-test fails. Every write
#   target must resolve under the self-test root, or the run aborts. The real
#   tree is never mutated. Exit 0 only if S0 passes and every S<n> is caught.
#   Report lines: 'S<n> <CHECK label>: caught' / 'NOT CAUGHT' /
#   'MUTATION NOT APPLIED'.
#   RULE: a new CHECK (Phase 27's lint included) must add a self-test case
#   that turns it red, and a changed mutation token must be updated here.
#
# WHAT THIS GATE DOES NOT CLAIM
#   * It says nothing about whether a doc's CONTENT is correct. Frontmatter
#     that validates can still describe code that no longer exists.
#   * Report-mode lint findings never fail the gate; only CHECK 15's strict
#     failures do, and only for docs touched since the baseline. Freshness
#     findings (never-verified, juce-version-stale, age-stale) are non-strict.
#   * That the PostToolUse strict hook (.claude/hooks/research-lint-strict.py)
#     ran on a given write; the gate checks the files, not the session.
#
# NOTES
#   Targets bash 3.2 (the macOS system bash) — no bash-4 constructs.
#   CHECKs 14 and 15 are the only git calls, read-only (rev-parse, cat-file
#   -e, ls-tree, hash-object without -w) against the real repository's git
#   dir; the self-test exports RESEARCH_CORPUS_GIT_DIR so both also run inside
#   a plain temp copy. It also exports RESEARCH_CORPUS_LINT_ROOT (the real
#   repository root), which CHECK 15 passes as the lint's --root: the copy
#   holds only the gate's inputs, so the repo paths the docs cite (plugins/,
#   modules/, ...) resolve against the real tree. The docs linted, the lint
#   engine and its rules are still the copy's.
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
REGEN_HOOK=".claude/hooks/regenerate-manifest.py"
STRICT_HOOK=".claude/hooks/research-lint-strict.py"
FRESHNESS=".claude/scripts/verify-freshness.py"
FIXTURES=".claude/scripts/fixtures/research"
LINT=".claude/scripts/research-lint.py"
LINT_RULES=".claude/scripts/research-lint-rules.yaml"
LINT_MEMORY=".claude/scripts/fixtures/lint-memory"
TOUCHED=".claude/scripts/research-touched-docs.py"
COVERAGE=".claude/scripts/generate-coverage-audit.py"
LINT_BASELINE=8f348be1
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

MODE=check
case "${1:-}" in
    "") ;;
    -h|--help) usage; exit 0 ;;
    --self-test) MODE=selftest ;;
    *) usage >&2; die "unknown argument: $1" ;;
esac

command -v python3 >/dev/null 2>&1 || die "python3 not found on PATH."
[ -d "$REPO_ROOT/research" ] || die "research directory not found: $REPO_ROOT/research"
[ -f "$REPO_ROOT/$VALIDATOR" ] || die "validator not found: $VALIDATOR"
[ -f "$REPO_ROOT/$GENERATOR" ] || die "generator not found: $GENERATOR"
[ -f "$REPO_ROOT/$REGEN_HOOK" ] || die "regen hook not found: $REGEN_HOOK"
[ -f "$REPO_ROOT/$STRICT_HOOK" ] || die "strict lint hook not found: $STRICT_HOOK"
[ -f "$REPO_ROOT/$FRESHNESS" ] || die "verify-freshness not found: $FRESHNESS"
[ -f "$REPO_ROOT/.github/juce-version.txt" ] || die "JUCE pin not found: .github/juce-version.txt"
[ -f "$REPO_ROOT/$FIXTURES/invalid-multi.md" ] || die "fixture not found: $FIXTURES/invalid-multi.md"
[ -f "$REPO_ROOT/$FIXTURES/invalid-date.md" ] || die "fixture not found: $FIXTURES/invalid-date.md"
[ -f "$REPO_ROOT/$FIXTURES/valid-reference.md" ] || die "fixture not found: $FIXTURES/valid-reference.md"
[ -f "$REPO_ROOT/$FIXTURES/promoted-resolves.md" ] || die "fixture not found: $FIXTURES/promoted-resolves.md"
[ -f "$REPO_ROOT/$FIXTURES/promoted-missing.md" ] || die "fixture not found: $FIXTURES/promoted-missing.md"
[ -f "$REPO_ROOT/$FIXTURES/promoted-sha-absent.md" ] || die "fixture not found: $FIXTURES/promoted-sha-absent.md"
[ -f "$BASELINE" ] || die "baseline not found: .claude/scripts/fixtures/research-validator-baseline.txt"
[ -f "$REPO_ROOT/$LINT" ] || die "research-lint not found: $LINT"
[ -f "$REPO_ROOT/$LINT_RULES" ] || die "lint registry not found: $LINT_RULES"
[ -d "$REPO_ROOT/$LINT_MEMORY" ] || die "lint memory stub dir not found: $LINT_MEMORY"
[ -f "$REPO_ROOT/$TOUCHED" ] || die "touched-set helper not found: $TOUCHED"
[ -f "$REPO_ROOT/$FIXTURES/strict-fail.md" ] || die "fixture not found: $FIXTURES/strict-fail.md"
[ -f "$REPO_ROOT/$COVERAGE" ] || die "coverage audit generator not found: $COVERAGE"
[ -f "$REPO_ROOT/PLUGINS.md" ] || die "plugin registry not found: PLUGINS.md"

WORK="$(mktemp -d)"
ST_ROOT=""
cleanup() {
    rm -rf "$WORK"
    if [ -n "$ST_ROOT" ]; then
        rm -rf "$ST_ROOT"
    fi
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
# --self-test: negative controls for CHECKs 1-16
# ------------------------------------------------------------------------------
# Abort unless the write target $1 resolves (physically) under $ST_ROOT.
st_guard() {
    local target="$1" dir
    dir="$(cd "$(dirname "$target")" 2>/dev/null && pwd -P)" \
        || die "self-test: cannot resolve the directory of $target"
    case "$dir/" in
        "$ST_ROOT"/*) ;;
        *) die "self-test: refusing to write outside the self-test root ($ST_ROOT): $target" ;;
    esac
}

# Copy every input this script reads into DEST (relative paths preserved).
build_tree() {
    local dest="$1" f
    st_guard "$dest"
    mkdir -p "$dest/.claude/scripts" "$dest/.claude/hooks/validators" "$dest/troubleshooting/patterns" "$dest/.github" || return 1
    for f in research_frontmatter.py generate-resource-index.py discover-resources.py inject-context.py check-research-corpus.sh verify-freshness.py research-lint.py research-lint-rules.yaml research-touched-docs.py generate-coverage-audit.py; do
        cp "$REPO_ROOT/.claude/scripts/$f" "$dest/.claude/scripts/$f" || return 1
    done
    # The lint reads each dependency pin (registry pins[].file) from the tree;
    # copy those files too, or the copy reports 'Pins unresolved' and S0 fails.
    local pin_list="$dest.pins" pf
    st_guard "$pin_list"
    python3 - "$dest/$LINT_RULES" > "$pin_list" <<'PY' || return 1
import sys, yaml
with open(sys.argv[1], encoding="utf-8") as f:
    data = yaml.safe_load(f)
for pin in data.get("pins") or []:
    print(pin["file"])
PY
    while IFS= read -r pf; do
        [ -n "$pf" ] || continue
        case "$pf" in
            /*|*..*) echo "    refusing pin path $pf" >&2; return 1 ;;
        esac
        mkdir -p "$dest/$(dirname "$pf")" || return 1
        st_guard "$dest/$pf"
        cp "$REPO_ROOT/$pf" "$dest/$pf" || return 1
    done < "$pin_list"
    rm -f "$pin_list"
    cp "$REPO_ROOT/.github/juce-version.txt" "$dest/.github/juce-version.txt" || return 1
    cp "$REPO_ROOT/PLUGINS.md" "$dest/PLUGINS.md" || return 1
    cp -R "$REPO_ROOT/.claude/scripts/fixtures" "$dest/.claude/scripts/fixtures" || return 1
    cp "$REPO_ROOT/$VALIDATOR" "$dest/$VALIDATOR" || return 1
    cp "$REPO_ROOT/$REGEN_HOOK" "$dest/$REGEN_HOOK" || return 1
    cp "$REPO_ROOT/$STRICT_HOOK" "$dest/$STRICT_HOOK" || return 1
    for f in resource-index.schema.json resource-index.json frontmatter-issues.txt; do
        if [ -f "$REPO_ROOT/.claude/$f" ]; then
            cp "$REPO_ROOT/.claude/$f" "$dest/.claude/$f" || return 1
        fi
    done
    cp -R "$REPO_ROOT/research" "$dest/research" || return 1
    for f in 1 2 3; do
        cp "$REPO_ROOT/troubleshooting/patterns/stage-$f-patterns.md" "$dest/troubleshooting/patterns/" || return 1
    done
}

# Replace MUT_OLD with MUT_NEW (env vars, so tokens need no shell quoting) in
# FILE. The token must occur exactly once; bytes are otherwise preserved.
mutate() {
    local file="$1"
    st_guard "$file"
    if [ -L "$file" ]; then
        die "self-test: refusing to mutate a symlink: $file"
    fi
    if [ ! -f "$file" ]; then
        echo "    target not found: $file" >&2
        return 1
    fi
    MUT_OLD="${MUT_OLD:-}" MUT_NEW="${MUT_NEW:-}" python3 - "$file" <<'PY'
import os, sys
path, old, new = sys.argv[1], os.environ["MUT_OLD"], os.environ["MUT_NEW"]
with open(path, encoding="utf-8", newline="") as f:
    text = f.read()
n = text.count(old) if old else 0
if n != 1:
    print(f"    token {old!r} occurs {n} time(s) in {path}, expected exactly 1", file=sys.stderr)
    sys.exit(1)
with open(path, "w", encoding="utf-8", newline="") as f:
    f.write(text.replace(old, new))
PY
}

# Apply case ID's single-point mutation to the tree T.
apply_mutation() {
    local id="$1" t="$2" b
    case "$id" in
        S1) # a new failing doc in research/
            st_guard "$t/research/selftest-invalid.md"
            cp "$t/$FIXTURES/invalid-multi.md" "$t/research/selftest-invalid.md" ;;
        S2) # a passing doc added to the baseline (first in LC_ALL=C order)
            b="$t/.claude/scripts/fixtures/research-validator-baseline.txt"
            st_guard "$b"
            python3 - "$t" "$b" <<'PY'
import os, sys
root, base = sys.argv[1], sys.argv[2]
with open(base, encoding="utf-8", newline="") as f:
    lines = f.read().replace("\r", "").split("\n")
head = [l for l in lines if not l.strip() or l.lstrip().startswith("#")]
entries = [l for l in lines if l.strip() and not l.lstrip().startswith("#")]
disk = []
for d, _, files in os.walk(os.path.join(root, "research")):
    for n in files:
        if n.endswith(".md") and n != "README.md":
            disk.append(os.path.relpath(os.path.join(d, n), root).replace(os.sep, "/"))
passing = sorted(set(disk) - set(entries), key=lambda s: s.encode("utf-8"))
if not passing:
    print("    no passing doc to add to the baseline", file=sys.stderr)
    sys.exit(1)
entries.append(passing[0])
entries.sort(key=lambda s: s.encode("utf-8"))
head = [l for l in head if l.strip()]
with open(base, "w", encoding="utf-8", newline="") as f:
    f.write("\n".join(head + entries) + "\n")
print(f"    added {passing[0]}")
PY
            ;;
        S3) MUT_OLD='EXIT_INVALID = 2' MUT_NEW='EXIT_INVALID = 0' \
                mutate "$t/$VALIDATOR" ;;
        S4) MUT_OLD='documents.append(entry)' MUT_NEW='pass' \
                mutate "$t/$GENERATOR" ;;
        S5) MUT_OLD='skipped.append((rel_path, reason))' MUT_NEW='sys.exit(3)' \
                mutate "$t/$GENERATOR" ;;
        S6) MUT_OLD='if index_unchanged(' MUT_NEW='if False and index_unchanged(' \
                mutate "$t/$GENERATOR" ;;
        S7) # optional field read without a default. The case plants its own
            # stimulus, a valid indexed doc without 'plugins', so it never depends
            # on how many corpus docs leave plugins: unset (29-REVIEW IN-05).
            st_guard "$t/research/selftest-no-plugins.md"
            cat > "$t/research/selftest-no-plugins.md" <<'MD'
---
title: "Self-test S7 stimulus: an indexed doc without plugins"
created: 2026-11-23
domain: tooling
type: reference
keywords:
  - corpus-check-fixture
  - self-test
  - no-plugins
summary: "Planted by check-research-corpus.sh --self-test case S7 in its temp copy only. Valid frontmatter, status current, no plugins field."
status: current
---

# Self-test S7 stimulus: an indexed doc without plugins

Planted only in the self-test copy.
MD
            MUT_OLD='for p in doc.get("plugins", [])}' MUT_NEW='for p in doc["plugins"]}' \
                mutate "$t/.claude/scripts/discover-resources.py" ;;
        S8) MUT_OLD='STATUS_EXCLUDE = frozenset({"needs-fix", "superseded"})' MUT_NEW='STATUS_EXCLUDE = frozenset()' \
                mutate "$t/.claude/scripts/discover-resources.py" ;;
        S9) MUT_OLD='results.sort(key=result_sort_key)' MUT_NEW='results.sort(key=result_sort_key); __import__("random").shuffle(results)' \
                mutate "$t/.claude/scripts/discover-resources.py" ;;
        S10) MUT_OLD='WEIGHT_PLUGIN = 0.3' MUT_NEW='WEIGHT_PLUGIN = 0.0' \
                mutate "$t/.claude/scripts/discover-resources.py" ;;
        S11) MUT_OLD='def status_tag(result):' MUT_NEW=$'def status_tag(result):\n    return ""' \
                mutate "$t/.claude/scripts/inject-context.py" ;;
        S12) MUT_OLD='except (ValueError, TypeError, RecursionError) as e:' MUT_NEW='except (TypeError, RecursionError) as e:' \
                mutate "$t/.claude/scripts/research_frontmatter.py" ;;
        S13) MUT_OLD='except Exception as e:' MUT_NEW='except ZeroDivisionError as e:' \
                mutate "$t/$GENERATOR" ;;
        S14) MUT_OLD='if proc.returncode != 0:' MUT_NEW='if False:' \
                mutate "$t/$REGEN_HOOK" ;;
        S15) MUT_OLD='return preflight(schema)' MUT_NEW='return schema' \
                mutate "$t/$GENERATOR" ;;
        S16) MUT_OLD='if not documents and unexpected:' MUT_NEW='if False:' \
                mutate "$t/$GENERATOR" ;;
        S17) MUT_OLD='validator = jsonschema.Draft202012Validator(root)' MUT_NEW='validator = jsonschema.Draft202012Validator(definition)' \
                mutate "$t/.claude/scripts/research_frontmatter.py" ;;
        S18) MUT_OLD='errors = research_frontmatter.entry_errors(PREFLIGHT_PROBE, schema)' MUT_NEW='errors = research_frontmatter.entry_errors({"path": "research/preflight.md"}, schema)' \
                mutate "$t/$GENERATOR" ;;
        S19) MUT_OLD='return research_frontmatter.FRONTMATTER_PATTERN.match(content)' MUT_NEW='return re.match(r"(.*)", content, re.DOTALL)' \
                mutate "$t/$FRESHNESS" ;;
        S20) MUT_OLD='if f.name != "README.md"' MUT_NEW='if True' \
                mutate "$t/$GENERATOR" ;;
        S21) MUT_OLD='| `host-au-cache` |' MUT_NEW='| `host-au-cache-renamed` |' \
                mutate "$t/research/README.md" ;;
        S22) MUT_OLD="      - 'getLatencySamples\(\)\s*(const\s*)?(noexcept\s*)?override'" MUT_NEW="      - 'zzzqqq-latency-override-broken'" \
                mutate "$t/$LINT_RULES" ;;
        S23) MUT_OLD='if valid and valid.group("reason").strip():' MUT_NEW='if valid:' \
                mutate "$t/$LINT" ;;
        S24) MUT_OLD='"""D-08 citations outside fences whose slug is not a memory file name."""' MUT_NEW=$'"""D-08 citations outside fences whose slug is not a memory file name."""\n    return []' \
                mutate "$t/$LINT" ;;
        S25) MUT_OLD='max_age_days: 180' MUT_NEW='max_age_days: 100000' \
                mutate "$t/$LINT_RULES" ;;
        S26) MUT_OLD='return lint_run(registry, active, root, args.paths, args.json_path, ctx)' MUT_NEW='return 1 + lint_run(registry, active, root, args.paths, args.json_path, ctx)' \
                mutate "$t/$LINT" ;;
        S27) MUT_OLD='| `lic-pwyw` | `agpl-licensing-dependencies.md` |' MUT_NEW='| `lic-pwyw` | `host-format-quirks.md` |' \
                mutate "$t/research/README.md" ;;
        S28) MUT_OLD='<a id="rt-smoothedvalue-reset-nan"></a>' MUT_NEW='<a id="rt-smoothedvalue-reset-nan-x"></a>' \
                mutate "$t/research/juce8-realtime-safety-traps.md" ;;
        S29) MUT_OLD='<a id="host-au-cache"></a>' MUT_NEW=$'<a id="host-au-cache"></a>\nThis line separates the anchor from its heading.' \
                mutate "$t/research/host-format-quirks.md" ;;
        S30) MUT_OLD='<a id="lic-pwyw"></a>' MUT_NEW=$'<a id="rt-latency-override"></a>\n### Duplicate anchor\n\n<a id="lic-pwyw"></a>' \
                mutate "$t/research/agpl-licensing-dependencies.md" ;;
        # S31/S32 (29 D-35): re-widening a caveat to its pre-fix form must turn
        # CHECK 12 red, because the 27-REVIEW WR-06 / WR-05 reproducers are bad
        # samples and --self-test fails a bad sample whose findings are all
        # caveat-downgraded. MUT_OLD is the exact narrowed caveat pattern line
        # (as tightened again by 33-15: end-anchored callout, negation guards).
        S31) MUT_OLD="      pattern: '^> \*\*Corrected \d{4}-\d{2}-\d{2}\*\* — .*\(\S*#rt-iir-default-ctor\)\.\s*\$|(?i:^\s*//(?:(?!\b(?:not|never|no)\b|n''t\b)[^.])*?\bseed\w*\s+(?:real\s+)?second-order\s+coefficients(?:(?!\b(?:not|never|no)\b|n''t\b)[^.])*?before\s+\`?prepare\s*\()'" MUT_NEW="      pattern: '(?i)before\s+prepare\s*\(|rt-iir-default-ctor'" \
                mutate "$t/$LINT_RULES" ;;
        S32) MUT_OLD="      pattern: '(?i)^(?:(?!\b(?:not|never|no)\b|n''t\b).)*?\b(?:(?:on|from|to)\s+the\s+message\s+thread|off\s+the\s+audio\s+thread)'" MUT_NEW="      pattern: '(?i)audio thread|allocat|message thread'" \
                mutate "$t/$LINT_RULES" ;;
        S33) # a corpus doc whose promoted_from does not resolve (30 D-06)
            st_guard "$t/research/selftest-promoted-missing.md"
            cp "$t/$FIXTURES/promoted-missing.md" "$t/research/selftest-promoted-missing.md" ;;
        S34) # the one cat-file call stubbed to succeed
            # MUT_OLD is split across two quoted words so this line does not
            # itself hold the token (mutate needs exactly one occurrence).
            MUT_OLD='rc = subprocess.run(["git", "--git-dir", gitdir, "cat-file", "-e", sha + ":" + path], '"stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode" MUT_NEW='rc = 0' \
                mutate "$t/.claude/scripts/check-research-corpus.sh" ;;
        S35) # status dropped from the schema's required list (33-16, D-09)
            MUT_OLD='"required": ["path", "title", "created", "domain", "type", "keywords", "status"],' MUT_NEW='"required": ["path", "title", "created", "domain", "type", "keywords"],' \
                mutate "$t/.claude/resource-index.schema.json" ;;
        S36) # strict mode that cannot fail (33-18, D-08(a)): the fixture control must catch it
            MUT_OLD='EXIT_STRICT = 2' MUT_NEW='EXIT_STRICT = 0' \
                mutate "$t/$LINT" ;;
        S37) # a strict failure in a touched doc: the strict-fail fixture planted in research/
            st_guard "$t/research/strict-fail.md"
            cp "$t/$FIXTURES/strict-fail.md" "$t/research/strict-fail.md" ;;
        S38) # a token inside a generated fence (plugin-matrix header) of the audit
            MUT_OLD='| Plugin | Docs (status) |' MUT_NEW='| Plugin | Docs |' \
                mutate "$t/research/coverage-audit.md" ;;
        S39) # a new PLUGINS.md registry row, first under the header separator: no doc covers it
            MUT_OLD=$'|-------------|--------|---------|------|--------------|\n' MUT_NEW=$'|-------------|--------|---------|------|--------------|\n| O-Zzz | \xf0\x9f\x93\xa6 Installed | 0.0.1 | Test | 2026-01-01 |\n' \
                mutate "$t/PLUGINS.md" ;;
        S40) # 28-REVIEW IN-06: a registered anchor once, above a heading, in the wrong hub file
            MUT_OLD=$'<a id="lic-pwyw"></a>\n### Pay-what-you-want context' MUT_NEW='### Pay-what-you-want context' \
                mutate "$t/research/agpl-licensing-dependencies.md" || return 1
            MUT_OLD='<a id="host-au-cache"></a>' MUT_NEW=$'<a id="lic-pwyw"></a>\n### Moved licensing anchor\n\n<a id="host-au-cache"></a>' \
                mutate "$t/research/host-format-quirks.md" ;;
        S41) # 28-REVIEW IN-06: an anchor and its heading inside a code fence (found 0 times)
            MUT_OLD=$'<a id="host-au-cache"></a>\n### The macOS AU cache and registrar keep serving the old plugin\n' \
                MUT_NEW=$'```text\n<a id="host-au-cache"></a>\n### The macOS AU cache and registrar keep serving the old plugin\n```\n' \
                mutate "$t/research/host-format-quirks.md" ;;
        *) echo "    unknown self-test case $id" >&2; return 1 ;;
    esac
}

ST_CAUGHT=0
ST_TOTAL=0
ST_BAD=0

# Build a fresh tree for case ID, mutate it (except S0), run the default mode
# on the copy, and record whether LABEL turned red.
run_case() {
    local id="$1" label="$2" t="$ST_ROOT/$1" rc=0
    # Every registered negative case counts toward the expected total.
    [ "$id" = "S0" ] || ST_TOTAL=$((ST_TOTAL + 1))
    if ! build_tree "$t"; then
        echo "$id $label: MUTATION NOT APPLIED (tree copy failed)"
        ST_BAD=$((ST_BAD + 1))
        return 0
    fi
    if [ "$id" != "S0" ] && ! apply_mutation "$id" "$t"; then
        echo "$id $label: MUTATION NOT APPLIED"
        ST_BAD=$((ST_BAD + 1))
        rm -rf "$t"
        return 0
    fi
    (cd "$t" && bash "$t/.claude/scripts/check-research-corpus.sh" < /dev/null > "$ST_ROOT/$id.out" 2> "$ST_ROOT/$id.err") || rc=$?
    rm -rf "$t"
    if [ "$id" = "S0" ]; then
        if [ "$rc" -eq 0 ]; then
            echo "S0 $label: pass"
        else
            echo "S0 $label: FAILED (exit $rc)"
            echo "SELF-TEST INVALID: positive control failed — the unmutated copy is not green, so every negative below would be vacuous. Its failure lines:"
            { grep 'CHECK [0-9][0-9]*' "$ST_ROOT/S0.err" || tail -20 "$ST_ROOT/S0.err"; } | sed 's/^/    /'
            return 1
        fi
        return 0
    fi
    if [ "$rc" -ne 0 ] && grep -qF "$label" "$ST_ROOT/$id.err"; then
        echo "$id $label: caught"
        ST_CAUGHT=$((ST_CAUGHT + 1))
    else
        echo "$id $label: NOT CAUGHT (exit $rc; labels printed: $(grep -o 'CHECK [0-9][0-9]* ([^)]*)' "$ST_ROOT/$id.err" | sort -u | tr '\n' ';' || true))"
        ST_BAD=$((ST_BAD + 1))
    fi
}

self_test() {
    local start=$SECONDS
    ST_ROOT="$(cd "$(mktemp -d)" && pwd -P)" || die "self-test: mktemp -d failed"
    [ -n "$ST_ROOT" ] && [ -d "$ST_ROOT" ] || die "self-test: no temp root"
    case "$ST_ROOT/" in
        "$REPO_ROOT"/*) die "self-test: temp root $ST_ROOT is inside the repo" ;;
    esac
    echo "${TAG} self-test root: $ST_ROOT (never $REPO_ROOT)"
    # CHECK 14 resolves objects against the real repository, not the copy.
    if [ -z "${RESEARCH_CORPUS_GIT_DIR:-}" ]; then
        RESEARCH_CORPUS_GIT_DIR="$(git -C "$REPO_ROOT" rev-parse --absolute-git-dir 2>/dev/null)" \
            || die "self-test: cannot resolve the git dir of $REPO_ROOT for CHECK 14"
        export RESEARCH_CORPUS_GIT_DIR
    fi
    # CHECK 15's strict run resolves cited repo paths against the real tree,
    # because the copy holds only this gate's inputs (see NOTES).
    if [ -z "${RESEARCH_CORPUS_LINT_ROOT:-}" ]; then
        RESEARCH_CORPUS_LINT_ROOT="$REPO_ROOT"
        export RESEARCH_CORPUS_LINT_ROOT
    fi

    run_case S0 "positive control" || return 1
    run_case S1 "CHECK 1 (validator baseline)"
    run_case S2 "CHECK 1 (validator baseline)"
    run_case S3 "CHECK 2 (validator fixtures)"
    run_case S4 "CHECK 3 (generator count)"
    run_case S5 "CHECK 4 (skip-and-report)"
    run_case S6 "CHECK 5 (no-op regen)"
    run_case S7 "CHECK 6 (discovery smoke)"
    run_case S8 "CHECK 7 (status exclusion)"
    run_case S9 "CHECK 8 (determinism)"
    run_case S10 "CHECK 9 (ranking + tags)"
    run_case S11 "CHECK 9 (ranking + tags)"
    run_case S12 "CHECK 2 (validator fixtures)"
    run_case S13 "CHECK 4 (skip-and-report)"
    run_case S14 "CHECK 4 (skip-and-report)"
    run_case S15 "CHECK 4 (skip-and-report)"
    run_case S16 "CHECK 4 (skip-and-report)"
    run_case S17 "CHECK 4 (skip-and-report)"
    run_case S18 "CHECK 4 (skip-and-report)"
    run_case S19 "CHECK 10 (freshness confinement)"
    run_case S20 "CHECK 11 (contract README)"
    run_case S21 "CHECK 11 (contract README)"
    run_case S22 "CHECK 12 (lint report)"
    run_case S23 "CHECK 12 (lint report)"
    run_case S24 "CHECK 12 (lint report)"
    run_case S25 "CHECK 12 (lint report)"
    run_case S26 "CHECK 12 (lint report)"
    run_case S27 "CHECK 11 (contract README)"
    run_case S28 "CHECK 13 (hub anchors)"
    run_case S29 "CHECK 13 (hub anchors)"
    run_case S30 "CHECK 13 (hub anchors)"
    run_case S31 "CHECK 12 (lint report)"
    run_case S32 "CHECK 12 (lint report)"
    run_case S33 "CHECK 14 (promoted_from resolves)"
    run_case S34 "CHECK 14 (promoted_from resolves)"
    run_case S35 "CHECK 2 (validator fixtures)"
    run_case S36 "CHECK 15 (strict lint)"
    run_case S37 "CHECK 15 (strict lint)"
    run_case S38 "CHECK 16 (coverage audit)"
    run_case S39 "CHECK 16 (coverage audit)"
    run_case S40 "CHECK 13 (hub anchors)"
    run_case S41 "CHECK 13 (hub anchors)"

    echo "${TAG} self-test: $ST_CAUGHT of $ST_TOTAL mutations caught, positive control passed, $((SECONDS - start)) s."
    if [ "$ST_BAD" -ne 0 ] || [ "$ST_CAUGHT" -ne "$ST_TOTAL" ]; then
        echo -e "${RED}${TAG} SELF-TEST FAILED — $ST_BAD case(s) not caught or not applied.${NC}" >&2
        return 1
    fi
    echo -e "${GREEN}${TAG} SELF-TEST PASS — every CHECK can fail.${NC}"
    return 0
}

if [ "$MODE" = "selftest" ]; then
    ST_RC=0
    self_test || ST_RC=$?
    exit "$ST_RC"
fi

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

# Build a minimal project root at DEST (always under $WORK) holding copies of
# the parser, generator, both hooks and the schema, plus the impossible-date
# fixture as DEST/research/invalid-date.md. The copied hooks and scripts take
# their project root from their own location, so they never touch the real tree.
build_hook_root() {
    local dest="$1" f
    mkdir -p "$dest/.claude/scripts" "$dest/.claude/hooks/validators" "$dest/research" || return 1
    for f in .claude/scripts/research_frontmatter.py "$GENERATOR" "$VALIDATOR" "$REGEN_HOOK" .claude/resource-index.schema.json; do
        cp "$REPO_ROOT/$f" "$dest/$f" || return 1
    done
    cp "$REPO_ROOT/$FIXTURES/invalid-date.md" "$dest/research/invalid-date.md" || return 1
}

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

# status is required (33-16, D-09): the valid fixture with its status: line
# removed must exit 2 with exactly one error, and that error names status.
FX_RC=0
grep -v '^status:' "$REPO_ROOT/$FIXTURES/valid-reference.md" > "$WORK/nostatus.md"
(cd "$REPO_ROOT" && python3 "$VALIDATOR" "$WORK/nostatus.md" < /dev/null > /dev/null 2> "$WORK/fx-nostatus.err") || FX_RC=$?
FX_ERRORS="$(awk '/^FRONTMATTER ERROR \[/{n++} END{print n+0}' "$WORK/fx-nostatus.err")"
if [ "$FX_RC" -ne 2 ] || [ "$FX_ERRORS" -ne 1 ] \
    || ! grep '^FRONTMATTER ERROR \[' "$WORK/fx-nostatus.err" | grep -qF 'status: missing required field'; then
    fail_check "CHECK 2 (validator fixtures): valid-reference.md without its status line exited $FX_RC with $FX_ERRORS FRONTMATTER ERROR line(s), expected exit 2 and exactly 1 line naming 'status: missing required field' (status is required). Its stderr:
$(sed 's/^/    /' "$WORK/fx-nostatus.err")"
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

# Impossible calendar date (created: 2026-02-30): PyYAML raises ValueError, which
# the shared parser must report, not crash on. Needle is the version-stable
# prefix, never Python's own message text.
# (a) CLI, the fixture alone: exit 2, exactly one error, named.
FX_RC=0
(cd "$REPO_ROOT" && python3 "$VALIDATOR" "$FIXTURES/invalid-date.md" < /dev/null > /dev/null 2> "$WORK/fx-date.err") || FX_RC=$?
FX_ERRORS="$(awk '/^FRONTMATTER ERROR \[/{n++} END{print n+0}' "$WORK/fx-date.err")"
if [ "$FX_RC" -ne 2 ] || [ "$FX_ERRORS" -ne 1 ] \
    || ! grep '^FRONTMATTER ERROR \[' "$WORK/fx-date.err" | grep -qF 'invalid YAML value: ValueError'; then
    fail_check "CHECK 2 (validator fixtures): invalid-date.md exited $FX_RC with $FX_ERRORS FRONTMATTER ERROR line(s), expected exit 2 and exactly 1 line naming 'invalid YAML value: ValueError'. Its stderr:
$(sed 's/^/    /' "$WORK/fx-date.err")"
fi

# (b) CLI, impossible date first, then invalid-multi.md: the run must go on
# past the date (1 + 3 errors), not stop at it.
FX_RC=0
(cd "$REPO_ROOT" && python3 "$VALIDATOR" "$FIXTURES/invalid-date.md" "$FIXTURES/invalid-multi.md" < /dev/null > /dev/null 2> "$WORK/fx-date-multi.err") || FX_RC=$?
FX_ERRORS="$(awk '/^FRONTMATTER ERROR \[/{n++} END{print n+0}' "$WORK/fx-date-multi.err")"
if [ "$FX_RC" -ne 2 ] || [ "$FX_ERRORS" -ne 4 ] \
    || ! grep -qF "[$FIXTURES/invalid-date.md]" "$WORK/fx-date-multi.err" \
    || ! grep -qF "[$FIXTURES/invalid-multi.md]" "$WORK/fx-date-multi.err"; then
    fail_check "CHECK 2 (validator fixtures): invalid-date.md + invalid-multi.md in one call exited $FX_RC with $FX_ERRORS FRONTMATTER ERROR line(s), expected exit 2 and 4 lines naming both files. Its stderr:
$(sed 's/^/    /' "$WORK/fx-date-multi.err")"
fi

# (c) Hook mode on an in-root copy (temp hook root): exit 2, named error.
if ! build_hook_root "$WORK/hookroot-val"; then
    fail_check "CHECK 2 (validator fixtures): could not build the temp hook root $WORK/hookroot-val."
else
    FX_RC=0
    hook_payload "$WORK/hookroot-val/research/invalid-date.md" \
        | python3 "$WORK/hookroot-val/$VALIDATOR" > /dev/null 2> "$WORK/fx-date-hook.err" || FX_RC=$?
    if [ "$FX_RC" -ne 2 ] || ! grep -qF 'invalid YAML value: ValueError' "$WORK/fx-date-hook.err"; then
        fail_check "CHECK 2 (validator fixtures): hook mode on an in-root impossible-date doc exited $FX_RC, expected 2 naming 'invalid YAML value: ValueError'. Its stderr:
$(sed 's/^/    /' "$WORK/fx-date-hook.err")"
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

echo -e "${YELLOW}${TAG} CHECK 2: validator fixtures (impossible-date fixture included, CLI and hook mode; status-less copy rejected), hook scope and path predicate checked.${NC}"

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
cp "$REPO_ROOT/$FIXTURES/invalid-date.md" "$T/research/invalid-date.md"

SKIP_RC=0
(cd "$REPO_ROOT" && python3 "$GENERATOR" --root "$T" < /dev/null > "$WORK/skip.out" 2> "$WORK/skip.err") || SKIP_RC=$?
if [ "$SKIP_RC" -ne 0 ]; then
    fail_check "CHECK 4 (skip-and-report): generator --root exited $SKIP_RC, expected 0. Its stderr:
$(sed 's/^/    /' "$WORK/skip.err")"
fi
if ! grep -q '^Warning: skipped research/invalid-multi\.md: ' "$WORK/skip.err"; then
    fail_check "CHECK 4 (skip-and-report): generator stderr does not name research/invalid-multi.md."
fi
if ! grep -q '^Warning: skipped research/invalid-date\.md: invalid YAML value: ValueError' "$WORK/skip.err"; then
    fail_check "CHECK 4 (skip-and-report): generator stderr does not name research/invalid-date.md as 'invalid YAML value: ValueError'. Its skip lines:
$(grep 'invalid-date' "$WORK/skip.err" | sed 's/^/    /' || true)"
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
if "research/invalid-date.md" in paths:
    problems.append("index contains research/invalid-date.md")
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

# Per-doc exception probe: make the parser raise inside read_entry(). The
# generator must turn it into an 'unexpected error:' skip reason, not crash.
if ! python3 -B - "$REPO_ROOT/$GENERATOR" "$REPO_ROOT/$FIXTURES/valid-reference.md" > "$WORK/probe.out" 2>&1 <<'PY'
import importlib.util, sys
from pathlib import Path
spec = importlib.util.spec_from_file_location("gen_under_test", sys.argv[1])
gen = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gen)
schema = gen.load_schema()
def boom(content):
    raise RuntimeError("check-research-corpus probe")
gen.research_frontmatter.parse_frontmatter_text = boom
result = gen.read_entry(Path(sys.argv[2]), "research/probe.md", schema)
entry, reason = result
if entry is None and isinstance(reason, str) and reason.startswith("unexpected error: RuntimeError"):
    sys.exit(0)
print(f"read_entry returned {result!r}")
sys.exit(1)
PY
then
    fail_check "CHECK 4 (skip-and-report): read_entry let a per-doc exception escape or gave the wrong reason (expected 'unexpected error: RuntimeError'):
$(sed 's/^/    /' "$WORK/probe.out")"
fi

# Regen hook on a temp hook root. Run 1: a successful regeneration that skips
# the impossible-date doc exits 0, forwards its skip line, writes documents [].
# Run 2: with the schema gone the generator exits 1, so the hook must exit 2
# with the may-be-stale warning. Run 3: an out-of-root path stays silent, exit 0.
HR="$WORK/hookroot-regen"
if ! build_hook_root "$HR"; then
    fail_check "CHECK 4 (skip-and-report): could not build the temp hook root $HR."
else
    HK_RC=0
    hook_payload "$HR/research/invalid-date.md" \
        | python3 "$HR/$REGEN_HOOK" > /dev/null 2> "$WORK/regen1.err" || HK_RC=$?
    if [ "$HK_RC" -ne 0 ] \
        || ! grep -qF 'skipped research/invalid-date.md: invalid YAML value: ValueError' "$WORK/regen1.err" \
        || ! python3 -c 'import json, sys; sys.exit(0 if json.load(open(sys.argv[1], encoding="utf-8"))["documents"] == [] else 1)' \
            "$HR/.claude/resource-index.json" > /dev/null 2>&1; then
        fail_check "CHECK 4 (skip-and-report): regen hook run 1 (impossible-date doc, working generator) exited $HK_RC, expected 0 with the skip line forwarded and an index of documents []. Its stderr:
$(sed 's/^/    /' "$WORK/regen1.err")"
    fi

    rm -f "$HR/.claude/resource-index.schema.json"
    HK_RC=0
    hook_payload "$HR/research/invalid-date.md" \
        | python3 "$HR/$REGEN_HOOK" > /dev/null 2> "$WORK/regen2.err" || HK_RC=$?
    if [ "$HK_RC" -ne 2 ] || ! grep -qF 'generator exited 1' "$WORK/regen2.err" \
        || ! grep -qF 'may be stale' "$WORK/regen2.err"; then
        fail_check "CHECK 4 (skip-and-report): regen hook run 2 (failing generator) exited $HK_RC, expected 2 with 'generator exited 1' and 'may be stale'. Its stderr:
$(sed 's/^/    /' "$WORK/regen2.err")"
    fi

    HK_RC=0
    hook_payload "$HR/.planning/research/x.md" \
        | python3 "$HR/$REGEN_HOOK" > /dev/null 2> "$WORK/regen3.err" || HK_RC=$?
    if [ "$HK_RC" -ne 0 ] || [ -s "$WORK/regen3.err" ]; then
        fail_check "CHECK 4 (skip-and-report): regen hook run 3 (out-of-root path) exited $HK_RC, expected 0 with empty stderr. Its stderr:
$(sed 's/^/    /' "$WORK/regen3.err")"
    fi
fi

# Systemic failures (review CR-03): a cause that hits every doc (PyYAML
# unavailable, a schema pattern that is not a valid regex) must stop the
# generator with exit 1 before it writes, and the regen hook must turn that
# into exit 2. Own root: hookroot-regen's run 2 removed its schema. The shadow
# module rides a per-command PYTHONPATH prefix and is never exported.
index_sum() {
    shasum -a 256 < "$1" 2>/dev/null || echo "missing"
}
SR="$WORK/hookroot-systemic"
if ! build_hook_root "$SR" \
    || ! cp "$REPO_ROOT/$FIXTURES/valid-reference.md" "$SR/research/valid-reference.md"; then
    fail_check "CHECK 4 (skip-and-report): could not build the systemic-failure hook root $SR."
else
    SYS_RC=0
    python3 "$SR/$GENERATOR" --root "$SR" < /dev/null > /dev/null 2> "$WORK/sys0.err" || SYS_RC=$?
    SYS_DOCS="$(python3 -c 'import json, sys; print(len(json.load(open(sys.argv[1], encoding="utf-8"))["documents"]))' \
        "$SR/.claude/resource-index.json" 2>/dev/null || echo none)"
    if [ "$SYS_RC" -ne 0 ] || [ "$SYS_DOCS" != "1" ]; then
        fail_check "CHECK 4 (skip-and-report): systemic-failure starting run exited $SYS_RC with $SYS_DOCS document(s), expected 0 with 1 (valid-reference.md), so 'index unchanged' would be vacuous. Its stderr:
$(sed 's/^/    /' "$WORK/sys0.err")"
    else
        SYS_SUM="$(index_sum "$SR/.claude/resource-index.json")"
        mkdir -p "$WORK/noyaml"
        printf '%s\n' "raise ModuleNotFoundError(\"No module named 'yaml' (check-research-corpus shadow)\", name=\"yaml\")" \
            > "$WORK/noyaml/yaml.py"

        # Y1: PyYAML shadowed, generator.
        SYS_RC=0
        PYTHONPATH="$WORK/noyaml${PYTHONPATH:+:$PYTHONPATH}" python3 "$SR/$GENERATOR" --root "$SR" \
            < /dev/null > /dev/null 2> "$WORK/sys-y1.err" || SYS_RC=$?
        if [ "$SYS_RC" -ne 1 ] || ! grep -qF 'PyYAML is required' "$WORK/sys-y1.err" \
            || [ "$(index_sum "$SR/.claude/resource-index.json")" != "$SYS_SUM" ]; then
            fail_check "CHECK 4 (skip-and-report): systemic run Y1 (PyYAML shadowed, generator) exited $SYS_RC, expected 1 with 'PyYAML is required' and the one-document index unchanged. Its stderr:
$(sed 's/^/    /' "$WORK/sys-y1.err")"
        fi

        # Y2: PyYAML shadowed, regen hook.
        SYS_RC=0
        hook_payload "$SR/research/valid-reference.md" \
            | PYTHONPATH="$WORK/noyaml${PYTHONPATH:+:$PYTHONPATH}" python3 "$SR/$REGEN_HOOK" \
                > /dev/null 2> "$WORK/sys-y2.err" || SYS_RC=$?
        if [ "$SYS_RC" -ne 2 ] || ! grep -qF 'may be stale' "$WORK/sys-y2.err" \
            || ! grep -qF 'PyYAML is required' "$WORK/sys-y2.err" \
            || [ "$(index_sum "$SR/.claude/resource-index.json")" != "$SYS_SUM" ]; then
            fail_check "CHECK 4 (skip-and-report): systemic run Y2 (PyYAML shadowed, regen hook) exited $SYS_RC, expected 2 with 'may be stale' and 'PyYAML is required' and the one-document index unchanged. Its stderr:
$(sed 's/^/    /' "$WORK/sys-y2.err")"
        fi

        # Plant an unterminated character set as the keywords item pattern, in
        # this temp root's schema copy only.
        if ! python3 - "$SR/.claude/resource-index.schema.json" > "$WORK/sys-plant.out" 2>&1 <<'PY'
import json, sys
path = sys.argv[1]
with open(path, encoding="utf-8") as f:
    schema = json.load(f)
items = schema["$defs"]["DocumentEntry"]["properties"]["keywords"]["items"]
if items.get("pattern") != "^[a-z0-9-]+$":
    print(f"keywords item pattern is {items.get('pattern')!r}, expected '^[a-z0-9-]+$'")
    sys.exit(1)
items["pattern"] = "^[a-z0-9-+$"
with open(path, "w", encoding="utf-8") as f:
    json.dump(schema, f, indent=2)
    f.write("\n")
PY
        then
            fail_check "CHECK 4 (skip-and-report): could not plant the schema defect in $SR:
$(sed 's/^/    /' "$WORK/sys-plant.out")"
        else
            # P1: broken schema pattern, generator.
            SYS_RC=0
            python3 "$SR/$GENERATOR" --root "$SR" < /dev/null > /dev/null 2> "$WORK/sys-p1.err" || SYS_RC=$?
            if [ "$SYS_RC" -ne 1 ] || ! grep -qF 'Cannot use schema at' "$WORK/sys-p1.err" \
                || [ "$(index_sum "$SR/.claude/resource-index.json")" != "$SYS_SUM" ]; then
                fail_check "CHECK 4 (skip-and-report): systemic run P1 (schema pattern defect, generator) exited $SYS_RC, expected 1 with 'Cannot use schema at' and the one-document index unchanged. Its stderr:
$(sed 's/^/    /' "$WORK/sys-p1.err")"
            fi

            # P2: broken schema pattern, regen hook.
            SYS_RC=0
            hook_payload "$SR/research/valid-reference.md" \
                | python3 "$SR/$REGEN_HOOK" > /dev/null 2> "$WORK/sys-p2.err" || SYS_RC=$?
            if [ "$SYS_RC" -ne 2 ] || ! grep -qF 'may be stale' "$WORK/sys-p2.err" \
                || ! grep -qF 'Cannot use schema at' "$WORK/sys-p2.err" \
                || [ "$(index_sum "$SR/.claude/resource-index.json")" != "$SYS_SUM" ]; then
                fail_check "CHECK 4 (skip-and-report): systemic run P2 (schema pattern defect, regen hook) exited $SYS_RC, expected 2 with 'may be stale' and 'Cannot use schema at' and the one-document index unchanged. Its stderr:
$(sed 's/^/    /' "$WORK/sys-p2.err")"
            fi
        fi
    fi
fi

# Schema $ref into $defs (review CR-04). R1: moving stages.items behind a
# '#/$defs/Stage' reference is a valid refactor, so both docs stay indexed and
# the validator accepts valid-reference.md. R2: a dangling '#/$defs/Missing'
# on the optional stages.items passes check_schema, so the pre-flight probe
# must reach it and stop the generator before it shrinks the index.
RR="$WORK/hookroot-ref"
if ! build_hook_root "$RR" \
    || ! cp "$REPO_ROOT/$FIXTURES/valid-reference.md" "$RR/research/valid-reference.md" \
    || ! rm -f "$RR/research/invalid-date.md" \
    || ! printf -- '---\ntitle: "No stages"\ncreated: 2026-01-01\ndomain: dsp\ntype: reference\nstatus: current\nkeywords: [ref-probe, no-stages, cr-four]\n---\n\n# No stages\n' \
        > "$RR/research/no-stages.md"; then
    fail_check "CHECK 4 (skip-and-report): could not build the CR-04 hook root $RR."
else
    # Print the document count of the index at $1, or 'none'.
    ref_docs() {
        python3 -c 'import json, sys; print(len(json.load(open(sys.argv[1], encoding="utf-8"))["documents"]))' \
            "$1" 2>/dev/null || echo none
    }
    # Plant $1 (refactor | dangling) as stages.items in the schema copy $2.
    plant_ref() {
        python3 - "$1" "$2" <<'PY'
import json, sys
mode, path = sys.argv[1], sys.argv[2]
with open(path, encoding="utf-8") as f:
    schema = json.load(f)
stages = schema["$defs"]["DocumentEntry"]["properties"]["stages"]
if stages.get("items", {}).get("type") != "integer":
    print(f"stages.items is {stages.get('items')!r}, expected an integer item schema")
    sys.exit(1)
if mode == "refactor":
    schema["$defs"]["Stage"] = stages["items"]
    stages["items"] = {"$ref": "#/$defs/Stage"}
else:
    stages["items"] = {"$ref": "#/$defs/Missing"}
with open(path, "w", encoding="utf-8") as f:
    json.dump(schema, f, indent=2)
    f.write("\n")
PY
    }
    REF_RC=0
    python3 "$RR/$GENERATOR" --root "$RR" < /dev/null > /dev/null 2> "$WORK/ref0.err" || REF_RC=$?
    REF_DOCS="$(ref_docs "$RR/.claude/resource-index.json")"
    if [ "$REF_RC" -ne 0 ] || [ "$REF_DOCS" != "2" ]; then
        fail_check "CHECK 4 (skip-and-report): CR-04 starting run exited $REF_RC with $REF_DOCS document(s), expected 0 with 2 (valid-reference.md, no-stages.md), so R1 and R2 would be vacuous. Its stderr:
$(sed 's/^/    /' "$WORK/ref0.err")"
    else
        # R1: valid $defs refactor.
        if ! plant_ref refactor "$RR/.claude/resource-index.schema.json" > "$WORK/ref-plant1.out" 2>&1; then
            fail_check "CHECK 4 (skip-and-report): CR-04 run R1 could not plant the \$defs refactor in $RR:
$(sed 's/^/    /' "$WORK/ref-plant1.out")"
        else
            REF_RC=0
            python3 "$RR/$GENERATOR" --root "$RR" < /dev/null > /dev/null 2> "$WORK/ref-r1.err" || REF_RC=$?
            REF_DOCS="$(ref_docs "$RR/.claude/resource-index.json")"
            if [ "$REF_RC" -ne 0 ] || [ "$REF_DOCS" != "2" ] || grep -qF 'unexpected error' "$WORK/ref-r1.err" \
                || ! grep -qF '"research/valid-reference.md"' "$RR/.claude/resource-index.json"; then
                fail_check "CHECK 4 (skip-and-report): CR-04 run R1 (\$defs refactor of stages.items, generator) exited $REF_RC with $REF_DOCS document(s), expected 0 with 2 including research/valid-reference.md and no 'unexpected error' skip. Its stderr:
$(sed 's/^/    /' "$WORK/ref-r1.err")"
            fi
            REF_RC=0
            python3 "$RR/$VALIDATOR" "$RR/research/valid-reference.md" < /dev/null > /dev/null 2> "$WORK/ref-r1v.err" || REF_RC=$?
            if [ "$REF_RC" -ne 0 ] || [ -s "$WORK/ref-r1v.err" ]; then
                fail_check "CHECK 4 (skip-and-report): CR-04 run R1 (\$defs refactor of stages.items, validator) exited $REF_RC, expected 0 with empty stderr. Its stderr:
$(sed 's/^/    /' "$WORK/ref-r1v.err" | head -20)"
            fi
        fi

        # R2: dangling $ref, on a fresh copy of the real schema.
        if ! cp "$REPO_ROOT/.claude/resource-index.schema.json" "$RR/.claude/resource-index.schema.json" \
            || ! plant_ref dangling "$RR/.claude/resource-index.schema.json" > "$WORK/ref-plant2.out" 2>&1; then
            fail_check "CHECK 4 (skip-and-report): CR-04 run R2 could not plant the dangling \$ref in $RR:
$(sed 's/^/    /' "$WORK/ref-plant2.out")"
        else
            REF_SUM="$(index_sum "$RR/.claude/resource-index.json")"
            REF_RC=0
            python3 "$RR/$GENERATOR" --root "$RR" < /dev/null > /dev/null 2> "$WORK/ref-r2.err" || REF_RC=$?
            if [ "$REF_RC" -ne 1 ] || ! grep -qF 'Cannot use schema at' "$WORK/ref-r2.err" \
                || [ "$(index_sum "$RR/.claude/resource-index.json")" != "$REF_SUM" ]; then
                fail_check "CHECK 4 (skip-and-report): CR-04 run R2 (dangling \$ref on stages.items, generator) exited $REF_RC, expected 1 with 'Cannot use schema at' and the two-document index unchanged. Its stderr:
$(sed 's/^/    /' "$WORK/ref-r2.err" | head -20)"
            fi
            REF_RC=0
            hook_payload "$RR/research/valid-reference.md" \
                | python3 "$RR/$REGEN_HOOK" > /dev/null 2> "$WORK/ref-r2h.err" || REF_RC=$?
            if [ "$REF_RC" -ne 2 ] || ! grep -qF 'may be stale' "$WORK/ref-r2h.err" \
                || [ "$(index_sum "$RR/.claude/resource-index.json")" != "$REF_SUM" ]; then
                fail_check "CHECK 4 (skip-and-report): CR-04 run R2 (dangling \$ref on stages.items, regen hook) exited $REF_RC, expected 2 with 'may be stale' and the two-document index unchanged. Its stderr:
$(sed 's/^/    /' "$WORK/ref-r2h.err" | head -20)"
            fi
        fi
    fi
fi

# Backstop probe: when every doc with frontmatter raises, generate_manifest()
# must exit 1 and write neither output; with one survivor it must still write
# a one-document index.
BR="$WORK/backstoproot"
mkdir -p "$BR/research"
cp "$REPO_ROOT/$FIXTURES/valid-reference.md" "$REPO_ROOT/$FIXTURES/rank-b-plugin-tagged.md" "$BR/research/"
printf '# No frontmatter\n\nBackstop probe doc with no frontmatter.\n' > "$BR/research/no-frontmatter.md"
if ! python3 -B - "$REPO_ROOT/$GENERATOR" "$BR" > "$WORK/backstop.out" 2>&1 <<'PY'
import contextlib, importlib.util, io, json, sys
from pathlib import Path
gen_path, root = sys.argv[1], Path(sys.argv[2])
idx = root / ".claude" / "resource-index.json"
iss = root / ".claude" / "frontmatter-issues.txt"
spec = importlib.util.spec_from_file_location("gen_backstop_probe", gen_path)
gen = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gen)
rf = gen.research_frontmatter
real = rf.parse_frontmatter_text

def run():
    out, err = io.StringIO(), io.StringIO()
    code = 0
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        try:
            gen.generate_manifest(root)
        except SystemExit as e:
            code = e.code
    return code, err.getvalue()

def raise_if(pred):
    def parse(content):
        if pred(content):
            raise RuntimeError("check-research-corpus backstop probe")
        return real(content)
    return parse

def paths():
    with open(idx, encoding="utf-8") as f:
        return [d.get("path") for d in json.load(f)["documents"]]

code, err = run()
if code != 0 or not idx.is_file() or len(paths()) != 2:
    print(f"(i) unpatched run: exit {code}, expected 0 with 2 documents (non-vacuity). Its stderr:")
    print(err)
    sys.exit(1)

problems = []
rf.parse_frontmatter_text = raise_if(lambda c: c.startswith("---"))
before, ibefore = idx.read_bytes(), iss.read_bytes()
code, err = run()
lines = err.strip().splitlines()
if code != 1:
    problems.append(f"(ii) every doc with frontmatter raises: exit {code}, expected 1")
if idx.read_bytes() != before or iss.read_bytes() != ibefore:
    problems.append("(ii) every doc with frontmatter raises: index or issues file rewritten")
if not lines or "index not written" not in lines[-1]:
    problems.append(f"(ii) last stderr line lacks 'index not written': {lines[-1:]!r}")

rf.parse_frontmatter_text = raise_if(lambda c: "Validator positive fixture" in c)
code, err = run()
if code != 0:
    problems.append(f"(iii) one survivor: exit {code}, expected 0")
elif paths() != ["research/rank-b-plugin-tagged.md"]:
    problems.append(f"(iii) one survivor: index paths {paths()!r}, expected ['research/rank-b-plugin-tagged.md']")

for p in problems:
    print(p)
sys.exit(1 if problems else 0)
PY
then
    fail_check "CHECK 4 (skip-and-report): generator backstop probe failed (expected exit 1 and untouched outputs when no doc indexes and any failed unexpectedly, and a one-doc index when one doc survives):
$(sed 's/^/    /' "$WORK/backstop.out")"
fi

echo -e "${YELLOW}${TAG} CHECK 4: invalid and impossible-date fixtures skipped and reported on a temp root; per-doc exception probe and regen hook (success, failure, out-of-root) checked; systemic failures (PyYAML shadowed, schema pattern defect) stop the generator and reach the hook; \$defs refactor and dangling \$ref (CR-04) checked; backstop probe checked.${NC}"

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

INJECT="$REPO_ROOT/.claude/scripts/inject-context.py"
DISCOVER="$REPO_ROOT/.claude/scripts/discover-resources.py"

# The smoke query of record (D-12, D-13). CHECK 8 re-runs it twice.
run_smoke_inject() {
    (cd "$REPO_ROOT" && python3 "$INJECT" --stage 2 --agent dsp-agent --plugin O-ParametricEQ < /dev/null > "$1" 2> "$2")
}

# Lines matching 'failed' (any case), indented, or nothing.
failed_lines() {
    grep -i 'failed' "$1" | sed 's/^/    /' || true
}

# ------------------------------------------------------------------------------
# CHECK 6 (discovery smoke)
# ------------------------------------------------------------------------------
SMOKE_RC=0
run_smoke_inject "$WORK/smoke.out" "$WORK/smoke.err" || SMOKE_RC=$?
cat "$WORK/smoke.err" >&2
if [ "$SMOKE_RC" -ne 0 ]; then
    fail_check "CHECK 6 (discovery smoke): inject-context.py --stage 2 --agent dsp-agent --plugin O-ParametricEQ exited $SMOKE_RC, expected 0 (its stderr is shown above)."
fi
if ! grep -qF '<research_context>' "$WORK/smoke.out"; then
    fail_check "CHECK 6 (discovery smoke): injection printed no <research_context> block ($(wc -c < "$WORK/smoke.out" | tr -d '[:space:]') bytes on stdout)."
fi
if ! grep -qF 'MUST-READ (Primary Tier)' "$WORK/smoke.out"; then
    fail_check "CHECK 6 (discovery smoke): injection printed no 'MUST-READ (Primary Tier)' section."
fi
if grep -qi 'failed' "$WORK/smoke.err"; then
    fail_check "CHECK 6 (discovery smoke): injection stderr reports a failure (D-12: any 'failed' text is red):
$(failed_lines "$WORK/smoke.err")"
fi

DISC_RC=0
(cd "$REPO_ROOT" && python3 "$DISCOVER" --stage 2 --role dsp < /dev/null > "$WORK/disc.out" 2> "$WORK/disc.err") || DISC_RC=$?
if [ "$DISC_RC" -ne 0 ]; then
    fail_check "CHECK 6 (discovery smoke): discover-resources.py --stage 2 --role dsp exited $DISC_RC, expected 0. Its stderr:
$(sed 's/^/    /' "$WORK/disc.err")"
fi
if grep -qi 'failed' "$WORK/disc.err"; then
    fail_check "CHECK 6 (discovery smoke): discover-resources.py stderr reports a failure:
$(failed_lines "$WORK/disc.err")"
fi
if ! python3 - "$WORK/disc.out" > "$WORK/disc-json.out" 2>&1 <<'PY'
import json, sys
try:
    with open(sys.argv[1], encoding="utf-8") as f:
        data = json.load(f)
except Exception as e:
    print(f"output is not JSON: {type(e).__name__}: {e}")
    sys.exit(1)
if not isinstance(data, list):
    print(f"output is a {type(data).__name__}, expected a list")
    sys.exit(1)
if not data:
    print("output is an empty list")
    sys.exit(1)
PY
then
    fail_check "CHECK 6 (discovery smoke): discover-resources.py --stage 2 --role dsp gave no results:
$(sed 's/^/    /' "$WORK/disc-json.out")"
fi

echo -e "${YELLOW}${TAG} CHECK 6: injection and discovery smoke queries returned research.${NC}"

# ------------------------------------------------------------------------------
# CHECK 7 (status exclusion)
# ------------------------------------------------------------------------------
# The exclusion set is spelled out here, NOT imported from discover-resources.py,
# so emptying the code's STATUS_EXCLUDE cannot also empty this expectation.
SWEEP="$WORK/sweep"
mkdir -p "$SWEEP"
for S in 0 1 2 3 4; do
    for R in dsp ui build research; do
        RC=0
        (cd "$REPO_ROOT" && python3 "$DISCOVER" --stage "$S" --role "$R" --threshold 0 --max-results 100000 \
            < /dev/null > "$SWEEP/$S-$R.json" 2> "$SWEEP/$S-$R.err") || RC=$?
        echo "$RC" > "$SWEEP/$S-$R.rc"
    done
done
SWEEP_RC=0
python3 - "$INDEX" "$SWEEP" > "$WORK/sweep.out" 2>&1 <<'PY' || SWEEP_RC=$?
import json, os, sys
EXCLUDE = {"needs-fix", "superseded"}
index_path, sweep = sys.argv[1], sys.argv[2]
with open(index_path, encoding="utf-8") as f:
    docs = json.load(f)["documents"]
excluded = {d.get("path") for d in docs if d.get("status") in EXCLUDE}
expected = len(docs) - len(excluded)
print(f"EXCLUDED {len(excluded)}")
bad = 0
for s in range(5):
    for r in ("dsp", "ui", "build", "research"):
        base = os.path.join(sweep, f"{s}-{r}")
        pair = f"(stage {s}, role {r})"
        with open(base + ".rc") as f:
            rc = f.read().strip()
        if rc != "0":
            print(f"{pair}: discover exited {rc}")
            bad += 1
            continue
        try:
            with open(base + ".json", encoding="utf-8") as f:
                results = json.load(f)
        except Exception as e:
            print(f"{pair}: output is not JSON: {type(e).__name__}: {e}")
            bad += 1
            continue
        leaked = sorted(
            str(x.get("path")) for x in results
            if x.get("status") in EXCLUDE or x.get("path") in excluded
        )
        if leaked:
            print(f"{pair}: {len(leaked)} needs-fix/superseded doc(s) returned: {', '.join(leaked[:5])}")
            bad += 1
        if len(results) != expected:
            print(f"{pair}: {len(results)} results, expected {expected} ({len(docs)} indexed - {len(excluded)} excluded)")
            bad += 1
sys.exit(1 if bad else 0)
PY
EXCLUDED_COUNT="$(sed -n 's/^EXCLUDED //p' "$WORK/sweep.out")"
if [ "$SWEEP_RC" -ne 0 ]; then
    fail_check "CHECK 7 (status exclusion): the 20-query sweep at --threshold 0 failed:
$(grep -v '^EXCLUDED ' "$WORK/sweep.out" | sed 's/^/    /')"
fi

echo -e "${YELLOW}${TAG} CHECK 7: 20 stage x role queries at threshold 0, ${EXCLUDED_COUNT:-?} needs-fix/superseded excluded.${NC}"

# ------------------------------------------------------------------------------
# CHECK 8 (determinism)
# ------------------------------------------------------------------------------
DET_RC1=0
DET_RC2=0
run_smoke_inject "$WORK/det-inject.1" "$WORK/det-inject.1.err" || DET_RC1=$?
run_smoke_inject "$WORK/det-inject.2" "$WORK/det-inject.2.err" || DET_RC2=$?
if [ "$DET_RC1" -ne 0 ] || [ "$DET_RC2" -ne 0 ]; then
    fail_check "CHECK 8 (determinism): injection smoke query exited $DET_RC1 then $DET_RC2, expected 0 both times."
fi
if ! cmp -s "$WORK/det-inject.1" "$WORK/det-inject.2"; then
    fail_check "CHECK 8 (determinism): two identical injection queries printed different output:
$(diff "$WORK/det-inject.1" "$WORK/det-inject.2" | head -20 | sed 's/^/    /' || true)"
fi

DET_RC1=0
DET_RC2=0
(cd "$REPO_ROOT" && python3 "$DISCOVER" --stage 2 --role dsp --plugin O-ParametricEQ < /dev/null > "$WORK/det-disc.1" 2> /dev/null) || DET_RC1=$?
(cd "$REPO_ROOT" && python3 "$DISCOVER" --stage 2 --role dsp --plugin O-ParametricEQ < /dev/null > "$WORK/det-disc.2" 2> /dev/null) || DET_RC2=$?
if [ "$DET_RC1" -ne 0 ] || [ "$DET_RC2" -ne 0 ]; then
    fail_check "CHECK 8 (determinism): discovery query exited $DET_RC1 then $DET_RC2, expected 0 both times."
fi
if ! cmp -s "$WORK/det-disc.1" "$WORK/det-disc.2"; then
    fail_check "CHECK 8 (determinism): two identical discovery queries (--stage 2 --role dsp --plugin O-ParametricEQ) printed different output:
$(diff "$WORK/det-disc.1" "$WORK/det-disc.2" | head -20 | sed 's/^/    /' || true)"
fi

echo -e "${YELLOW}${TAG} CHECK 8: injection and discovery each run twice, compared byte for byte.${NC}"

# ------------------------------------------------------------------------------
# CHECK 9 (ranking + tags)
# ------------------------------------------------------------------------------
# A temp root holding only the five rank-*.md fixtures. Real-tree content can
# never change this index, so the boost, demotion, exclusion and tags are
# asserted on known inputs every run (D-04, D-06, D-11).
R="$WORK/rankroot"
mkdir -p "$R/research"
cp "$REPO_ROOT/$FIXTURES"/rank-*.md "$R/research/"

RANK_GEN_RC=0
(cd "$REPO_ROOT" && python3 "$GENERATOR" --root "$R" < /dev/null > "$WORK/rank-gen.out" 2> "$WORK/rank-gen.err") || RANK_GEN_RC=$?
if [ "$RANK_GEN_RC" -ne 0 ]; then
    fail_check "CHECK 9 (ranking + tags): generator --root on the fixture root exited $RANK_GEN_RC, expected 0. Its stderr:
$(sed 's/^/    /' "$WORK/rank-gen.err")"
fi
if ! grep -q 'Documents indexed: 5$' "$WORK/rank-gen.out"; then
    fail_check "CHECK 9 (ranking + tags): fixture root did not index 5 docs. Generator said: $(grep 'Documents indexed:' "$WORK/rank-gen.out" || echo '(no Documents indexed line)')"
fi

RANK_DISC_RC=0
(cd "$REPO_ROOT" && python3 "$DISCOVER" --manifest "$R/.claude/resource-index.json" --stage 2 --role dsp --plugin O-ParametricEQ \
    < /dev/null > "$WORK/rank-disc.out" 2> "$WORK/rank-disc.err") || RANK_DISC_RC=$?
if [ "$RANK_DISC_RC" -ne 0 ]; then
    fail_check "CHECK 9 (ranking + tags): fixture discovery exited $RANK_DISC_RC, expected 0. Its stderr:
$(sed 's/^/    /' "$WORK/rank-disc.err")"
fi
if ! python3 - "$WORK/rank-disc.out" > "$WORK/rank-order.out" 2>&1 <<'PY'
import json, os, sys
expected = ["rank-b-plugin-tagged.md", "rank-a-untagged.md", "rank-0-snapshot.md"]
try:
    with open(sys.argv[1], encoding="utf-8") as f:
        results = json.load(f)
    got = [os.path.basename(str(r.get("path"))) for r in results]
except Exception as e:
    print(f"discovery output unreadable: {type(e).__name__}: {e}")
    sys.exit(1)
if got != expected:
    print(f"order {got}, expected {expected}")
    sys.exit(1)
PY
then
    fail_check "CHECK 9 (ranking + tags): fixture discovery order is wrong (plugin boost, snapshot demotion or exclusion broken):
$(sed 's/^/    /' "$WORK/rank-order.out")"
fi

RANK_INJ_RC=0
(cd "$REPO_ROOT" && python3 "$INJECT" --root "$R" --stage 2 --agent dsp-agent --plugin O-ParametricEQ \
    < /dev/null > "$WORK/rank-inject.out" 2> "$WORK/rank-inject.err") || RANK_INJ_RC=$?
if [ "$RANK_INJ_RC" -ne 0 ]; then
    fail_check "CHECK 9 (ranking + tags): fixture injection exited $RANK_INJ_RC, expected 0. Its stderr:
$(sed 's/^/    /' "$WORK/rank-inject.err")"
fi
if ! grep -qF '[SNAPSHOT 2026-03]' "$WORK/rank-inject.out"; then
    fail_check "CHECK 9 (ranking + tags): fixture injection has no [SNAPSHOT 2026-03] tag. Lines naming fixture 0:
$(grep -F 'Ranking fixture 0' "$WORK/rank-inject.out" | sed 's/^/    /' || true)"
fi
POS_B="$(grep -nF 'Ranking fixture B' "$WORK/rank-inject.out" | head -1 | cut -d: -f1)"
POS_A="$(grep -nF 'Ranking fixture A' "$WORK/rank-inject.out" | head -1 | cut -d: -f1)"
if [ -z "$POS_B" ] || [ -z "$POS_A" ] || [ "$POS_B" -ge "$POS_A" ]; then
    fail_check "CHECK 9 (ranking + tags): fixture B must be injected before fixture A. First line of B: ${POS_B:-absent}, of A: ${POS_A:-absent}."
fi
for fx in 'Ranking fixture C' 'Ranking fixture D'; do
    if grep -qF "$fx" "$WORK/rank-inject.out"; then
        fail_check "CHECK 9 (ranking + tags): fixture injection mentions excluded '$fx' (needs-fix / superseded):
$(grep -F "$fx" "$WORK/rank-inject.out" | sed 's/^/    /')"
    fi
done
if grep -qi 'failed' "$WORK/rank-inject.err"; then
    fail_check "CHECK 9 (ranking + tags): fixture injection stderr reports a failure:
$(failed_lines "$WORK/rank-inject.err")"
fi

echo -e "${YELLOW}${TAG} CHECK 9: fixture ranking B > A > snapshot, snapshot tagged, C and D excluded.${NC}"

# ------------------------------------------------------------------------------
# CHECK 10 (freshness confinement)
# ------------------------------------------------------------------------------
# verify-freshness.py stamps last_verified / juce_version inside the leading
# frontmatter block only (review CR-02). Three docs under $WORK/fresh, never
# the real tree: F1 has an empty 'last_verified:' above its juce_version line,
# F2 has no keys in its frontmatter but both in a body YAML fence, F3 has both
# keys in its frontmatter and a 'last_verified:' line in a body fence.
FR="$WORK/fresh"
mkdir -p "$FR"
FENCE='```'
printf -- '---\ntitle: "Freshness F1"\nlast_verified:\njuce_version: "8.0.0"\n---\n\nF1 body line one.\nF1 body line two.\n' > "$FR/f1.md"
printf -- '---\ntitle: "Freshness F2"\n---\n\n# F2\n\n%syaml\nlast_verified: 2020-01-01\njuce_version: "8.0.0"\n%s\n' "$FENCE" "$FENCE" > "$FR/f2.md"
printf -- '---\ntitle: "Freshness F3"\nlast_verified: 2020-01-01\njuce_version: "8.0.0"\n---\n\n# F3\n\n%syaml\nlast_verified: 2020-01-02\n%s\n' "$FENCE" "$FENCE" > "$FR/f3.md"

# Everything after the closing '---' line of the frontmatter in $1.
fresh_body() {
    awk 'b {print; next} NR > 1 && /^---$/ {b = 1}' "$1"
}
for n in 1 2 3; do
    fresh_body "$FR/f$n.md" > "$FR/f$n.body.before"
done
FR_LINES1="$(wc -l < "$FR/f1.md" | tr -d '[:space:]')"
FR_SUM2="$(index_sum "$FR/f2.md")"
FR_PIN="$(tr -d '[:space:]' < "$REPO_ROOT/.github/juce-version.txt")"
FR_DAY0="$(date +%Y-%m-%d)"
# Stamp one doc (absolute path $1); stdout/stderr go to $WORK/fresh.<name>.
fresh_run() {
    python3 -B "$REPO_ROOT/$FRESHNESS" "$1" < /dev/null \
        > "$WORK/fresh.$(basename "$1").out" 2> "$WORK/fresh.$(basename "$1").err"
}
FR_RC1=0; fresh_run "$FR/f1.md" || FR_RC1=$?
FR_RC2=0; fresh_run "$FR/f2.md" || FR_RC2=$?
FR_RC3=0; fresh_run "$FR/f3.md" || FR_RC3=$?
FR_DAY1="$(date +%Y-%m-%d)"

# True when $1 holds the whole line 'last_verified: <run day>'.
fresh_stamped() {
    grep -qx "last_verified: $FR_DAY0" "$1" || grep -qx "last_verified: $FR_DAY1" "$1"
}
fresh_doc() {
    sed 's/^/    /' "$1"
}

if [ "$FR_RC1" -ne 0 ] || ! fresh_stamped "$FR/f1.md" || ! grep -qx "juce_version: \"$FR_PIN\"" "$FR/f1.md" \
    || [ "$(wc -l < "$FR/f1.md" | tr -d '[:space:]')" != "$FR_LINES1" ] \
    || ! fresh_body "$FR/f1.md" | cmp -s - "$FR/f1.body.before"; then
    fail_check "CHECK 10 (freshness confinement): F1 (empty last_verified above juce_version) exited $FR_RC1, expected 0 with whole lines 'last_verified: $FR_DAY0' and 'juce_version: \"$FR_PIN\"', $FR_LINES1 lines and the body unchanged. The doc after the run:
$(fresh_doc "$FR/f1.md")"
fi
if [ "$FR_RC2" -ne 0 ] || [ "$(index_sum "$FR/f2.md")" != "$FR_SUM2" ]; then
    fail_check "CHECK 10 (freshness confinement): F2 (keys only in a body YAML fence) exited $FR_RC2, expected 0 with the doc byte-identical. The doc after the run:
$(fresh_doc "$FR/f2.md")"
fi
if [ "$FR_RC3" -ne 0 ] || ! fresh_stamped "$FR/f3.md" || ! grep -qx "juce_version: \"$FR_PIN\"" "$FR/f3.md" \
    || ! fresh_body "$FR/f3.md" | cmp -s - "$FR/f3.body.before"; then
    fail_check "CHECK 10 (freshness confinement): F3 (stamped frontmatter, body fence with last_verified) exited $FR_RC3, expected 0 with the frontmatter stamped and the body unchanged. The doc after the run:
$(fresh_doc "$FR/f3.md")"
fi
if ! python3 -B - "$REPO_ROOT/$FRESHNESS" "$FR/f2.md" > "$WORK/fresh-parse.out" 2>&1 <<'PY'
import importlib.util, sys
from pathlib import Path
spec = importlib.util.spec_from_file_location("freshness_under_test", sys.argv[1])
vf = importlib.util.module_from_spec(spec)
spec.loader.exec_module(vf)
got = vf.parse_last_verified(Path(sys.argv[2]))
if got != (None, None):
    print(f"parse_last_verified(F2) returned {got!r}, expected (None, None)")
    sys.exit(1)
PY
then
    fail_check "CHECK 10 (freshness confinement): F2 parse_last_verified read the body fence:
$(sed 's/^/    /' "$WORK/fresh-parse.out")"
fi

echo -e "${YELLOW}${TAG} CHECK 10: verify-freshness stamps only inside the frontmatter (3 temp docs).${NC}"

# ------------------------------------------------------------------------------
# CHECK 11 (contract README)
# ------------------------------------------------------------------------------
# research/README.md is the corpus contract (TOOL-08, SC1). It must exist with
# its H1 on line 1, stay out of the index, be skipped by the generator before
# it is read, and agree with the lint registry: its reserved hub-anchor table
# ((anchor, hub file) pairs) equals --list-anchors and its lint-rules table
# (id, severity) equals
# --list-rules. Where the two disagree the README is the doc that drifted.
README_DOC="$REPO_ROOT/research/README.md"
if [ ! -f "$README_DOC" ]; then
    fail_check "CHECK 11 (contract README): research/README.md not found."
else
    case "$(head -1 "$README_DOC")" in
        "# "*) ;;
        *) fail_check "CHECK 11 (contract README): line 1 of research/README.md is not an H1 ('# '): '$(head -1 "$README_DOC")'" ;;
    esac

    if ! python3 - "$INDEX" > "$WORK/readme-index.out" 2>&1 <<'PY'
import json, os, sys
try:
    with open(sys.argv[1], encoding="utf-8") as f:
        docs = json.load(f).get("documents", [])
except Exception as e:
    print(f"index unreadable: {type(e).__name__}: {e}")
    sys.exit(1)
bad = [d.get("path") for d in docs if os.path.basename(str(d.get("path"))) == "README.md"]
if bad:
    print("indexed: " + ", ".join(map(str, bad)))
    sys.exit(1)
PY
    then
        fail_check "CHECK 11 (contract README): a README.md is in .claude/resource-index.json:
$(sed 's/^/    /' "$WORK/readme-index.out")"
    fi

    # Exclusion probe: the generator on a temp root holding only README.md and
    # one valid doc indexes the valid doc alone and never names README.md (it
    # is skipped before it is read, not read and then rejected).
    RM="$WORK/readmeroot"
    mkdir -p "$RM/research"
    cp "$README_DOC" "$RM/research/README.md"
    cp "$REPO_ROOT/$FIXTURES/valid-reference.md" "$RM/research/valid-reference.md"
    README_GEN_RC=0
    (cd "$REPO_ROOT" && python3 "$GENERATOR" --root "$RM" < /dev/null > "$WORK/readme-gen.out" 2> "$WORK/readme-gen.err") || README_GEN_RC=$?
    if [ "$README_GEN_RC" -ne 0 ] || ! grep -q 'Documents indexed: 1$' "$WORK/readme-gen.out" \
        || grep -qF 'README.md' "$WORK/readme-gen.err"; then
        fail_check "CHECK 11 (contract README): the generator on a root holding README.md and valid-reference.md exited $README_GEN_RC, expected 0 with 'Documents indexed: 1' and no README.md on stderr. It said:
$(cat "$WORK/readme-gen.out" "$WORK/readme-gen.err" | sed 's/^/    /')"
    fi

    # Reserved hub anchors: README table rows vs --list-anchors, compared as
    # (anchor, hub file) pairs (D-41, 27-REVIEW IN-06). A README row gives
    # '<anchor> research/<hub file>' (the bare file cell prefixed), and
    # --list-anchors gives '<anchor> <hub file>'. A row naming the wrong hub
    # file, or whose file cell is not a backticked name (it falls out of the
    # pair list), shows in the diff. The id list keeps the duplicate check.
    sed -E -n 's/^\| `((rt|lic|host)-[^`]*)`.*/\1/p' "$README_DOC" > "$WORK/readme-anchors.raw"
    LC_ALL=C sort "$WORK/readme-anchors.raw" > "$WORK/readme-anchors.txt"
    sed -E -n 's/^\| `((rt|lic|host)-[^`]*)` \| `([^`]*)` \|.*/\1 research\/\3/p' "$README_DOC" | LC_ALL=C sort > "$WORK/readme-anchor-pairs.txt"
    LINT_LA_RC=0
    (cd "$REPO_ROOT" && python3 "$LINT" --list-anchors < /dev/null > "$WORK/lint-anchors.out" 2> "$WORK/lint-anchors.err") || LINT_LA_RC=$?
    awk '{print $1, $2}' "$WORK/lint-anchors.out" | LC_ALL=C sort > "$WORK/lint-anchor-pairs.txt"
    README_DUP_ANCHORS="$(LC_ALL=C uniq -d "$WORK/readme-anchors.txt")"
    if [ "$LINT_LA_RC" -ne 0 ] || [ ! -s "$WORK/lint-anchor-pairs.txt" ]; then
        fail_check "CHECK 11 (contract README): research-lint.py --list-anchors exited $LINT_LA_RC or printed nothing. Its stderr:
$(sed 's/^/    /' "$WORK/lint-anchors.err")"
    elif [ -n "$README_DUP_ANCHORS" ] || ! diff "$WORK/readme-anchor-pairs.txt" "$WORK/lint-anchor-pairs.txt" > "$WORK/anchors.diff"; then
        fail_check "CHECK 11 (contract README): the README hub-anchor table (anchor, hub file) pairs differ from --list-anchors (< README, > registry; duplicates: ${README_DUP_ANCHORS:-none}):
$(sed 's/^/    /' "$WORK/anchors.diff")"
    fi

    # Lint rules: README (id, severity) rows vs --list-rules.
    sed -E -n 's/^\| `([a-z0-9-]+)` \| (error|warn|info) \|.*/\1 \2/p' "$README_DOC" | LC_ALL=C sort > "$WORK/readme-rules.txt"
    LINT_LR_RC=0
    (cd "$REPO_ROOT" && python3 "$LINT" --list-rules < /dev/null > "$WORK/lint-rules.out" 2> "$WORK/lint-rules.err") || LINT_LR_RC=$?
    awk '{print $1, $3}' "$WORK/lint-rules.out" | LC_ALL=C sort > "$WORK/lint-rules.txt"
    README_DUP_RULES="$(awk '{print $1}' "$WORK/readme-rules.txt" | LC_ALL=C uniq -d)"
    if [ "$LINT_LR_RC" -ne 0 ] || [ ! -s "$WORK/lint-rules.txt" ]; then
        fail_check "CHECK 11 (contract README): research-lint.py --list-rules exited $LINT_LR_RC or printed nothing. Its stderr:
$(sed 's/^/    /' "$WORK/lint-rules.err")"
    elif [ -n "$README_DUP_RULES" ] || ! diff "$WORK/readme-rules.txt" "$WORK/lint-rules.txt" > "$WORK/rules.diff"; then
        fail_check "CHECK 11 (contract README): the README lint-rules table (id, severity) differs from --list-rules (< README, > registry; duplicates: ${README_DUP_RULES:-none}):
$(sed 's/^/    /' "$WORK/rules.diff")"
    fi
fi

echo -e "${YELLOW}${TAG} CHECK 11: README contract present, unindexed, anchors and rules match the registry.${NC}"

# ------------------------------------------------------------------------------
# CHECK 12 (lint report)
# ------------------------------------------------------------------------------
# research-lint.py in report mode (SC5). Findings are shown, never failed on:
# report mode is warn-only, and strict mode (LINT-04) is gated by CHECK 15 over
# the docs touched since $LINT_BASELINE. This check fails only when the
# lint cannot run cleanly: its own self-test fails, the corpus run exits
# non-zero, it lints a different doc count than CHECK 1 found on disk, it reads
# a different JUCE pin, or a dependency pin is unresolved.
LINT_ST_RC=0
(cd "$REPO_ROOT" && python3 "$LINT" --self-test < /dev/null > "$WORK/lint-st.out" 2> "$WORK/lint-st.err") || LINT_ST_RC=$?
if [ "$LINT_ST_RC" -ne 0 ] || ! grep -q '^Self-test: ' "$WORK/lint-st.out"; then
    fail_check "CHECK 12 (lint report): research-lint.py --self-test exited $LINT_ST_RC, expected 0 with a 'Self-test:' line. Its output:
$(cat "$WORK/lint-st.out" "$WORK/lint-st.err" | sed 's/^/    /')"
fi

LINT_RC=0
(cd "$REPO_ROOT" && python3 "$LINT" --json "$WORK/lint.json" < /dev/null > "$WORK/lint.out" 2> "$WORK/lint.err") || LINT_RC=$?
LINT_PIN="$(tr -d '[:space:]' < "$REPO_ROOT/.github/juce-version.txt")"
LINT_DOCS="$(sed -n 's/^  Documents linted: //p' "$WORK/lint.out")"
LINT_JUCE="$(sed -n 's/^  JUCE pin: //p' "$WORK/lint.out")"
if [ "$LINT_RC" -ne 0 ]; then
    fail_check "CHECK 12 (lint report): research-lint.py on the corpus exited $LINT_RC, expected 0 (report mode never fails on findings). Its stderr:
$(sed 's/^/    /' "$WORK/lint.err")"
fi
if [ "$LINT_DOCS" != "$DISK_COUNT" ]; then
    fail_check "CHECK 12 (lint report): the lint linted '${LINT_DOCS:-no Documents linted line}' docs, expected $DISK_COUNT (CHECK 1 disk count)."
fi
if [ "$LINT_JUCE" != "$LINT_PIN" ]; then
    fail_check "CHECK 12 (lint report): the lint read JUCE pin '${LINT_JUCE:-no JUCE pin line}', expected '$LINT_PIN' (.github/juce-version.txt)."
fi
if ! grep -qx '  Pins unresolved: 0' "$WORK/lint.out"; then
    fail_check "CHECK 12 (lint report): dependency pins unresolved. The lint said: $(grep '^  Pins unresolved:' "$WORK/lint.out" || echo '(no Pins unresolved line)')"
fi

# Fixture expectations. Every run is dated (--today 2026-11-17) so the
# staleness rules see the same day on every machine, and uses the memory stub
# dir unless the case is about an absent one. Only the lint fixtures are linted
# here: the validator and ranking fixtures carry findings by design.
LINT_TODAY="2026-11-17"
# Lint fixture $2 (under $FIXTURES) into $WORK/fx-$1.{out,err}; FX_RC = exit.
lint_fixture() {
    local tag="$1" doc="$2"
    shift 2
    FX_RC=0
    (cd "$REPO_ROOT" && python3 "$LINT" --today "$LINT_TODAY" "$@" "$doc" \
        < /dev/null > "$WORK/fx-$tag.out" 2> "$WORK/fx-$tag.err") || FX_RC=$?
}
# Finding lines of $1 reduced to '<line> <severity> <rule-id>'.
fx_findings() {
    sed -E -n 's/^[^ ]+:([0-9]+): (error|warn|info) ([a-z0-9-]+)( .*)?$/\1 \2 \3/p' "$1"
}
# Rule ids of the findings in $1, sorted, comma-joined.
fx_rules() {
    fx_findings "$1" | awk '{print $3}' | LC_ALL=C sort | paste -sd, -
}
fx_show() {
    cat "$WORK/fx-$1.out" "$WORK/fx-$1.err" | sed 's/^/    /'
}
lint_fixture supp "$FIXTURES/lint-suppression.md" --memory-dir "$REPO_ROOT/$LINT_MEMORY"
fx_findings "$WORK/fx-supp.out" > "$WORK/fx-supp.got"
tr -d '\r' < "$REPO_ROOT/$FIXTURES/lint-suppression.expected" | sed '/^[[:space:]]*$/d' > "$WORK/fx-supp.want"
if [ "$FX_RC" -ne 0 ] || ! diff "$WORK/fx-supp.want" "$WORK/fx-supp.got" > "$WORK/fx-supp.diff"; then
    fail_check "CHECK 12 (lint report): lint-suppression.md exited $FX_RC; its findings differ from lint-suppression.expected (< expected, > got):
$(sed 's/^/    /' "$WORK/fx-supp.diff")"
fi

lint_fixture citebad "$FIXTURES/cite-bad.md" --memory-dir "$REPO_ROOT/$LINT_MEMORY"
if [ "$FX_RC" -ne 0 ] || [ "$(fx_rules "$WORK/fx-citebad.out")" != "dep-version-mismatch,memory-slug-missing,repo-path-missing" ]; then
    fail_check "CHECK 12 (lint report): cite-bad.md with the memory stub dir exited $FX_RC, expected 0 with exactly one repo-path-missing, memory-slug-missing and dep-version-mismatch. It said:
$(fx_show citebad)"
fi

lint_fixture citenomem "$FIXTURES/cite-bad.md" --memory-dir "$WORK/no-memory-dir"
if [ "$FX_RC" -ne 0 ] || [ "$(fx_rules "$WORK/fx-citenomem.out")" != "dep-version-mismatch,repo-path-missing" ] \
    || [ -s "$WORK/fx-citenomem.err" ] || ! grep -qx '  Memory dir: absent' "$WORK/fx-citenomem.out"; then
    fail_check "CHECK 12 (lint report): cite-bad.md with an absent memory dir exited $FX_RC, expected 0 with exactly repo-path-missing and dep-version-mismatch, 'Memory dir: absent' and empty stderr. It said:
$(fx_show citenomem)"
fi

lint_fixture citeclean "$FIXTURES/cite-clean.md" --memory-dir "$REPO_ROOT/$LINT_MEMORY"
if [ "$FX_RC" -ne 0 ] || [ -n "$(fx_rules "$WORK/fx-citeclean.out")" ] || ! grep -q '^  Findings: 0 ' "$WORK/fx-citeclean.out"; then
    fail_check "CHECK 12 (lint report): cite-clean.md exited $FX_RC, expected 0 with zero findings. It said:
$(fx_show citeclean)"
fi

for fx in stale-juce:juce-version-stale stale-age:age-stale stale-never:never-verified; do
    fx_doc="${fx%%:*}"
    fx_rule="${fx#*:}"
    lint_fixture "$fx_doc" "$FIXTURES/$fx_doc.md" --memory-dir "$REPO_ROOT/$LINT_MEMORY"
    if [ "$FX_RC" -ne 0 ] || [ "$(fx_rules "$WORK/fx-$fx_doc.out")" != "$fx_rule" ]; then
        fail_check "CHECK 12 (lint report): $fx_doc.md exited $FX_RC, expected 0 with exactly one $fx_rule finding. It said:
$(fx_show "$fx_doc")"
    fi
done

# A doc verified today against the pin, linted with the system date (no
# --today): no staleness finding.
LINT_DAY="$(date +%Y-%m-%d)"
printf -- '---\ntitle: "Fresh lint doc"\ncreated: %s\nlast_verified: %s\njuce_version: "%s"\n---\n\n# Fresh lint doc\n\nVerified today against the pin.\n' \
    "$LINT_DAY" "$LINT_DAY" "$LINT_PIN" > "$WORK/fresh-lint.md"
FX_RC=0
(cd "$REPO_ROOT" && python3 "$LINT" --memory-dir "$REPO_ROOT/$LINT_MEMORY" "$WORK/fresh-lint.md" \
    < /dev/null > "$WORK/fx-fresh.out" 2> "$WORK/fx-fresh.err") || FX_RC=$?
FX_FRESH=",$(fx_rules "$WORK/fx-fresh.out"),"
case "$FX_FRESH" in
    *,juce-version-stale,*|*,age-stale,*|*,never-verified,*) FX_RC="${FX_RC}+staleness" ;;
esac
if [ "$FX_RC" != "0" ]; then
    fail_check "CHECK 12 (lint report): a doc stamped today ($LINT_DAY) with juce_version $LINT_PIN gave '$FX_RC' (exit code, '+staleness' when a staleness rule fired), expected 0 and no staleness finding. It said:
$(fx_show fresh)"
fi

# The report summary, shown every run (the finding lines are in --json form
# in the baseline; here only the counts).
grep -E '^research-lint: |^  ' "$WORK/lint.out" || true
LINT_FINDINGS="$(sed -n 's/^  Findings: //p' "$WORK/lint.out")"
echo -e "${YELLOW}${TAG} CHECK 12: lint report mode — ${LINT_FINDINGS:-no findings line} (warn-only, never fails on findings).${NC}"

# ------------------------------------------------------------------------------
# CHECK 13 (hub anchors)
# ------------------------------------------------------------------------------
# The hub files themselves carry every reserved anchor (D-40). Each anchor
# --list-anchors prints appears exactly once across the non-README research
# docs, only in its own hub file, as a line matching the registry forms.anchor
# pattern outside a code fence, with a heading (## to ######) as the very next
# line; and no anchor-form line anywhere in research/ is unregistered. The
# registry loader already rejects a rule whose hub anchor is not reserved, so
# this also proves every lint rule points at an existing hub anchor (SC1).
# Fences follow the lint's opener (up to 3 spaces, then 3+ backticks or
# tildes; closed by the same character at least as long) and, like the lint's
# DocModel, are scanned from the line after the frontmatter (28-REVIEW IN-07:
# a frontmatter value opening a fence must not hide anchors). Ids compare as exact
# ASCII strings, so a case variant or an <a name=...> line is never an anchor.
C13_LA_RC=0
(cd "$REPO_ROOT" && python3 "$LINT" --list-anchors < /dev/null > "$WORK/c13-anchors.out" 2> "$WORK/c13-anchors.err") || C13_LA_RC=$?
C13_RC=0
if [ "$C13_LA_RC" -ne 0 ] || [ ! -s "$WORK/c13-anchors.out" ]; then
    fail_check "CHECK 13 (hub anchors): research-lint.py --list-anchors exited $C13_LA_RC or printed nothing. Its stderr:
$(sed 's/^/    /' "$WORK/c13-anchors.err")"
else
    python3 - "$REPO_ROOT" "$LINT_RULES" "$WORK/c13-anchors.out" > "$WORK/c13.out" 2>&1 <<'PY' || C13_RC=$?
import os, re, sys
import yaml

root, rules, listing = sys.argv[1], sys.argv[2], sys.argv[3]
with open(os.path.join(root, rules), encoding="utf-8") as f:
    form = re.compile(yaml.safe_load(f)["forms"]["anchor"]["pattern"])
registered = {}
with open(listing, encoding="utf-8") as f:
    for line in f:
        parts = line.split()
        if len(parts) >= 2:
            registered[parts[0]] = parts[1]
fence_open = re.compile(r"^ {0,3}(`{3,}|~{3,})")
heading = re.compile(r"^#{2,6} \S")
found = {}
docs = []
for d, dirs, files in os.walk(os.path.join(root, "research")):
    dirs.sort()
    for n in files:
        if n.endswith(".md") and n != "README.md":
            docs.append(os.path.relpath(os.path.join(d, n), root).replace(os.sep, "/"))
for rel in sorted(docs):
    with open(os.path.join(root, rel), encoding="utf-8", newline="") as f:
        body = f.read().replace("\r\n", "\n")
    lines = body.split("\n")
    fm = re.match(r"^---\n(.*?)\n---", body, re.DOTALL)
    start = fm.group(0).count("\n") + 1 if fm else 0
    closer = None
    for i, text in enumerate(lines):
        if i < start:
            continue
        if closer is not None:
            if closer.match(text):
                closer = None
            continue
        m = fence_open.match(text)
        if m:
            run = m.group(1)
            closer = re.compile(r"^ {0,3}" + re.escape(run[0]) + "{" + str(len(run)) + ",}")
            continue
        a = form.match(text)
        if a:
            nxt = lines[i + 1] if i + 1 < len(lines) else ""
            found.setdefault(a.group("id"), []).append((rel, i + 1, bool(heading.match(nxt))))
problems = []
for anchor in sorted(registered):
    hub = registered[anchor]
    hits = found.get(anchor, [])
    if len(hits) != 1:
        where = ", ".join(f"{r}:{l}" for r, l, _ in hits) or "nowhere"
        problems.append(f"{anchor}: found {len(hits)} time(s) ({where}), expected once in {hub}")
        continue
    rel, line, above_heading = hits[0]
    if rel != hub:
        problems.append(f"{anchor}: found in {rel}:{line}, expected in its hub file {hub}")
    if not above_heading:
        problems.append(f"{anchor}: {rel}:{line} is not directly above a heading (next line is not '## '-'###### ')")
for anchor in sorted(set(found) - set(registered)):
    where = ", ".join(f"{r}:{l}" for r, l, _ in found[anchor])
    problems.append(f"{anchor}: unregistered hub anchor at {where}")
for p in problems:
    print(p)
print(f"checked {len(registered)}")
sys.exit(1 if problems else 0)
PY
    if [ "$C13_RC" -ne 0 ]; then
        fail_check "CHECK 13 (hub anchors): every --list-anchors anchor must appear exactly once, in its own hub file, as a forms.anchor line outside a code fence directly above a heading, and no hub-form anchor line may be unregistered. Problems:
$(grep -v '^checked ' "$WORK/c13.out" | sed 's/^/    /')"
    fi
fi
C13_COUNT="$(sed -n 's/^checked //p' "$WORK/c13.out" 2>/dev/null || true)"
echo -e "${YELLOW}${TAG} CHECK 13: ${C13_COUNT:-0} reserved anchors, each once in its own hub file directly above a heading; no unregistered hub anchor.${NC}"

# ------------------------------------------------------------------------------
# CHECK 14 (promoted_from resolves)
# ------------------------------------------------------------------------------
# Every non-README research doc whose frontmatter carries promoted_from names a
# '<path>@<sha>' that git cat-file -e resolves (30 D-06). The fixtures are the
# controls: promoted-resolves.md must resolve; promoted-missing.md and
# promoted-sha-absent.md (a path on disk and at HEAD but not at its sha,
# 30-REVIEW WR-02) must not. The frontmatter is read with yaml.safe_load, as
# the phase test scripts read it (30-REVIEW IN-02). History dependency
# (30-REVIEW IN-03): the shas (0c90353905f2 for the corpus) name commits of
# the history rewritten on 2026-10-29; another rewrite turns this check red for
# every promoted doc and the positive fixture until each sha is re-pointed
# (commit-map). 33-20 re-checked 0c90353905f2 resolves after that rewrite. The git
# dir is $RESEARCH_CORPUS_GIT_DIR (the self-test sets it, because its tree is a
# plain copy) or the repository's own; neither = fail closed. Read-only git.
C14_GITDIR="${RESEARCH_CORPUS_GIT_DIR:-}"
if [ -z "$C14_GITDIR" ]; then
    C14_GITDIR="$(git -C "$REPO_ROOT" rev-parse --absolute-git-dir 2>/dev/null || true)"
fi
C14_RC=0
if [ -z "$C14_GITDIR" ] || [ ! -d "$C14_GITDIR" ]; then
    echo "cannot resolve a git dir (RESEARCH_CORPUS_GIT_DIR unset or not a directory, and $REPO_ROOT is not a git work tree)" > "$WORK/c14.out"
    C14_RC=1
else
    python3 - "$REPO_ROOT" "$C14_GITDIR" "$FIXTURES" > "$WORK/c14.out" 2>&1 <<'PY' || C14_RC=$?
import os, re, subprocess, sys
import yaml

root, gitdir, fixtures = sys.argv[1], sys.argv[2], sys.argv[3]
value_re = re.compile(r"^([^@\s]+)@([0-9a-f]{7,40})$")


def promoted_from(path):
    """The frontmatter promoted_from value via yaml.safe_load, or None (unparseable
    frontmatter that mentions the key comes back as a value resolve() rejects)."""
    with open(path, encoding="utf-8", newline="") as f:
        fm = re.match(r"^---\n(.*?)\n---", f.read().replace("\r\n", "\n"), re.DOTALL)
    if not fm:
        return None
    try:
        data = yaml.safe_load(fm.group(1))
    except Exception:
        return "unparseable frontmatter" if "promoted_from" in fm.group(1) else None
    if not isinstance(data, dict) or "promoted_from" not in data:
        return None
    return str(data["promoted_from"])


def resolve(value):
    """None when value resolves, else a problem string."""
    m = value_re.match(value)
    if not m:
        return f"malformed promoted_from {value!r} (expected <path>@<7-40 hex sha>)"
    path, sha = m.group(1), m.group(2)
    rc = subprocess.run(["git", "--git-dir", gitdir, "cat-file", "-e", sha + ":" + path], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode
    if rc != 0:
        return f"promoted_from {value!r} does not resolve (git cat-file -e exit {rc})"
    return None


problems = []
docs = []
for d, dirs, files in os.walk(os.path.join(root, "research")):
    dirs.sort()
    for n in files:
        if n.endswith(".md") and n != "README.md":
            docs.append(os.path.relpath(os.path.join(d, n), root).replace(os.sep, "/"))
checked = 0
for rel in sorted(docs):
    value = promoted_from(os.path.join(root, rel))
    if value is None:
        continue
    checked += 1
    p = resolve(value)
    if p:
        problems.append(f"{rel}: {p}")

pos = promoted_from(os.path.join(root, fixtures, "promoted-resolves.md"))
if pos is None or resolve(pos):
    problems.append(f"positive fixture does not resolve: {fixtures}/promoted-resolves.md ({pos!r})")
neg = promoted_from(os.path.join(root, fixtures, "promoted-missing.md"))
if neg is None or not resolve(neg):
    problems.append(f"negative fixture resolved: the check is vacuous ({fixtures}/promoted-missing.md, {neg!r})")
sha_neg = promoted_from(os.path.join(root, fixtures, "promoted-sha-absent.md"))
if sha_neg is None or not os.path.isfile(os.path.join(root, sha_neg.split("@")[0])) or not resolve(sha_neg):
    problems.append(f"sha fixture resolved or its path is not on disk: the sha is not honoured ({fixtures}/promoted-sha-absent.md, {sha_neg!r})")

for p in problems:
    print(p)
print(f"checked {checked}")
sys.exit(1 if problems else 0)
PY
fi
if [ "$C14_RC" -ne 0 ]; then
    fail_check "CHECK 14 (promoted_from resolves): every research doc's promoted_from must be '<path>@<sha>' and resolve with git cat-file -e; the positive fixture must resolve and the negative fixture must not. Problems:
$(grep -v '^checked ' "$WORK/c14.out" | sed 's/^/    /')"
fi
C14_COUNT="$(sed -n 's/^checked //p' "$WORK/c14.out" 2>/dev/null || true)"
if [ "$C14_RC" -eq 0 ]; then
    echo -e "${YELLOW}${TAG} CHECK 14: ${C14_COUNT:-0} research doc(s) carry promoted_from, each resolving; positive fixture resolves, both negative fixtures reported.${NC}"
else
    echo -e "${YELLOW}${TAG} CHECK 14: ${C14_COUNT:-0} research doc(s) carry promoted_from; failed (see above).${NC}"
fi

# ------------------------------------------------------------------------------
# CHECK 15 (strict lint)
# ------------------------------------------------------------------------------
# research-lint.py --strict over every doc touched since $LINT_BASELINE (33
# D-07, D-08(a), PD-8, LINT-04). research-touched-docs.py computes the set by
# blob comparison against the same git dir CHECK 14 resolved (fail closed when
# none), so it also works in the self-test's plain copies and counts
# uncommitted edits. An empty set is reported and the lint is NOT called: with
# zero paths it would lint the whole corpus. The strict-fail fixture must exit
# 2 on every run, so a strict mode that cannot fail turns this check red. The
# lint's --root is $RESEARCH_CORPUS_LINT_ROOT when set (the self-test's real
# tree, for cited repo paths), else this repository.
C15_ROOT="${RESEARCH_CORPUS_LINT_ROOT:-$REPO_ROOT}"
C15_N=0
C15_SET=none
C15_LINT_RC=0
if [ -z "$C14_GITDIR" ] || [ ! -d "$C14_GITDIR" ]; then
    fail_check "CHECK 15 (strict lint): cannot resolve a git dir (RESEARCH_CORPUS_GIT_DIR unset or not a directory, and $REPO_ROOT is not a git work tree), so the touched set cannot be computed."
else
    C15_RC=0
    python3 "$REPO_ROOT/$TOUCHED" "$REPO_ROOT" "$C14_GITDIR" "$LINT_BASELINE" < /dev/null > "$WORK/c15.touched" 2> "$WORK/c15.helper.err" || C15_RC=$?
    if [ "$C15_RC" -ne 0 ]; then
        fail_check "CHECK 15 (strict lint): research-touched-docs.py exited $C15_RC, expected 0. Its stderr:
$(sed 's/^/    /' "$WORK/c15.helper.err")"
    else
        C15_N="$(grep -c . "$WORK/c15.touched" || true)"
        C15_SET=computed
        if [ "$C15_N" -gt 0 ]; then
            C15_ARGS=()
            while IFS= read -r p; do
                [ -n "$p" ] && C15_ARGS+=("$p")
            done < "$WORK/c15.touched"
            (cd "$REPO_ROOT" && python3 "$LINT" --root "$C15_ROOT" --strict "${C15_ARGS[@]}" < /dev/null > "$WORK/c15.out" 2> "$WORK/c15.err") || C15_LINT_RC=$?
            if [ "$C15_LINT_RC" -ne 0 ]; then
                # The strict failures: error / warn finding lines of rules --list-rules marks strict.
                (cd "$REPO_ROOT" && python3 "$LINT" --list-rules < /dev/null 2>/dev/null) | awk '$6 == "report" {print $1}' > "$WORK/c15.report-rules" || true
                fail_check "CHECK 15 (strict lint): research-lint.py --strict on the $C15_N doc(s) touched since $LINT_BASELINE exited $C15_LINT_RC, expected 0. Fix each doc (or suppress with a reason); the strict failures:
$(awk 'NR == FNR {skip[$1] = 1; next} $2 ~ /^(error|warn)$/ && !($3 in skip) {print "    " $0}' "$WORK/c15.report-rules" "$WORK/c15.out")
$(grep -E '^(research-lint: |  Strict failures: |  Documents unreadable: )' "$WORK/c15.out" | sed 's/^ */    /')
$(sed 's/^/    /' "$WORK/c15.err")"
            fi
        fi
    fi
fi
C15_FX_RC=0
(cd "$REPO_ROOT" && python3 "$LINT" --root "$C15_ROOT" --strict "$FIXTURES/strict-fail.md" < /dev/null > "$WORK/c15.fx.out" 2> "$WORK/c15.fx.err") || C15_FX_RC=$?
if [ "$C15_FX_RC" -ne 2 ]; then
    fail_check "CHECK 15 (strict lint): the strict-fail fixture exited $C15_FX_RC, expected 2, so the check is vacuous. It said:
$(cat "$WORK/c15.fx.out" "$WORK/c15.fx.err" | head -12 | sed 's/^/    /')"
fi
if [ "$C15_SET" != computed ]; then
    echo -e "${YELLOW}${TAG} CHECK 15: touched set not computed; fixture control exit $C15_FX_RC.${NC}"
elif [ "$C15_N" -eq 0 ]; then
    echo -e "${YELLOW}${TAG} CHECK 15: 0 touched docs since $LINT_BASELINE (of $DISK_COUNT on disk), so the strict lint was not called; fixture control exit $C15_FX_RC.${NC}"
elif [ "$C15_LINT_RC" -eq 0 ]; then
    echo -e "${YELLOW}${TAG} CHECK 15: $C15_N touched docs strict-clean; fixture control exit $C15_FX_RC.${NC}"
else
    echo -e "${YELLOW}${TAG} CHECK 15: $C15_N touched docs, strict lint exit $C15_LINT_RC; fixture control exit $C15_FX_RC.${NC}"
fi

# ------------------------------------------------------------------------------
# CHECK 16 (coverage audit)
# ------------------------------------------------------------------------------
# generate-coverage-audit.py --check (33 D-13, PD-8, LINT-05, STAT-04). Exit 1
# is fenced drift in research/coverage-audit.md or a PLUGINS.md plugin no doc
# lists in plugins:; exit 2 is a config error. The summary's N/N comes from the
# generator's own stamp line. Read-only: --check never writes.
C16_RC=0
python3 "$REPO_ROOT/$COVERAGE" --root "$REPO_ROOT" --check < /dev/null > "$WORK/c16.out" 2> "$WORK/c16.err" || C16_RC=$?
C16_MAP="$(sed -n 's|^Coverage audit current: As of .* plugins \([0-9][0-9]*/[0-9][0-9]*\) mapped .*|\1|p' "$WORK/c16.out" | head -1)"
if [ "$C16_RC" -eq 1 ]; then
    fail_check "CHECK 16 (coverage audit): generate-coverage-audit.py --check exited 1: a generated section of research/coverage-audit.md is out of date, or a PLUGINS.md plugin is in no research doc's plugins: list. Add the plugin to a doc's plugins: if needed, then regenerate with python3 $COVERAGE. It said:
$(grep '^Unmapped plugin: ' "$WORK/c16.out" | sed 's/^/    /')
$(grep -v '^Unmapped plugin: ' "$WORK/c16.out" | head -60 | sed 's/^/    /')"
elif [ "$C16_RC" -ne 0 ]; then
    fail_check "CHECK 16 (coverage audit): config error, generate-coverage-audit.py --check exited $C16_RC, expected 0. Its stderr:
$(sed 's/^/    /' "$WORK/c16.err")"
elif [ -z "$C16_MAP" ]; then
    fail_check "CHECK 16 (coverage audit): --check exited 0 but printed no 'Coverage audit current: ... plugins N/N mapped' stamp. It said:
$(cat "$WORK/c16.out" "$WORK/c16.err" | head -12 | sed 's/^/    /')"
fi
if [ "$C16_RC" -eq 0 ] && [ -n "$C16_MAP" ]; then
    echo -e "${YELLOW}${TAG} CHECK 16: coverage audit current; plugins $C16_MAP mapped.${NC}"
else
    echo -e "${YELLOW}${TAG} CHECK 16: coverage audit --check exit $C16_RC.${NC}"
fi

# ------------------------------------------------------------------------------
# Final report
# ------------------------------------------------------------------------------
if [ "$FAILURES" -ne 0 ]; then
    echo -e "${RED}${TAG} FAILED — $FAILURES check(s) did not pass.${NC}" >&2
    exit 1
fi

echo -e "${GREEN}${TAG} PASS — $DISK_COUNT research docs, baseline $BASE_COUNT, $INDEXED indexed, ${EXCLUDED_COUNT:-?} excluded.${NC}"
exit 0
