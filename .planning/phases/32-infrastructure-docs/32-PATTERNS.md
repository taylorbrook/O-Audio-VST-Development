# Phase 32: Infrastructure Docs - Pattern Map

**Mapped:** 2026-11-21
**Files analyzed:** 9 (6 research docs, 1 test script, 2 phase artefacts)
**Analogs found:** 9 / 9 (all analogs verified git-tracked)

## File Classification

| New File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `research/ci-signing-notarization.md` (INFRA-01) | doc (link-map reference) | transform (memory + workflows -> map) | `research/host-format-quirks.md` (rule bullets + per-entry map) | role-match |
| `research/test-gate-map.md` (INFRA-02) | doc (table reference) | transform (memory slugs -> rows) | `research/host-format-quirks.md` § "Related traps (memory only)" + `31-LINK-REQUESTS.md` table form | role-match |
| `research/preset-state-migration.md` (INFRA-03) | doc (reference + As Built) | transform | `research/additive-synthesis-partial-bank.md` (Phase 31 skeleton: preamble, Sources first, As Built last) | exact (skeleton) |
| `research/i18n-fr-localization.md` (INFRA-04) | doc (reference + As Built) | transform | `research/i18n-zh-hans-localization.md` (topic) + `additive-synthesis-partial-bank.md` (skeleton) | exact (topic counterpart) |
| `research/juce9-clap-evaluation.md` (INFRA-05) | doc (research/evaluation) | external fetch + git grep counts | `research/agpl-licensing-dependencies.md` § "Security releases" (fetched-upstream facts, deferred maintainer decision) | role-match |
| `research/accessibility-webview-editors.md` (INFRA-06) | doc (stub) | census + external | `research/README.md` banner/callout form; `agpl-licensing-dependencies.md` "How this hub is sourced" as-of form | partial |
| `.claude/scripts/tests/test-phase32-infra-docs.sh` | test (phase gate) | batch, read-only | `.claude/scripts/tests/test-phase31-gap-docs.sh` (+ `-mutations.sh`) | exact |
| `.planning/phases/32-infrastructure-docs/32-MANIFEST.md` | config (pin + source list) | file-I/O at PIN | `.planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md` | exact |
| `.planning/phases/32-infrastructure-docs/32-LINK-REQUESTS.md` | config (Phase 33 handoff) | batch | `.planning/phases/31-dsp-technique-gap-docs/31-LINK-REQUESTS.md` | exact |

## Pattern Assignments

### Shared doc skeleton (all six research docs) — analog `research/additive-synthesis-partial-bank.md`

**Frontmatter** (lines 1-15) — copy key order; set domain/type/status per CONTEXT D-01 table; `juce_version` only for INFRA-03/-05 (D-03); `plugins:` optional for these docs:
```yaml
---
title: "Additive synthesis with a band-limited sine partial bank, as built"
created: 2026-11-20
last_verified: 2026-11-20
juce_version: "8.0.15"
summary: "<core rule in one sentence>"
domain: dsp
type: algorithm
keywords: [additive-synthesis, partial-bank, ...]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Bells, O-simpleAdditive]
---
```
Note: `last_verified` / `juce_version` inserted then stamped by `verify-freshness.py <doc>` (never `--all`).

**Preamble** (lines 17-25): H1, one purpose sentence, then 4-8 self-contained rule bullets, no `##` before Sources:
```markdown
# Additive synthesis with a band-limited sine partial bank, as built

Additive synthesis builds a tone as a sum of sine partials, ...

- Decide for every partial whether it can reach half the sample rate, and leave it out before the sum if it can; ...
- Start every partial at phase zero on a new note ...
```
Hub-style bullets ending in an anchor link (for INFRA-01/02 map docs) — `research/host-format-quirks.md` lines 26-33:
```markdown
- After an AU reinstall, kill the registrar and clear the AU caches; Logic's per-version I/O cache survives that and needs a version bump. See [host-au-cache](#host-au-cache) and [host-logic-au-io-config-cache](#host-logic-au-io-config-cache).
```

**`## Sources` as first `##`** (lines 26-36+): `| Path | Role |` table, one backticked path per row, memory rows exactly `` (memory: `<slug>`) `` with role `memory slug` (see test regex `MEM_CELL_RE`, test-phase31 line 195), external rows carry `fetched <yyyy-mm-dd>` or `[UNVERIFIED]`, closing line `All paths read at `<PIN>`.`:
```markdown
## Sources

| Path | Role |
|---|---|
| `plugins/O-simpleAdditive/Source/AdditiveVoice.h` | shipped code |
| `plugins/O-simpleAdditive/CHANGELOG.md` | CHANGELOG |
| (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`) | memory slug |
```
Phase 32 roles per D-02: enforcing file / script / workflow / module / memory slug / external (+ `JUCE 8.0.15 source` for `modules/juce_...` paths, per test-phase31 `NONREPO_ROLES` line 193).

**`## As Built`** (INFRA-03, INFRA-04 only, last `##`) — lines 196-206:
```markdown
## As Built

Verified 2026-11-20 at `a938612e01d3`.

<prose paragraph: versions at pin, history from CHANGELOGs>

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-simpleAdditive (table voice, ...) | shipped | 1.4.3 (installed, not published; newest tag O-simpleAdditive-v1.4.1) | ... | `plugins/O-simpleAdditive/Source/AdditiveVoice.h` (grep `scanSmoothed.reset (sr, 0.02);`) | ... |
```
Citation form: path + `(grep \`token\`)`, never line numbers (28 D-04).

