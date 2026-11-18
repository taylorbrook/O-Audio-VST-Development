# Phase 29: Correction Pass by Cluster - Pattern Map

**Mapped:** 2026-11-18
**Files analyzed:** 9 file classes (about 107 `research/` docs edited in place, 2 tooling files, 2 hubs, phase artifacts)
**Analogs found:** 8 / 9. The `## As Built` section and the Snapshot banner have no instance in the tree yet; the contract in `research/README.md` and CONTEXT.md `<specifics>` is the analog.

All analog paths below are git-tracked (`git ls-files` checked): `research/README.md`, `research/juce8-realtime-safety-traps.md`, `research/agpl-licensing-dependencies.md`, `.claude/scripts/research-lint-rules.yaml`, `.claude/scripts/check-research-corpus.sh`, `.claude/scripts/research-lint.py`, `.claude/scripts/verify-freshness.py`, `.claude/scripts/fixtures/research-validator-baseline.txt`, and the `.planning/phases/2[6-8]-*` files.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `.claude/scripts/research-lint-rules.yaml` (M, WR-05 / WR-06 caveats) | config (rule registry) | transform | itself, `iir-default-ctor` and `coeffs-make-rt` entries (grep `id: coeffs-make-rt`) | self |
| `.claude/scripts/check-research-corpus.sh` (M, new `--self-test` cases) | test/gate script | batch | itself, cases S22-S30 (grep `S22)`) | self |
| `research/juce8-realtime-safety-traps.md` (M, IN-08) | doc (hub) | — | itself, matrices under `rt-latency-int-cast` | self |
| `research/agpl-licensing-dependencies.md` (M, IN-03) | doc (hub) | — | itself, `lic-juce-security-releases` surfaces table | self |
| `.planning/phases/29-.../29-MANIFEST.md` (NEW) | config (ownership manifest) | batch | `research/juce8-realtime-safety-traps.md` matrix table form + `26-PATTERNS.md` File Classification table | role-match |
| `research/*.md` needs-fix / Category 1 docs (M, code fixes) | doc | transform | hub "Right" snippets + `research/README.md` §Corrected callout | exact |
| `research/*.md` non-current docs (M, frontmatter + banner + `## As Built`) | doc | transform | `research/README.md` §Frontmatter fields, §Status banner; CONTEXT `<specifics>` | partial (no As Built exists yet) |
| `.planning/phases/29-.../link-requests-<cluster>.md` (NEW) | config (handoff list) | batch | `.planning/phases/28-hub-docs/deferred-items.md` | role-match |
| `.planning/phases/27-*/27-REVIEW-DISPOSITION.md`, `28-hub-docs/28-REVIEW-DISPOSITION.md` (M) | config (disposition record) | — | themselves | self |
| `.claude/scripts/fixtures/research-validator-baseline.txt` (M, orchestrator only, shrink) | config/allowlist | — | itself | self |

## Pattern Assignments

### `.claude/scripts/research-lint-rules.yaml` (WR-05, WR-06)

**WR-06 site** (`iir-default-ctor`, grep `pattern: '(?i)before\s+prepare\s*\(|rt-iir-default-ctor'`):
```yaml
    caveat:
      pattern: '(?i)before\s+prepare\s*\(|rt-iir-default-ctor'
      window: 10
```
Problem (27-REVIEW WR-06): any line holding the anchor (plain link, hub `<a id>`, a line below the hit), case-insensitive, and any "before prepare(" in a contrary sentence downgrades; one callout clears every hit in the window. Fix must require a Corrected callout line (`> **Corrected <date>** — ... rt-iir-default-ctor`) case-sensitively, or the seeding note, and should not match a bare link. If the caveat engine only supports a regex + window, narrow the regex to the callout form `^> \*\*Corrected \d{4}-\d{2}-\d{2}\*\*.*#rt-iir-default-ctor\)` and drop `(?i)` on the anchor part.

