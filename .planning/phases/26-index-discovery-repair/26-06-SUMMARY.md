---
phase: 26-index-discovery-repair
plan: 06
subsystem: tooling
tags: [research-corpus, inject-context, status-tags, graceful-degradation, second-fence]

requires:
  - phase: 26-05
    provides: "discover() result keys status/plugins/created, discover(manifest_path=), module-level STATUS_EXCLUDE, rank-*.md ranking fixtures"
provides:
  - "inject-context.py: D-11 bracket tags (STATUS_TAGS + status_tag(result)) on primary, supplementary and budget lines"
  - "inject_context(root=) and CLI --root DIR (index + docs from DIR, stage patterns from PROJECT_ROOT); extract_content(base=)"
  - "Second exclusion fence on discover's own STATUS_EXCLUDE, loud on stderr"
  - "D-12 loud graceful degradation: per-doc skip with type + path, outer 'Error: Context injection failed: <Type>: <msg> (doc: ...)', exit 0"
affects: [26-07, check-research-corpus.sh, every stage agent prompt, the 10 skill call sites of inject-context.py]

actuals:
  tokens: 2378     # chars/4 over the realized diff (9510 chars, inject-context.py only)
  tasks: 2
  commits: 2       # MEASURED: git rev-list --count 4b41c659..71ca471d
plan_head_before: 4b41c659463ef68bd8427e972adfea61db89dc87
plan_head_after: 71ca471d085fcae5848ab0185cc795b488da35bd

tech-stack:
  added: []
  patterns:
    - "Tag text built by one helper (status_tag) and used in the printed line and the budget estimate, so accounting matches output"
    - "Defence in depth: the consumer re-applies the producer's exclusion set, imported rather than redefined"
    - "Per-item try/except inside the loop plus a named outer handler: one bad doc costs only itself, everything else names its type and doc"

key-files:
  created: []
  modified:
    - .claude/scripts/inject-context.py

key-decisions:
  - "[SNAPSHOT yyyy-mm] month comes from created[:7], not last_verified (28 docs carry a batch-stamped last_verified); empty created renders [SNAPSHOT]"
  - "Unknown status values render no tag (status_tag falls through to \"\"), so a new schema status cannot crash injection"
  - "Docs that fail extraction are dropped from both tiers, not demoted to supplementary"
  - "current_doc is reset to None after the extraction/budget loops, so an outer failure during formatting reports doc: n/a rather than a stale path"
  - "Task 2 test kept in the session scratchpad (TAP, 3 cases) and not committed: plan files_modified is inject-context.py only; Plan 26-07 owns the committed corpus checks"

patterns-established:
  - "Loud non-fatal injection failures always contain 'Context injection failed', which the corpus check greps"

requirements-completed: [TOOL-02]

coverage:
  - id: D1
    description: "D-11 status tags on both tiers with matching budget accounting; [SNAPSHOT 2026-03] from created"
    requirement: TOOL-02
    verification:
      - kind: unit
        ref: "plan Task 1 verify 2 (status_tag for current/missing/None and all 5 tag types) -> 'status_tag ok'"
        status: pass
      - kind: integration
        ref: "plan Task 1 verify 1 (fixture tree via --root, --plugin O-ParametricEQ) -> 'tags ok', rc 0, no 'failed' on stderr"
        status: pass
    human_judgment: false
  - id: D2
    description: "--root DIR drives a fixture tree end to end; stage patterns stay on the real project root"
    requirement: TOOL-02
    verification:
      - kind: integration
        ref: "plan Task 1 verify 1 -> fixture B before A, C and D absent"
        status: pass
    human_judgment: false
  - id: D3
    description: "Second fence drops STATUS_EXCLUDE results with a loud stderr line"
    verification:
      - kind: unit
        ref: "monkeypatched discover returning a needs-fix doc -> doc absent, stderr 'Warning: Context injection failed: discovery returned excluded doc research/x.md (needs-fix) — dropped'"
        status: pass
    human_judgment: false
  - id: D4
    description: "D-12: bad doc skipped loudly, rest injected; outer failure named by type and doc; exit 0; real tree clean"
    requirement: TOOL-02
    verification:
      - kind: integration
        ref: "plan Task 2 verify 1 (invalid UTF-8 rank-a) -> rc 0, B present, A absent, UnicodeDecodeError line naming research/rank-a-untagged.md"
        status: pass
      - kind: unit
        ref: "plan Task 2 verify 2 (discover raises RuntimeError('boom')) -> returns '', stderr 'Error: Context injection failed: RuntimeError: boom (doc: n/a)'"
        status: pass
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh -> rc 0, PASS 101 docs, baseline 13, 88 indexed"
        status: pass
    human_judgment: false