**Linking hubs, one sentence** — anchor form from `research/agpl-licensing-dependencies.md` line 33/200:
```markdown
- JUCE 8.0.16 hardens String input and 8.0.17 hardens XML, ...; the pin stays 8.0.15, a deferred decision owned by the maintainer. See [lic-juce-security-releases](agpl-licensing-dependencies.md#lic-juce-security-releases).
```
Use for INFRA-01 (D-07), INFRA-03 (D-16), INFRA-05 (D-23 `lic-` anchors).

**As-of stamp form** — `agpl-licensing-dependencies.md` line 37:
```markdown
- **As of.** Repo facts are as of `5d7577c8` (2026-11-18) unless a section names another commit.
```
Use for volatile facts in INFRA-01 (runner image, action versions), INFRA-04 language count, INFRA-05 grep counts, INFRA-06 census.

---

### `research/ci-signing-notarization.md` (INFRA-01)
**Analog:** `research/host-format-quirks.md` (section-per-family hub, lines 39-313). Organise `##`/`###` by the D-05 failure families; each entry = Rule line · **Enforced by** `<workflow path>` (grep `<token>`) · **Memory** `<slug>` (CONTEXT "Specifics" entry shape). No As Built. Hygiene grep (D-06) is asserted by the test script, not the doc.

### `research/test-gate-map.md` (INFRA-02)
**Analog:** table form of `31-LINK-REQUESTS.md` Part 1 (one row per item, never merged) with the CONTEXT row of record:
```markdown
| Gate type | Rule | Memory | Enforced by |
|---|---|---|---|
| Click / κ | Use local 5 ms-frame κ; a whole-window κ misses level-changing events. | `pattern_click_kappa_masked_by_level_change` | manual / plan-level |
```
Row source = links inside memory sub-indexes (format: `[text](<slug>.md)`), e.g. `index_dsp_gate_design.md`:
```markdown
- Goldens: [.sha256 only](pattern_golden_tracked_as_checksum_only.md); [re-anchor, never re-record](pattern_reanchor_cross_version_digest_probe.md); ...
```
Extract slugs with `grep -o '([a-z0-9_]*\.md)'` over the four `index_*.md` files plus MEMORY.md § "Testing Patterns".

### `research/preset-state-migration.md` (INFRA-03)
**Analog:** Phase 31 skeleton above. Cite `modules/*/preset-manager/{README.md,module.yaml,...}` with grep tokens. As Built: consumer count from plugin `CMakeLists.txt` (`git grep` at PIN), not registry `used_by`.

### `research/i18n-fr-localization.md` (INFRA-04)
**Analog:** `research/i18n-zh-hans-localization.md` — section topics to pair with (§3 Fonts, §4 Width geometry, §5 Schema and runtime, §6 Translation production/review, §7 Repo-specific pitfalls). Do NOT copy its shape wholesale: zh-Hans has `status: as-built-noted` + banner, Sources/As Built at the end, and file:line evidence — all forbidden here. FR doc: `status: current`, no banner, Sources first, As Built last, link `[i18n-zh-hans-localization](i18n-zh-hans-localization.md)` for shared system.

### `research/juce9-clap-evaluation.md` (INFRA-05)
**Analog:** `research/agpl-licensing-dependencies.md` § "Security releases" lines 198-206 — upstream facts in a table, each with fetch date, "facts from the tags", maintainer-owned deferred decision:
```markdown
**The releases** (GitHub release notes at each tag, fetched 2026-11-18; facts from the tags, never from JUCE's default branch, ...):

| Release | Published | What it hardens |
|---|---|---|
```
Migration-cost table rows: risk surface · `git grep -c` count at PIN · token. Ends body with `## Verdict` ("Verdict: no migration this milestone. Owner: maintainer. Revisit when: …").

### `research/accessibility-webview-editors.md` (INFRA-06)
**Analog:** `research/README.md` lines 55-75 (banner form). Banner lint compares Word to `status`, so `> **Status: Stub** — ...` will be rejected for `status: current` ("A doc whose `status` is absent or `current` carries no banner"). Expect the D-24 fallback: plain bold first line, e.g. `**Stub: current state and open questions only; no assistive-technology testing has been run.**` — report it. Ends with `## Open questions`, `## Next step: VoiceOver / Narrator probe`.

---

### `.claude/scripts/tests/test-phase32-infra-docs.sh`
**Analog:** `.claude/scripts/tests/test-phase31-gap-docs.sh` (1303 lines) + `test-phase31-gap-docs-mutations.sh` (161 lines).

**Header contract** (lines 1-58): usage, `WHAT IT CLAIMS` (A1..An per D-29), `WHAT IT DOES NOT CLAIM`, read-only/temp/exit-code statement.