**WR-05 site** (`coeffs-make-rt`, grep `id: coeffs-make-rt`):
```yaml
    caveat:
      pattern: '(?i)audio thread|allocat|message thread'
      window: 10
```
Fix: drop `audio thread` and `allocat`; keep a positive fix signal (e.g. `message thread`, `prepareToPlay`, or the `rt-coeffs-make-rt` Corrected callout form).

**Samples are the unit test** — every rule carries `samples: bad / good / caveat` blocks run by `research-lint.py --self-test` (`def self_test`, grep `def self_test(registry)`). Add the 27-REVIEW reproducers as `bad` samples so they must stay at warn:
```yaml
      bad:
        - |
          Trap: see [rt-iir-default-ctor](juce8-realtime-safety-traps.md#rt-iir-default-ctor).

          ```cpp
          juce::dsp::IIR::Filter<float> lowpass;
          ```
```
and for WR-05 the `processBlock` + `// audio thread: update the EQ every block` + `makePeakFilter` reproducer from 27-REVIEW.md §WR-05. Existing caveat samples (seeding note, Corrected callout) must still downgrade.

### `.claude/scripts/check-research-corpus.sh` (new self-test cases, D-35)

**Analog:** cases S22-S30 (grep `S22)`). Header rule (grep `RULE: a new CHECK`): every new behaviour gets a case; header line `S1-S30 must each exit non-zero` must be bumped.
```bash
        S22) MUT_OLD="      - 'getLatencySamples\(\)\s*(const\s*)?(noexcept\s*)?override'" MUT_NEW="      - 'zzzqqq-latency-override-broken'" \
                mutate "$t/$LINT_RULES" ;;
        ...
        S30) MUT_OLD='<a id="lic-pwyw"></a>' MUT_NEW=$'<a id="rt-latency-override"></a>\n### Duplicate anchor\n\n<a id="lic-pwyw"></a>' \
                mutate "$t/research/agpl-licensing-dependencies.md" ;;
        *) echo "    unknown self-test case $id" >&2; return 1 ;;
```
New S31 / S32: `MUT_OLD` = the new narrowed caveat pattern, `MUT_NEW` = the old wide pattern (re-widening must turn CHECK 12 red via the new bad samples). `mutate` refuses when `MUT_OLD` is absent ("MUTATION NOT APPLIED"), so copy the exact YAML line. Update the `S1-S30` header text and any case-list loop.

After the fix, re-run the `8f348be1` fixture proof (D-35): every Category 1 count ≥ audit.

### `research/juce8-realtime-safety-traps.md` (IN-08)

Matrix under `rt-setlatency-outside-processor` (grep `getOversamplingLatency\`) |`):
```markdown
| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| O-Bowed | fixed | unrecorded | `plugins/O-Bowed/Source/BowedStringVoice.h` (grep `getOversamplingLatency`) |
```
Change the four `fixed | unrecorded` rows to `n/a (pattern correct) | n/a` (27/28 REVIEW fix text). Keep every `<a id>` untouched (S28/S29 guard them). Status vocabulary elsewhere in the hub: `fixed` needs the fix visible in source.

### `research/agpl-licensing-dependencies.md` (IN-03)

Surfaces table (grep `| Surface | 8.0.17 item | Owners | Examples |`). Add a row in the same 4-column form, column header likely renamed to `Release item`:
```markdown
| Plugin state restore from the host (`getXmlFromBinary` in `setStateInformation`) | XmlDocument limits | all 49 plugins | `plugins/O-Bells/Source/PluginProcessor.cpp`, ... |
```
New row: String input surface → `8.0.16 String input` with owners from a `git grep` census and an as-of `<sha>` (date) stamp, matching the paragraph above the table (`As of \`97e45514\` (2026-11-18), \`git grep\` over ...`).

### `29-MANIFEST.md` (NEW, Plan 01)