duration: 3min
completed: 2026-11-17
status: complete
---

# Phase 26 Plan 06: Status-Tagged, Loudly-Degrading Context Injection Summary

**`inject-context.py` now puts a D-11 bracket tag (`[SNAPSHOT 2026-03]`, `[STALE]`, `[PLAN-UNBUILT]`, `[AS-BUILT NOTED]`, `[HISTORICAL]`) on every non-current doc in both tiers. It re-applies discovery's `STATUS_EXCLUDE` as a second fence and runs against any tree with `--root DIR`. A doc that fails extraction is skipped with a stderr line naming the exception type and path, while the rest are still injected. Any other failure prints `Error: Context injection failed: <Type>: <msg> (doc: ...)`. Exit code stays 0 in every case.**

## Performance

- **Duration:** about 3 min
- **Started:** 2026-11-17T21:48:32Z
- **Completed:** 2026-11-17T21:51Z
- **Tasks:** 2
- **Files:** 1 modified

## Fixture-Tree Injected Block (abridged)

Command: `inject-context.py --root $T --stage 2 --agent dsp-agent --plugin O-ParametricEQ`. `$T` holds the five `rank-*.md` fixtures, indexed with `generate-resource-index.py --root`.

```
### MUST-READ (Primary Tier)
**Ranking fixture B: plugin-tagged** (relevance: 1.05) (verified: 2026-01-01, 320 days ago)
...
**Ranking fixture A: untagged** (relevance: 0.75) (verified: 2026-01-01, 320 days ago)
...
### Supplementary
- [SNAPSHOT 2026-03] **Ranking fixture 0: snapshot**: Discovery-ranking fixture with status snapshot. ... (verified: 2026-01-01, 320 days ago)
  _Path: research/rank-0-snapshot.md_
```

The output never mentions fixture C (needs-fix) or fixture D (superseded). stderr has only the three `Stale resource` warnings and no "failed".

## Failure-Test stderr

- **Per-doc skip** (rank-a overwritten with invalid UTF-8 after indexing). Exit 0; fixture B injected, fixture A absent:
  ```
  Warning: Context injection failed for research/rank-a-untagged.md: UnicodeDecodeError: 'utf-8' codec can't decode byte 0xff in position 0: invalid start byte — doc skipped
  ```
- **Outer failure** (`discover` monkeypatched to raise `RuntimeError('boom')`). Returns `""`:
  ```
  Error: Context injection failed: RuntimeError: boom (doc: n/a)
  ```
- **Second fence** (`discover` monkeypatched to return a needs-fix doc). The doc is not injected:
  ```
  Warning: Context injection failed: discovery returned excluded doc research/x.md (needs-fix) — dropped
  ```

## Accomplishments

- **Task 1 (tracer): status tags, `--root` and the second fence** (`bf5b7401`)
  - Added `STATUS_TAGS` and `def status_tag(result):`. It is used on the primary title line, on the supplementary mention line, and in the step-7 budget estimate, so the token count includes the tag.
  - Added `inject_context(..., root=None)`. With `root` set, `discover(manifest_path=root/.claude/resource-index.json)` is used and docs are read from `root`. Stage patterns still come from `PROJECT_ROOT`.
  - Added `extract_content(..., base=PROJECT_ROOT)` and the CLI flag `--root DIR`.
  - Second fence: right after `discover()` returns, any result whose status is in `_discover_module.STATUS_EXCLUDE` is dropped with a loud stderr line.
- **Task 2: loud graceful degradation** (`71ca471d`)
  - Step 6 wraps each `extract_content` call in `try/except Exception`. A failing doc is reported with its type and path and goes into neither tier.
  - The existing `OSError` handling for missing or unreadable files is unchanged. A decode error now reaches the per-doc handler instead of aborting the whole injection.
  - A `current_doc` tracker feeds the new outer message. `return ""` and exit 0 are kept. The old `Warning: Context injection failed: {e}` wording is removed.

