# Phase 30: Promoted Plugin Research - Pattern Map

**Mapped:** 2026-11-19
**Files analyzed:** 11 (7 new research docs, 1 modified script, 1 new test script, 2 new phase artifacts)
**Analogs found:** 10 / 11 (no repo doc yet uses `promoted_from`, `## Sources` as the first `##`, or a `## Key numbers` table; the new docs combine the parts below)

All analogs are git-tracked (`git ls-files` checked).

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `research/adaptive-grain-length-extrema-sampling.md` (PROM-01) | doc, algorithm | transform (distillation) | `research/fm-phase-modulation-synthesis-o-simplefm.md` (type algorithm, As Built) + `research/juce8-realtime-safety-traps.md` (current, preamble rules) | role-match |
| `research/band-limited-grain-reader-mipmap-polyphase.md` (PROM-02) | doc, algorithm | transform | same | role-match |
| `research/spectral-diffusion-freeze.md` (PROM-03) | doc, algorithm | transform | same | role-match |
| `research/audio-rate-pulsar-grains.md` (PROM-04) | doc, algorithm | transform | same | role-match |
| `research/generative-spatial-trajectories.md` (PROM-05) | doc, algorithm, domain spatial-audio | transform | same | role-match |
| `research/grain-engine-module-as-built.md` (PROM-06) | doc, reference | transform | `research/juce8-realtime-safety-traps.md` (type reference, current) | exact (type/status) |
| `research/polyphonic-granular-instrument-design.md` (PROM-07) | doc, research-synthesis | transform | `research/o-tapestop-continuous-mode.md` (research-synthesis, 174 lines, As Built) | role-match |
| `.claude/scripts/check-research-corpus.sh` (new CHECK 14 + self-test S33) | test gate | batch | CHECK 13 block in the same file + self-test case table | exact |
| `.claude/scripts/tests/test-phase30-promotions.sh` | test | batch | `.claude/scripts/tests/test-phase29-corrections.sh` | exact |
| `.planning/phases/30-promoted-plugin-research/30-MANIFEST.md` | config/artifact | file-I/O | Phase 29 manifest-style artifacts | partial |
| `.planning/phases/30-promoted-plugin-research/30-LINK-REQUESTS.md` | artifact | file-I/O | `.planning/phases/29-correction-pass-by-cluster/29-LINK-REQUESTS.md` | exact (not read here; planner points the orchestrator at it) |

## Pattern Assignments

### PROM-01..05 docs (doc, algorithm)

**Frontmatter** — copy the record in 30-CONTEXT.md §specifics; field shape matches `research/juce8-realtime-safety-traps.md` lines 1-24 (current doc carrying `last_verified`, `juce_version: "8.0.15"`, `status: current`, no `stale_reason`, no banner):
```yaml
last_verified: 2026-11-18
juce_version: "8.0.15"
stages: [0, 2, 4]
agents: [dsp, research]
status: current
---
```
Differences for Phase 30: `stages: [2]`, add `plugins: [...]` (PLUGINS.md spelling) and `promoted_from: <path>@<PIN>` (schema `^[^@\s]+@[0-9a-f]{7,40}$`, `research/README.md` line 30). Do NOT copy `stale_reason` or the `> **Status: ...**` banner from o-tapestop (lines 21, 26) — those are for `as-built-noted`.

**Preamble rule bullets** (`research/juce8-realtime-safety-traps.md` lines 26-36): H1, then one-line imperative bullets, each self-contained, link form `[rt-x](juce8-realtime-safety-traps.md#rt-x)` when linking from another doc:
```markdown
# JUCE 8 real-time safety traps

- `getLatencySamples()` is non-virtual in JUCE 8; a processor reports its latency with `setLatencySamples()` in `prepareToPlay()`. See [rt-latency-override](#rt-latency-override).
- An oversampler is sized for the prepared block; split a longer host block into pieces no larger than that size. See [rt-oversampler-no-chunk](#rt-oversampler-no-chunk).
```
Precede the bullets with one sentence on what the technique is for (D-12). Bullets must not name plugins (D-13; preamble is body).

**`## Sources` position** — `research/fm-phase-modulation-synthesis-o-simplefm.md` line 26 puts `## Sources` first after H1 (but as a bullet list of external refs). Phase 30 uses a Path · Role table instead (30-CONTEXT §specifics), then the line `All paths read at \`<PIN>\`.`

**Trap link inside body** (fm doc line 33): one clause + hub link, no re-explanation:
```markdown
(process oversized host blocks in chunks of the prepared size: [rt-oversampler-no-chunk](juce8-realtime-safety-traps.md#rt-oversampler-no-chunk))
```