No direct analog. Use the hub-matrix table style (pipe table, backticked paths, one row per subject) and the D-38 columns:
```markdown
| File | Cluster | Audit rows | Lint findings (E/W/I) | Proposed status | Edit types |
|---|---|---|---|---|---|
| `research/fft-artifact-prevention.md` | 1 | Cat1 #n | 1/0/0 | current | code-fix, banner-remove, stamp |
| `research/wavetable-synthesis-3d-geometry-prototypes/` | 2 | — | — | n/a | no edit |
```
Head it with "Frozen at `<sha>`" and the rule table from D-17. Lint counts from `python3 .claude/scripts/research-lint.py --json <out> research/` (per-file).

### Category 1 code fixes in `research/*.md` (D-01..D-04)

**Callout form** (`research/README.md` §Corrected callout, grep `Corrected 2026-11-17`):
```markdown
> **Corrected 2026-11-17** — the override was removed; `getLatencySamples()` is non-virtual in 8.0.15. See [rt-latency-override](juce8-realtime-safety-traps.md#rt-latency-override).
```
Em dash U+2014 only. Line directly above the corrected fence. Wrong code removed, no suppression.

**Source of the corrected lines:** the hub's `**Right:** Compiled against JUCE 8.0.15, 2026-11-18.` blocks (grep `^\*\*Right:\*\*` in `research/juce8-realtime-safety-traps.md`; anchors `rt-latency-override`, `rt-setlatency-outside-processor`, `rt-latency-int-cast`, `rt-oversampler-no-chunk`, `rt-drywet-default-ctor`, `rt-iir-default-ctor`, `rt-coeffs-make-rt`, `rt-smoothedvalue-reset-nan`).

**Worked target** — `research/fft-artifact-prevention.md` (grep `int getLatencySamples() const override`): two wrong overrides in one fence under `### Minimum Latency Calculation`. Replace with `setLatencySamples (fftSize);` inside `prepareToPlay` per the `rt-latency-override` Right block, callout above.

**Pointer form (D-01 rung 2)**: hub evidence-cell style, at most ~10 lines of excerpt:
```markdown
`plugins/O-Contrabass/Source/PluginProcessor.cpp` (grep `renderChunk`)
```

**Suppression form** (README §Suppressing, for correct-in-context code, D-05):
```markdown
<!-- research-lint: allow iir-default-ctor reason="coefficients assigned in prepare; ProcessorDuplicator path" -->
```
Own line, before the target; covers a whole fence when the next line opens one. Never inside a fence. Reason must say why the code is correct.

**Illustrative note (D-03):** one plain sentence after the fence, "This snippet is illustrative and was not compiled: <reason>."

### Frontmatter / banner / `## As Built` in non-current docs

**Frontmatter analog:** `research/juce8-realtime-safety-traps.md` lines 1-24 (field order: title, created, domain, type, keywords, summary, last_verified, juce_version, stages, agents, status). Field limits in README §Frontmatter fields (summary 10-500, stale_reason 10-300, keywords 3-20 `^[a-z0-9-]+$`, plugins `^O-[A-Za-z][A-Za-z0-9]*$`, superseded_by `research/<name>.md`). Line-level inserts only; never re-dump YAML.

Existing needs-fix frontmatter to replace (`research/fft-artifact-prevention.md`):
```yaml
status: needs-fix
stale_reason: "References deprecated API: getLatencySamples() const override (non-virtual in JUCE 8)"
```
`last_verified:` / `juce_version:` lines are inserted first, then `python3 .claude/scripts/verify-freshness.py <doc>` (never `--all`), only after the D-10 claim-check.

**Banner** (README §Status banner, grep `Status: Stale`): first non-blank line after the H1:
```markdown
> **Status: Stale** — written against JUCE 8.0.4. See [As built](#as-built).
```
Word = status capitalised, hyphens kept (`As-built-noted`, `Plan-unbuilt`, `Historical`, `Snapshot`, `Superseded`). Snapshot of record:
```markdown
> **Status: Snapshot** — market data as of 2026-03; prices and product lists are not refreshed. See [As built](#as-built).
```
Current targets lacking banners today: the 17 `status: needs-fix` docs (e.g. `research/dsp-click-prevention-debugging.md`, H1 `# DSP Click Prevention and Debugging Guide` with no banner) — they end `current` (banner absent) or get a banner matching their new status.