**Bash-to-python shell** (lines 59-66):
```bash
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
cd "$ROOT" || exit 1
exec python3 -I - "$ROOT" "$@" <<'PY'
import atexit, contextlib, hashlib, os, re, shutil, subprocess, sys, tempfile
import yaml
```
(The mutations sweep depends on this exact `exec python3 -I - "$ROOT" "$@" <<'PY'` line and a closing bare `PY` line.)

**Case / negative-control helpers** (lines ~72-110): copy `case(name, probs)`, `norm_problem`, `negctl(name, base_probs, mut_probs, expect)`, `not_applied`, `skip`, `usage`. Each assertion is a pure function returning a problem list; NEGCTL mutates a synthetic doc and expects a new problem substring.

**Memory row regex** (line 195): `MEM_CELL_RE = re.compile(r"(?:^\(memory: \x60[A-Za-z0-9][A-Za-z0-9_-]*\x60\)$)")`

**Commit-scope assertion** (lines 600-628, `a7` / `a7_log`): reuse; change `PHASE_SUBJ_RE` to `(32[-NN])`, `ELEVEN` -> the six docs, keep bans (`plugins/`, `modules/`, `.claude/agent-memory/`, compaction-snapshot, state.json, `nielsen-dafx26.txt`, `gate-report.json`) and **add `.github/`** (D-29). Run every git call with `GIT_*` stripped from env.

**D-12 slug resolution (new):** memory dir is outside the repo: `~/.claude/projects/-Users-taylorbrook-Dev-VST-development/memory/` (347 files). A slug resolves iff `<memdir>/<slug>.md` exists. Resolve by filename, not frontmatter `name:` (frontmatter uses hyphens, e.g. `name: index-dsp-gate-design` for `index_dsp_gate_design.md`). Derive memdir from `os.path.expanduser` + ROOT with `/` -> `-`; SKIP (not PASS) if the dir is absent (CI). NEGCTL: an invented slug must FAIL.

**D-13 8-word no-copy (new):** for each INFRA-02 row, tokenise Rule cell and `<slug>.md` body (lowercase, `\w+`), FAIL on any shared 8-gram. NEGCTL: paste 8 consecutive words from a real memory file into a synthetic row.

**D-06 secrets grep (new):** regexes `\b[A-Z0-9]{10}\b` (team-ID shape; scope to avoid false hits on all-caps words — require a digit), `Developer ID Application:`, `[\w.+-]+@[\w-]+\.\w+`. NEGCTL each.

**Mutation sweep:** clone `test-phase31-gap-docs-mutations.sh` with `GATE` pointing at the phase-32 script (Set A = each `p.append(` -> `pass`; Set B literals to be re-listed).

---

### `32-MANIFEST.md`
**Analog:** `31-MANIFEST.md` lines 1-15:
```markdown
# Phase 31 Manifest

PIN: `a938612e01d3`

Pinned 2026-11-20 with `git rev-parse --short=12 HEAD` before any Phase 31 execution commit. Every source is read at the PIN; only tracked files are sources (D-21).

## Docs

| Req | File | Profile | Type | Plan(s) | Target lines |
```
The test script reads PIN from this line format. Add a `## Skipped` section (untracked/modified files from `git status --porcelain`) and per-doc `## Sources: <req>` lists; INFRA-02 slug list here or in plan SUMMARY (D-12).

### `32-LINK-REQUESTS.md`
**Analog:** `31-LINK-REQUESTS.md` lines 1-8 — intro stating "owned by Phase 33; nothing applied", Part 1 See-also table:
```markdown
| # | From doc · section | Target doc | Link text | Reason | Source plan |
|---|---|---|---|---|---|
| 1 | `dynamics-processing-compression-limiting.md` · 10.1 Crossover Filter Design | `research/linkwitz-riley-multiband-crossovers.md` | linkwitz-riley-multiband-crossovers | ... | 31-02 |
```
Part 2 contradictions (memory vs code), Part 3 tooling requests. Must include zh-Hans -> FR back-link (D-18) and README hub-table rows.

## Shared Patterns

- **Citation:** backticked repo path + `(grep \`token\`)`; no file:line (test A2 forms). Memory by slug only, never path, never copied.
- **Externals:** every URL line carries `fetched <yyyy-mm-dd>` or `[UNVERIFIED]`, and the URL appears in the Sources table (test-phase31 A5).
- **Commits:** one per doc, `git add research/<f>.md && git commit -- research/<f>.md`, subject `(32-NN)`.
- **Gate trust:** every new zero needs a negative control (`pattern_new_lint_zero_must_agree_with_independent_scan`).

## No Analog Found

| File / feature | Reason |
|---|---|
| INFRA-06 stub callout for `status: current` | README banner form forbids banners on `current`; use the D-24 fallback |
| D-12 / D-13 assertions | No prior script reads the memory dir; designed above from file layout |

## Metadata

**Search scope:** `research/`, `.planning/phases/31-*`, `.claude/scripts/tests/`, memory dir
**Files scanned:** ~12