**`## As Built`** — last section. Copy `research/fm-phase-modulation-synthesis-o-simplefm.md` lines 248-267:
```markdown
## As Built

Verified 2026-11-18 at `6b5a4d5f`.

O-simpleFM is version 1.6.1 in `plugins/O-simpleFM/CMakeLists.txt`; the newest release tag is `O-simpleFM-v1.5.0`. ...

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| 6. Anti-aliasing stack | shipped differently | 1.6.1 | LUT operators, Carson index ceiling ... | `plugins/O-simpleFM/Source/FMVoice.h` (grep `computeIndexCeiling`) | none |
| 8. Voice architecture | shipped differently | 1.6.1 | ... | `plugins/O-simpleFM/Source/PluginProcessor.h` (grep `Synthesiser synth`) | voice steal allocates: [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
```
Rules carried: `Verified <date> at \`<PIN>\`.` first line; a version/tag sentence ("installed, not published" unless a `<Plugin>-vX.Y.Z` tag ≥ version — o-tapestop line 158 is the wording model); "Where it lives" = repo path + `(grep \`token\`)`, never line numbers; Status vocabulary: `shipped`, `shipped as written`, `shipped differently`, `not built`.

**Key numbers table** — no analog; use D-17 columns verbatim: `| Quantity | Value | Conditions | Source | Kind |`, Kind ∈ `measured as built` / `prototype` / `derived`.

**Citation forms** (`research/README.md` §Citations, lines 127-150): memory `(memory: \`slug\`)`; repo paths backticked, repo-relative, exact case, must resolve (lint `repo-path-missing` — hence no sibling Phase 30 links in wave 2, D-37); external `(URL, fetched YYYY-MM-DD)`; else `[UNVERIFIED]`. Nielsen citation (PROM-01) uses the external form plus "DOI: none assigned (DAFx archive checked `<date>`)" if none.

**Stamping** (README §Staleness): insert `last_verified:` and `juce_version:` lines first, then `python3 .claude/scripts/verify-freshness.py research/<doc>.md`; never `--all`, never hand-edit.

---

### `research/grain-engine-module-as-built.md` (PROM-06, reference)

**Analog:** `research/juce8-realtime-safety-traps.md` — `type: reference`, `status: current`, preamble bullets each pointing at a section, then a "how verified" section (line 38 shows the as-of stamp form: "As of `44edf18a` (`2026-11-18`) the pin is 8.0.15"). Class names allowed in body (D-14). Adoption table (D-31) columns: Plugin · version at pin · headers included · stays plugin-local and why · module version; same "Where it lives (grep token)" convention as As Built. `BandlimitedReader` = short summary + link to PROM-02 (added in wave 3).

---

### `research/polyphonic-granular-instrument-design.md` (PROM-07, research-synthesis)

**Analog:** `research/o-tapestop-continuous-mode.md` (174 lines). Copy: frontmatter keyword list style (lines 6-15), As Built block (lines 152-174) including the versions/tags sentence:
```markdown
Versions come from `plugins/O-Tapestop/CMakeLists.txt` (1.7.3) and `CHANGELOG.md`. The newest tag is `O-Tapestop-v1.7.1`, so 1.7.2 and 1.7.3 are installed, not published.
```
Do not copy its `as-built-noted` status, banner, or body line-number references (line 156 shows why they are banned). Body uses "the live-input engine" / "the sample-based instrument" (D-14). Comparison table of the two designs: plain Markdown table.

---

### `.claude/scripts/check-research-corpus.sh` (new CHECK 14 + self-test case)

**Analog:** CHECK 13 block, same file lines 1659-1745, and header comment lines 91-99.

**Header doc comment** (add after CHECK 13 description, line ~99) and update "S1-S32" (line 106) to the new count.

**Check body shape** (lines 1671-1745): run inline `python3 - <args> > "$WORK/c14.out" 2>&1 <<'PY' || C14_RC=$?`, print problems, final `print(f"checked {n}")`, `sys.exit(1 if problems else 0)`; then
```bash
if [ "$C13_RC" -ne 0 ]; then
    fail_check "CHECK 13 (hub anchors): ... Problems:
$(grep -v '^checked ' "$WORK/c13.out" | sed 's/^/    /')"
fi
C13_COUNT="$(sed -n 's/^checked //p' "$WORK/c13.out" 2>/dev/null || true)"
echo -e "${YELLOW}${TAG} CHECK 13: ${C13_COUNT:-0} reserved anchors, ...${NC}"
```
Doc walk to copy (lines 1694-1699): `os.walk(os.path.join(root, "research"))`, skip `README.md`, sorted relpaths. Parse frontmatter `promoted_from`, split on the last `@`, run `git -C <git root> cat-file -e <sha>:<path>`.