## Task Commits

1. **Task 1 (tracer): status tags, --root and the second exclusion fence:** `bf5b7401` (feat)
2. **Task 2: loud graceful degradation (D-12):** `71ca471d` (feat, GREEN)

## Verification Results

- **Task 1 verifies:**
  - The fixture tree printed `tags ok` with rc 0 and no "failed" on stderr.
  - The unit check printed `status_tag ok`.
  - The real-tree smoke test has a `<research_context>` block and no "failed" text, and `check-research-corpus.sh` passed (rc 0).
- **Tracer gate** (end-of-phase mode, automated-only verify): re-ran the fixture verify after the commit and got `Tracer verified end-to-end — expanding`.
- **Task 2 verifies:** T2V1 = 0 and T2V2 = 0 (stderr shown above). The corpus check exited 0 with `PASS — 101 research docs, baseline 13, 88 indexed.`
- **Regression after Task 2:** the Task 1 fixture verify still prints `tags ok`. The real-tree smoke has its block, no "failed", and exit 0.
- **Acceptance greps after Task 2:**

  | Grep | Count | Expect |
  |---|---|---|
  | `def status_tag(result):` | 1 | >= 1 |
  | `STATUS_EXCLUDE` | 2 | >= 1 |
  | `SNAPSHOT` | 3 | >= 1 |
  | `--root` | 1 | >= 1 |
  | `status_tag(result)` | 4 (def + 3 call sites) | >= 3 |
  | `failed: {e}"` | 0 | == 0 |
  | `type(e).__name__` | 2 | >= 2 |
  | `doc skipped` | 1 | >= 1 |

- **Commit scope:** `git show --stat HEAD` listed only `.claude/scripts/inject-context.py` after both task commits.

## TDD Gate Compliance (Task 2)

- **RED:**
  - Test file: `test-degrade.sh` in the session scratchpad, a 3-case TAP script.
  - Ran against `bf5b7401`: `not ok 1`, `not ok 2`, `ok 3` (the control), exit 1.
  - Both target tests failed on their planned assertions. Test 1 failed because the decode error aborted the whole injection (stdout empty, stderr `Warning: Context injection failed: 'utf-8' codec ...`). Test 2 failed because stderr read `Warning: Context injection failed: boom`, with no type and no doc.
  - `gsd-tools check tdd-red-evidence` returned `RED_EVIDENCE_OK (target_test_failed)` for both targets.
  - The first classifier run returned `INVALID_RED (unexpected_green)` because the script exited 0 even when a case failed. After adding `exit ${FAIL:-0}`, the RED was recorded again. No result was edited.
- **GREEN:** 3/3 ok after `71ca471d`.
- **REFACTOR:** none.
- **No `test(26-06)` commit.** The plan's `files_modified` is `inject-context.py` only, so the test stayed in the scratchpad, as in 26-05 Task 3. Plan 26-07 adds the committed corpus checks.

## Decisions Made

See `key-decisions` in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

None. The plan's code changes were made as written.

**1. [Note] Commit guard on a protected branch.** Both commits went to `main`, as the orchestrator required (trunk-based project, shared checkout). The protected-branch FATAL in the generic step-0 guard was not applied. Before each commit I ran the root-pin guard, `git branch --show-current` and `git status --short`, and committed with an exact pathspec. Afterwards `git show --stat HEAD` listed only `inject-context.py` each time.

**2. [Note] RED test not committed.** See TDD Gate Compliance above.

**Total deviations:** 0 auto-fixed and 2 process notes.
**Impact:** None on scope or behaviour.

## Issues Encountered

None.

## Known Stubs

None.

## Threat Flags

None. `--root` reads a local path supplied by the caller, the same surface as discover's `--manifest` (T-26-18, accepted).

## User Setup Required

None.

## Next Phase Readiness

Ready for 26-07:
- `def status_tag(result):` exists as the self-test mutation token.
- `--root` lets CHECK 9 run injection on the fixture tree.
- Every injection failure path prints "Context injection failed", which the corpus check can grep.

## Self-Check: PASSED

- FOUND: `.claude/scripts/inject-context.py`
- FOUND commits: `bf5b7401` and `71ca471d` are both ancestors of HEAD (`git log 4b41c659..HEAD`).
- All acceptance criteria and plan `<verification>` commands were re-run after the final commit and passed.