**`## As Built`** — last section, exact heading (CONTEXT `<specifics>`):
```markdown
## As Built

Verified 2026-11-18 at `16b6ddd5`.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-Orbit | shipped differently | 1.x.y, installed, not published | SAF VBAP, not equal-power + Haas | `plugins/O-Orbit/Source/DSP/VBAPRenderer.cpp` (grep `<token>`) | none |
```
Evidence cell copies the hub's `` `path` (grep `token`) `` form; open items cite memory slugs or `juce8-realtime-safety-traps.md#rt-...` matrix links.

**Trap entry (D-30)**, e.g. `## Known traps` in `research/cross-platform-webview-best-practices.md`:
```markdown
- **Symptom:** … **Rule:** … **Source:** (memory: `critical_webview2_runtime_gotchas_windows`), `plugins/<P>/Source/PluginEditor.cpp` (grep `withUserDataFolder`)
```
Hub-anchored trap (D-29): one sentence + `See [host-...](host-format-quirks.md#host-...)` / `[rt-smoothedvalue-reset-nan](juce8-realtime-safety-traps.md#rt-smoothedvalue-reset-nan)`.

**Volatile counts / pins (D-32, D-33):** copy the hub's as-of stamp form: `As of \`<sha>\` (<date>), from \`git grep\` over …` and `8.0.15 (\`.github/juce-version.txt\`)`.

### `link-requests-<cluster>.md` (NEW)

**Analog:** `.planning/phases/28-hub-docs/deferred-items.md`: title, one-line purpose, `## From <plan>` sections, numbered items each naming source doc, target, and why. Columns to carry per item: from doc + section · target doc (may not exist yet) · link text · reason · phase that owns it (33).

### Review disposition files (D-37)

**Analog/self:** `.planning/phases/27-corpus-contract-lint-baseline/27-REVIEW-DISPOSITION.md` YAML frontmatter:
```yaml
  - id: WR-05
    severity: warning
    disposition: open
```
→ `disposition: fixed` for WR-05/WR-06 (27) and IN-03/IN-08 (28); others `deferred` with "Phase 33". Also the table row form in 28-REVIEW-DISPOSITION.md (grep `| IN-03 | info | open |`): update both frontmatter and table.

## Shared Patterns

### Hub link targets (all spokes)
Anchor ids from `python3 .claude/scripts/research-lint.py --list-anchors`; links are `juce8-realtime-safety-traps.md#rt-…`, `agpl-licensing-dependencies.md#lic-…`, `host-format-quirks.md#host-…`. Ids are case-sensitive.

### Per-file acceptance (D-40)
```bash
python3 .claude/hooks/validators/validate-research-frontmatter.py   # per touched doc
python3 .claude/scripts/research-lint.py <owned files>
git grep -n -E '<rule token>' -- <owned files>                       # D-08 independent scan
```
Orchestrator only: `bash .claude/scripts/check-research-corpus.sh` (and `--self-test` after D-35), baseline shrink, index regen.

### Commit discipline
Path-scoped `git commit -- <files>`; `git status --short` re-check; never stage `.claude/agent-memory/*`, `.claude/compaction-snapshot.md`, `.planning/state.json`, `modules/registry.yaml`, `plugins/`. Check `git log 8f348be1..HEAD -- <doc>` before editing.

## No Analog Found

| File | Role | Data Flow | Reason |
|---|---|---|---|
| `## As Built` sections in `research/*.md` | doc section | — | No doc has one yet; use CONTEXT `<specifics>` shape + hub evidence-cell form |
| `29-MANIFEST.md` | ownership manifest | batch | First manifest in the milestone; table form borrowed from hub matrices |

## Metadata

**Analog search scope:** `research/`, `.claude/scripts/`, `.claude/hooks/validators/`, `.planning/phases/26-*`, `27-*`, `28-*`
**Files scanned:** ~15
**Pattern extraction date:** 2026-11-18