**Self-test trap:** the self-test copies `research/` into a non-git mktemp tree (lines 245-267, `cp -R "$REPO_ROOT/research" "$dest/research"`). CHECK 14 must resolve objects against the real repo's git dir (e.g. `git --git-dir="$REAL_GIT_DIR"` captured once, or `GIT_DIR` env), not the copy, or S0 goes red. Also `REPO_ROOT` (line 140) points at the copy during the inner run.

**Self-test case** (lines 340-395 case table, 454-485 run list): either a doc mutation (needs a doc with `promoted_from` in the copy — none exists before wave 2, so add a temp-dir fixture per D-06, under `.claude/scripts/fixtures/`, which the self-test copies at line 256) or a script mutation like S13/S16:
```bash
S33) MUT_OLD='<unique token in CHECK 14>' MUT_NEW='<vacuous form>' \
        mutate "$t/.claude/scripts/check-research-corpus.sh" ;;
...
run_case S33 "CHECK 14 (promoted_from resolves)"
```
Token must match exactly once (MUTATION NOT APPLIED otherwise). Lone-editor rule D-42: `git log` check before editing.

---

### `.claude/scripts/tests/test-phase30-promotions.sh`

**Analog:** `.claude/scripts/tests/test-phase29-corrections.sh`

**Wrapper + helpers** (lines 1-25):
```bash
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
cd "$ROOT" || exit 1
exec python3 -I - "$ROOT" <<'PY'
import re, sys, os, subprocess, tempfile, csv
root = sys.argv[1]; os.chdir(root)
fails = 0
def case(name, probs):
    global fails
    if probs: fails += 1; print("FAIL " + name + "  " + str(probs)[:400])
    else: print("PASS " + name)
def negctl(name, probs):
    global fails
    if probs: print("PASS NEGCTL " + name)
    else: fails += 1; print("FAIL NEGCTL " + name + "  mutation not detected: check is vacuous")
def read(p): return open(p, encoding="utf-8").read()
```
**Frontmatter status reader + As Built check** (lines 130-142):
```python
def status(t):
    m = re.match(r'---\n(.*?)\n---\n', t, re.S)
    ...
def asbuilt_bad(items):
    return [p for p, t in items if ... not re.search(r'(?m)^## As Built\b', t)]
```
Adapt: last `##` must be `## As Built`, followed by a `Verified … at` line. **Vacuity guard** (line 141): `if noncur == 0: p.append("... vacuous")` — add the same for each class (e.g. zero docs found). **Negctl pattern** (lines 78-93): mutate an in-memory copy, call the same function, `negctl(...)`. **Footer** (last 3 lines): `print("PASS" if fails == 0 else "FAILED: %d assertion(s)" % fails)`, `sys.exit(1 if fails else 0)`.

Nielsen overlap (D-28): print "skipped" when the local file is absent; negctl builds its planted fixture inside `tempfile.mkdtemp()`, prints counts and doc line numbers only. Phase commits are found by `(30-NN)` subject scope (D-41).

## Shared Patterns

### No line numbers, grep tokens instead
**Source:** fm doc As Built (lines 254-267), README §Citations "add a grep token". **Apply to:** all seven docs, Sources and As Built.

### Hub links, not re-explanations
**Source:** fm doc line 33 and line 262 Open items cell. **Apply to:** any RT/host/licence trap mention; anchors from `python3 .claude/scripts/research-lint.py --list-anchors`.

### Per-file acceptance (D-39)
`python3 .claude/scripts/research-lint.py research/<file>.md` 0 unsuppressed errors + validator + independent `git grep` + `wc -l` + `git cat-file -e`. Full `check-research-corpus.sh` only in wave 3.

### Path-scoped commits
`git commit -- research/<file>.md`; never stage the index/issues files, `.claude/` wholesale, `nielsen-dafx26.txt`, any `gate-report.json`, `modules/registry.yaml`.

## No Analog Found

| File / part | Role | Reason |
|---|---|---|
| `promoted_from` frontmatter in any doc | frontmatter | field defined in README line 30 and schema, used by no doc yet |
| `## Key numbers` table | doc section | no existing doc; use D-17 columns |
| `30-MANIFEST.md` | artifact | shape is defined by D-36 (per doc: file, primary, sources in/out, versions + tags at pin, skipped untracked) |

## Metadata

**Analog search scope:** `research/*.md` (frontmatter status/type, `## As Built` presence), `.claude/scripts/check-research-corpus.sh`, `.claude/scripts/tests/`, `research/README.md`
**Files scanned:** ~55
**Pattern extraction date:** 2026-11-19
