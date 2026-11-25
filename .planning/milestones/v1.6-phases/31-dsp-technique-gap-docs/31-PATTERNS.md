# Phase 31: DSP Technique Gap Docs - Pattern Map

**Mapped:** 2026-11-20
**Files analyzed:** 13 (11 new research docs, 1 new test script, 1 new manifest). The orchestrator also writes `31-LINK-REQUESTS.md`; its analog is `29-LINK-REQUESTS.md` / `30-LINK-REQUESTS.md`, unchanged from Phase 30.
**Analogs found:** 13 / 13. Every analog is git-tracked (`git ls-files` checked): `research/spectral-diffusion-freeze.md`, `research/grain-engine-module-as-built.md`, `research/polyphonic-granular-instrument-design.md`, `.claude/scripts/tests/test-phase30-promotions.sh`, `.planning/phases/30-promoted-plugin-research/30-MANIFEST.md`.

## File Classification

| New File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `research/linkwitz-riley-multiband-crossovers.md` (DSP-01a) | doc, algorithm | transform (code → doc) | `research/spectral-diffusion-freeze.md` | exact skeleton, + `## Alternatives not built` |
| `research/sidechain-routing-and-detector-filtering.md` (DSP-01b) | doc, algorithm | transform | same | exact skeleton, multi-plugin As Built |
| `research/mid-side-processing.md` (DSP-01c) | doc, algorithm | transform | same + `grain-engine-module-as-built.md` (multi-plugin As Built) | exact skeleton |
| `research/virtual-analog-oscillators-polyblep.md` (DSP-02) | doc, algorithm | transform | `spectral-diffusion-freeze.md` | exact skeleton |
| `research/subtractive-filters-zdf-svf.md` (DSP-03) | doc, algorithm | transform | same | exact skeleton, + Alternatives (ladder) |
| `research/additive-synthesis-partial-bank.md` (DSP-04) | doc, algorithm | transform | same | exact skeleton |
| `research/sampler-beatmaker-design.md` (DSP-05) | doc, algorithm or reference | transform | same + `polyphonic-granular-instrument-design.md` (multi-design, digest-fed) | role-match |
| `research/voice-allocation-rt-safe-stealing.md` (DSP-06) | doc, algorithm or reference | transform | `grain-engine-module-as-built.md` (class names in body, adoption-style table) + `polyphonic-granular-instrument-design.md` `## Comparison` table | role-match |
| `research/metering-ballistics-true-peak.md` (DSP-07) | doc, algorithm (as-built survey) | transform | `spectral-diffusion-freeze.md` + `grain-engine-module-as-built.md` multi-plugin version block | role-match |
| `research/analog-eq-modelling.md` (DSP-08) | doc, algorithm | transform | `spectral-diffusion-freeze.md`; `## Module variant` table has no exact analog (use the `## Comparison` table form from `polyphonic-granular-instrument-design.md`) | role-match |
| `research/karplus-strong-simple-physical-models.md` (DSP-09) | doc, algorithm | transform | `spectral-diffusion-freeze.md` | exact skeleton |
| `.claude/scripts/tests/test-phase31-gap-docs.sh` | test | batch (read-only git + file reads) | `.claude/scripts/tests/test-phase30-promotions.sh` (694 lines) | exact |
| `.planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md` | artifact | file-I/O (git at PIN) | `.planning/phases/30-promoted-plugin-research/30-MANIFEST.md` (363 lines) | exact, + verified/dropped and lead-correction tables |

## Pattern Assignments

### All eleven docs (doc, algorithm): skeleton

**Analog:** `research/spectral-diffusion-freeze.md` (206 lines; headings at lines 28 Sources, 50 Problem, 54 Algorithm, 139 Key numbers, 158 How it was verified, 171 Pitfalls, 183 As Built). This is the D-12 order minus the optional sections.

**Frontmatter** (lines 1-15). Copy the shape, drop `promoted_from` (D-16), list every verified plugin (D-05). Key order at writing time: `title, created, summary, domain, type, keywords, stages, agents, status, plugins`; `last_verified` / `juce_version` are inserted just before stamping with `verify-freshness.py research/<f>.md`.
```yaml
---
title: "Spectral diffusion freeze: averaged magnitudes and phase diffusion"
created: 2026-11-19
last_verified: 2026-11-19
juce_version: "8.0.15"
summary: "Freeze an STFT spectrum by RMS-averaging ... as built, a half-compensating makeup (+3.67 dB at full diffusion) keeps ... within 2.4 dB ... (8192-point frames, 4x overlap)."
domain: dsp
type: algorithm
keywords: [spectral-freeze, stft, phase-vocoder, ...]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Freeze]
promoted_from: ...   # DO NOT COPY (D-16)
---
```
`summary` model: core rule + headline as-built number with its conditions in parentheses.

**Preamble** (lines 17-26): H1, one sentence on what the technique is for, then 3-6 standalone imperative bullets. No plugin names (body, D-13).
```markdown
# Spectral diffusion freeze: averaged magnitudes and phase diffusion

A spectral freeze holds a sound's spectrum indefinitely; the diffusion amount runs it from a locked, tonal hold to a smooth wash while the level moves by less than 2.5 dB.

- Average power, not magnitude: the averaged magnitude is sqrt(mean of |X|² over the newest N frames), so frozen noise keeps its level ...
- Key every random draw on a hop or engage counter, never on the host block, so a render is a function of seed, input and parameters only.
```

**`## Sources`** (lines 28-48), first `##`, Path · Role table then the PIN line:
```markdown
## Sources

| Path | Role |
|---|---|
| `plugins/O-Freeze/Source/SpectralFreeze.h` | shipped code |
| `modules/synthesis/grain-engine/cpp/CounterRng.h` | module header |
| `plugins/O-Freeze/tests/spectral/gate.py` | shipped code (test) |
| `plugins/O-Freeze/CHANGELOG.md` | changelog |
| `plugins/O-Freeze/CMakeLists.txt` | cmake |

All paths read at `0c90353905f2`.
```
Phase 31 differences: no `research (primary)` row; Role vocabulary per D-12 is `shipped code / module README / plugin research / CHANGELOG / memory slug / external`. Every backticked path must resolve at PIN (test A2 + lint `repo-path-missing`), so take paths from `31-MANIFEST.md`, never from CONTEXT (e.g. O-MBC headers are under `Source/DSP/`). Memory-slug and external rows: decide in Plan 01 whether they go in the table (the A2 resolver would reject a non-path cell if backticked); safest form is to leave slugs/URLs unbackticked in column 1 or cite them in-body only.

**`## Problem`** (lines 50-52): one paragraph; ends with the one-sentence theory link into an existing doc (D-14 model):
```markdown
General freeze approaches and the plain random-phase freeze are covered in [freeze-spectral-freeze-effects](freeze-spectral-freeze-effects.md); this doc records one built design and its numbers.
```
Use the same sentence form for `dynamics-processing-compression-limiting`, `parametric-eq-filter-design`, `wavetable-synthesis-comprehensive`, `gain-staging-metering-loudness-textbook-research`, `physical-modeling-research-agent-3-physical-modelling-optimization`, `bow-string-friction-models`.

**`## Algorithm`** (lines 54-137): opens with a `Notation:` line, then `###` subsections. Excerpts: verbatim ≤ ~15 lines at PIN with repo path + grep token, or labelled pseudocode (D-22). Never excerpt the O-MBC `IIR::Filter` member declarations or the `IIR::Coefficients<float>::make*` prepare code (lint `iir-default-ctor`, `coeffs-make-rt`).

**`## Key numbers`** (lines 139-156):
```markdown
| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Frame / hop / bins | 8192 / 2048 / 4097 | periodic Hann × Hann, overlap-add × 1/1.5 | shipped code, grep `static constexpr int kHop = kSize / 4` | measured as built |
| Capture lag | 0 to H − 1 = 2047 written samples (up to 42.7 ms) | rolling capture; ... 48 kHz | shipped code, grep `analysisCountdown = kHop` | derived |
| Level over β 0 → 1 re β = 0 | chord 0 to −2.40 dB, ... | 48 kHz steady RMS, ... limit ±3 dB | VERIFICATION, other requirements | measured as built |
```
≥ 4 rows; Kind ∈ `measured as built` / `derived` / `prototype`; Source is never external (D-11). Source cell names the kind of source + grep token, no plugin name needed there (but it is a body section: keep plugin names out — "shipped code, grep `…`" form).

**`## How it was verified`** (lines 158-169): bold-lead bullets, each gate = stimulus, threshold, control. Opens with "Gates are described, not re-run here."
```markdown
- **Block-size null.** Four spectral configurations (...) at blocks 32 / 441 / 7 against 512 ... Threshold −120 dBFS peak; every row came out bit-exact. Controls: the frozen section must carry signal, and six seeds per configuration must render pairwise distinct, so a dead RNG cannot pass.
```

**`## Alternatives not built`** (new, optional; DSP-01a, -03, -05, -06/D-19, -07, -08, -09): no in-repo analog. Use the Pitfalls bold-lead bullet form, one paragraph per alternative, each with `(URL, fetched YYYY-MM-DD)` or `[UNVERIFIED]` (README §Citations). Sits between `## How it was verified` and `## Pitfalls`.

**`## Pitfalls`** (lines 171-181): bold-lead one-sentence title, then cause + fix.
```markdown
- **A null floor above the control's residue.** A one-ulp perturbation can land below −140 dBFS on some renders. When the claim is "unchanged", require exact equality; a dB floor lets part of a real change through.
```
Trap mentions: one clause + hub link, e.g. `[rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser)`, `[host-au-unrouted-sidechain-silence](host-format-quirks.md#host-au-unrouted-sidechain-silence)`. Memory by slug: `(memory: \`pattern_sc_filter_needs_nyquist_clamp\`)`.

**`## As Built`** (lines 183-206), last section:
```markdown
## As Built

Verified 2026-11-19 at `0c90353905f2`.

O-Freeze is 2.9.2 in `plugins/O-Freeze/CMakeLists.txt`; the newest release tag is `O-Freeze-v2.5.0`, so 2.9.2 is installed, not published. ...

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| Makeup amount 0.57 | shipped differently | 2.9.0 | refit from the pre-build amount ... | `plugins/O-Freeze/Source/SpectralFreeze.h` (grep `kMakeupAmount = 0.57f`) | none |
| Amortised resynthesis across a hop | not built | n/a | not needed: ... | `plugins/O-Freeze/Source/SpectralFreeze.cpp` (grep `amortising it`) | none |
```
Status vocabulary in the Phase 30 test: `shipped`, `shipped as written`, `shipped differently`, `not built`. **Conflict to resolve in Plan 01:** CONTEXT §specifics row of record uses `current` as Status (RESEARCH Open Question 1). Either map it to the vocabulary above or add `current` to `AB_STATUS` in the Phase 31 script; the planner must pick one and keep script + docs consistent.

Phase 31 rows are per plugin (D-05), so the Subject cell is the plugin (or plugin + facet), and the Divergence cell carries the per-plugin difference (gain law, ballistics, coefficient API, steal policy) that D-13 bans from the body.

---

### Multi-plugin docs (DSP-01b, -01c, -05, -06, -07, -08): version block

**Analog:** `research/grain-engine-module-as-built.md` lines 246-259. One sentence per plugin before the table, then the table:
```markdown
Verified 2026-11-19 at `0c90353905f2`.

grain-engine is 1.1.0 in `modules/synthesis/grain-engine/module.yaml`; modules ship inside plugins and carry no release tag. ...

O-Freeze is 2.9.2 in `plugins/O-Freeze/CMakeLists.txt`; the newest release tag is `O-Freeze-v2.5.0`, so 2.9.2 is installed, not published.
O-Granulator is 1.2.0 in `plugins/O-Granulator/CMakeLists.txt`; there is no release tag, so 1.2.0 is installed, not published.
```
Module rows (`analog-eq-unit` 1.4.0, `vu-meter` 1.0.0, `note-expression` 1.1.2, `compressor-unit`) use the module sentence form. Versions come from `31-MANIFEST.md` "Versions and tags at PIN".

---

### `research/voice-allocation-rt-safe-stealing.md` (DSP-06) and DSP-05: comparison table

**Analog:** `research/polyphonic-granular-instrument-design.md` lines 231-237 (`## Comparison`):
```markdown
| Dimension | The live-input engine | The sample-based instrument |
|---|---|---|
| Voices and stealing | none: four global streams | 16 counted voices plus 4 spares; oldest-first victim with outer-note protection; 5 ms forced release |
```
For D-19: rows = what is carried per note / host support / users; columns = stock `Synthesiser`, `MPESynthesiser`, VST3 Note Expression. Plugin users go in As Built, not this body table (D-13), unless the section is placed outside sections 3-8. Class names allowed in body (D-13 relaxation) but the `stock-synthesiser` lint matches `juce::Synthesiser` in body lines: write plain words + `rt-stock-synthesiser` link, or a README-form suppression with reason. `grain-engine-module-as-built.md` is the precedent for class names in a body.

### `research/analog-eq-modelling.md` (DSP-08): `## Module variant`

No exact analog. Use the two-column comparison table form above:
```markdown
| Facet | O-AnalogEQ | `modules/effects/analog-eq-unit` |
|---|---|---|
| Coefficient API | ArrayCoefficients (RT-safe) | IIRCoefficients::make* in process() (allocates; [rt-coeffs-make-rt](juce8-realtime-safety-traps.md#rt-coeffs-make-rt)) |
```
Section is exempt from D-13. Must be added to the test script's allowed `##` profile for DSP-08 and to its body-hygiene exemption set (alongside Sources, As Built). Placement in the order is RESEARCH Open Question 3; recommended: after `## Algorithm`, before `## Key numbers`.

---

### `.claude/scripts/tests/test-phase31-gap-docs.sh` (test, batch)

**Analog:** `.claude/scripts/tests/test-phase30-promotions.sh`

**Header comment** (lines 1-39): copy the structure verbatim: Usage block (`--doc`, `--allow-unstamped`, `--skip-length`), "WHAT IT CLAIMS" per assertion class, "WHAT IT DOES NOT CLAIM", "Read-only on the tree ... Exit 0 = no FAIL, 1 = a FAIL, 2 = usage error."

**Wrapper + helpers** (lines 40-97):
```bash
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
cd "$ROOT" || exit 1
exec python3 -I - "$ROOT" "$@" <<'PY'
import atexit, os, re, shutil, subprocess, sys, tempfile, unicodedata
import yaml
...
def case(name, probs):
    global fails
    if probs:
        fails += 1
        print("FAIL " + name + "  " + str(probs)[:600])
    else:
        print("PASS " + name)

def negctl(name, base_probs, mut_probs):
    """Detected = the mutated copy has a problem the base did not have."""
    global fails
    new = [p for p in mut_probs if p not in base_probs]
    if new:
        print("PASS NEGCTL " + name)
    else:
        fails += 1
        print("FAIL NEGCTL " + name + "  mutation not detected: check is vacuous")

def skip(name, reason):
    print("SKIP " + name + "  " + reason)
```
Change `PD` to `.planning/phases/31-dsp-technique-gap-docs`; drop `PAPER`/Nielsen (A5 of Phase 30) entirely.

**Constants** (lines 99-134): `DOCS` tuples become `(req, file, domain, type, profile)` without `primary`. `PROFILES`: base `["Sources","Problem","Algorithm","Key numbers","How it was verified","Pitfalls","As Built"]`, with optional `Alternatives not built` (before Pitfalls) and DSP-08 `Module variant`. Recommended: per-doc expected list (exact sequence) rather than "optional" matching, so the first/last-heading check stays strict. Keep `KN_HEADER`, `KN_KINDS`, `AB_HEADER`, `AB_STATUS` (see Status conflict above), `DECISION_RE`, `SEMVER_RE`. Widen `LINECITE_RE` per IN-07 to also catch `#L120`, `:L120`, `line 120`. `PHASE_SUBJ_RE = re.compile(r"^\w+\(31(-\d{2})?\):")`. Add `SC1 = {"O-Comp","O-MultiBandCompressor","O-AnalogEQ","O-MicrotonalSampler","O-simpleSubtractive","O-simpleAdditive","O-simpleSampler","O-simpleBeatmaker","O-simplePhysicalModelSynth"}`.

**PIN + shared facts** (lines 161-186): copy verbatim (PIN regex `(?m)^PIN: \x60([0-9a-f]{12})\x60$` from `31-MANIFEST.md`; `JUCE_PIN` from `.github/juce-version.txt`; `PLUGIN_NAMES` from `PLUGINS.md` `| O-` rows; `PLUGIN_RES` with `(?<![\w-])name(?![\w-])`; `resolves()` via `git cat-file -e PIN:path`). Drop `CONSUMERS`/`MODULE_VERSION`. If any consumer grep survives, use `':(glob)plugins/*/CMakeLists.txt'` (IN-05).

**Parsing helpers** (lines 190-251): copy `split_fm`, `sections` (fence-aware), `section`, `table` verbatim.

**Assertion classes** (lines 255-459) to adapt:
- A1 (from `a1`): exists, non-empty `plugins` (all in PLUGIN_NAMES), `status: current`, `stages [2]`, `agents [dsp, research]`, domain/type; **no** `promoted_from` (assert absent); stamp check unless `--allow-unstamped`. Plus full-mode union check: `SC1 - union(plugins)` empty.
- A2 (from `a2`, lines 287-343): length 150-600, exact `##` sequence, Sources table + every path resolves + `All paths read at \`<PIN>\`.` line, As Built first line `^Verified \d{4}-\d{2}-\d{2} at \x60PIN\x60\.$`, AB table + Status cells, As Built plugin names ⊆ `plugins`, line-citation scan. Remove the primary-row count.
- A3 (from `a3`, lines 346-366): verbatim.
- A4 (from `body_of`/`a4`, lines 369-386): exempt `Sources`, `As Built`, and `Module variant`; plugin names, `plugins/`, decision ids, semver ≠ JUCE pin. DSP-06 relaxation concerns class names only, which A4 never checked, so no code change needed.
- A5 (new): lines with `https?://` must carry `fetched \d{4}-\d{2}-\d{2}`.
- A6 (new): DSP-06 contains `juce8-realtime-safety-traps.md#rt-stock-synthesiser`; sidechain doc contains `host-format-quirks.md#host-(au-unrouted-sidechain-silence|bypass-sidechain-leak)`; DSP-08 contains `#rt-coeffs-make-rt`.
- A7 commit scope (from `a6`, lines 422-435):
```python
def a6(commits, docs_on_disk, full):
    p = []
    banned_exact = {".claude/compaction-snapshot.md", ".planning/state.json"}
    for sha, subj, files in commits:
        for f in files:
            if (f.startswith(("plugins/", "modules/", ".claude/agent-memory/")) or f in banned_exact
                    or f.endswith("nielsen-dafx26.txt") or f.endswith("gate-report.json")):
                p.append("%s %s touches %s" % (sha[:8], subj.split(":")[0], f))
    if full:
        for d in docs_on_disk:
            if not any(files == [d] for _, _, files in commits):
                p.append("no phase commit holds exactly " + d)
    return p
```
Commit gathering (lines 506-511): add `--no-renames` to the `git show --name-only --format=` call (WR-01).

**Per-doc loop** (lines 462-482): copy; missing file → `case("A1 ...", ["missing file"])` and `skip(...)` the rest.

**Positive control + negctl table** (lines ~556-660): copy `synthetic()`, `scratch()`, `into_section()`, the base-probs pattern (`A1b = a1(BASE, ...)`) and the `neg` list loop with the "mutation not applied" guard:
```python
neg = [
    ("A2 doc truncated to 100 lines", "A2", lambda t: "\n".join(t.split("\n")[:100]) + "\n"),
    ("A2 '## Extra' appended after As Built", "A2", lambda t: t.rstrip("\n") + "\n\n## Extra\n\nMore.\n"),
    ("A2 wrong sha in the Verified line", "A2",
     lambda t: re.sub(r"(?m)^(Verified \d{4}-\d{2}-\d{2} at `)[0-9a-f]{12}(`\.)$", r"\g<1>0000000000ff\g<2>", t, count=1)),
    ("A2 Foo.h:120 line citation inserted", "A2", lambda t: into_section(t, "Algorithm", "See Foo.h:120 for the loop.")),
    ("A3 one Kind -> target", "A3",
     lambda t: re.sub(r"\| (measured as built|prototype|derived) \|[ \t]*$", "| target |", t, count=1, flags=re.M)),
    ("A4 O-GrainScatter inserted into Algorithm", "A4", lambda t: into_section(t, "Algorithm", "As in O-GrainScatter.")),
    ("A4 D-12 inserted", "A4", lambda t: into_section(t, "Problem", "Per D-12 this holds.")),
    ("A4 3.4.0 inserted into Problem", "A4", lambda t: into_section(t, "Problem", "Since 3.4.0 the snapshot holds.")),
]
for name, cls, f in neg:
    m = scratch(f(BASE))
    if m == BASE:
        fails += 1
        print("FAIL NEGCTL " + name + "  mutation not applied")
        continue
    ...
negctl("A6 phase commit touching plugins/O-Freeze/CMakeLists.txt", a6([], [], False),
       a6([("f" * 40, "docs(30-04): x", ["research/spectral-diffusion-freeze.md", "plugins/O-Freeze/CMakeLists.txt"])], [], False))
```
Phase 31 additions (one NEGCTL per predicate, WR-04; list from RESEARCH §Validation Architecture): drop an SC1 plugin from the union; Sources path present at HEAD but absent at PIN (use one of the eleven docs, WR-02/03, replacing `research/does-not-exist-at-pin.md`); `O-Comp` into Algorithm; `Foo.h#L120`; remove rt link from DSP-06; remove host link from sidechain doc; 3-row Key numbers; URL without fetch date; `plugins/O-Comp/CMakeLists.txt` in a synthetic commit; real git extraction on a temp-repo rename inside `tmpd` (WR-06); `promoted_from` present → A1 fails.

**Footer** (last lines): copy, plus SKIP count in the final line (IN-06):
```python
print("PASS" if fails == 0 else "FAILED: %d assertion(s)" % fails)
sys.exit(1 if fails else 0)
PY
```

---

### `.planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md` (artifact, file-I/O)

**Analog:** `.planning/phases/30-promoted-plugin-research/30-MANIFEST.md`

**Head** (lines 1-7), copy; the test reads the `PIN:` line by regex, so keep it exact:
```markdown
# Phase 30 Manifest

PIN: `0c90353905f2`

Pinned 2026-11-19 with `git rev-parse --short=12 HEAD` before any Phase 30 commit. Every source is read at the PIN; only tracked files are sources (D-01, D-05).

Generated by a scratch script that reads only at the PIN (`git ls-tree`, `git show`, `git grep`, `git cat-file`); the working tree was read only for `git status --porcelain` (Skipped section).
```

**`## Docs`** (lines 9-19): `| Req | File | Primary | Plan(s) | Target lines |` — replace `Primary` with `Candidate plugins` (no promoted_from).

**`## Versions and tags at PIN`** (lines 21-37): `| Plugin or module | Version at PIN | Version source | ... | Newest tag | Published |`. Phase 31 simplifies to RESEARCH's table (Plugin · Version · Version source · CHANGELOG head · Newest tag · Published). Version-read traps: match `^\s*VERSION\s+"?\d` (comment line above in O-MicrotonalSampler / O-Contrabass); `set(<X>_VERSION ...)` variables; CHANGELOG `^## \[(\d+\.\d+\.\d+)\]`.

**`## Sources: <REQ> <file>`** per doc (e.g. lines 102-128):
```markdown
| Path | Role | In/Out | Reason |
|---|---|---|---|
| `plugins/O-Freeze/CHANGELOG.md` | changelog | in | versions after the improvement (D-20) |
| `plugins/O-Freeze/Source/SpectralFreeze.h` | shipped code | in | shipped code at PIN (named by the improvement SUMMARY) |

PROM-03: 19 in, 3 out.
```

**New sections** (no analog in 30-MANIFEST): per-doc `Candidates verified / dropped` table (`| Plugin | Verdict | Evidence (path + grep token at PIN) |`, D-05/D-06, the M/S 16 with gain law), and `Lead corrections` (`| CONTEXT lead | At PIN | Verdict |`, RESEARCH's eight corrections). Model the layout on `## grain-engine adoption at PIN` (line 324).

**`## Skipped (untracked or modified at plan time)`** (lines 355-363), copy form:
```markdown
| Path | git status | Reason |
|---|---|---|
| `modules/registry.yaml` | M | modified by another session; `used_by` lags and is not a source of truth (D-31) |
| `plugins/O-GranulatorInstrument/.planning/stages/3-gui/gate-report.json` | ?? | untracked gate output from another session's in-flight work (D-05) |
```

## Shared Patterns

### No line numbers; grep tokens instead
**Source:** `spectral-diffusion-freeze.md` As Built "Where it lives" cells and Key numbers Source cells. **Apply to:** all docs. Form: `` `path` (grep `token`) ``.

### Hub links, one sentence, never re-explained
**Source:** Phase 30 docs; anchors from `python3 .claude/scripts/research-lint.py --list-anchors`. **Apply to:** DSP-06 (`rt-stock-synthesiser`), DSP-01b (`host-au-unrouted-sidechain-silence`, `host-bypass-sidechain-leak`), DSP-08 / DSP-01b prepare (`rt-coeffs-make-rt`), DSP-01a/DSP-08 (`rt-iir-default-ctor`). Never write an `<a id="rt-…">` anchor (CHECK 13).

### Lint-trapped API spellings
Plain words + hub link in prose; no backticked `juce::Synthesiser`, `IIR::Filter`, `Coefficients::make`, `dsp::Oversampling`. Every lint-zero cross-checked by the independent grep loop in RESEARCH §"Exact per-doc gate commands" (c).

### Per-doc acceptance and commit
RESEARCH §"Exact per-doc gate commands" (a)-(e) verbatim, commit-scope check with `--no-renames`; `git commit -- research/<file>.md` with `docs(31-NN): ` subject; no sibling Phase 31 links in wave 2 (D-24).

## No Analog Found

| File / part | Role | Reason |
|---|---|---|
| `## Alternatives not built` section | doc section | no corpus doc has it; use Pitfalls bullet form + external citation form |
| `## Module variant` (DSP-08) | doc section | none; use the `## Comparison` table form |
| Manifest verified/dropped and lead-correction tables | artifact | new to Phase 31 (D-05, D-06) |
| Test A5 (URL fetch date) and A6 (rt/host link presence) | test class | new; build in the a3 style (pure function on text, returns problem list) |

## Metadata

**Analog search scope:** `research/*.md` (Phase 30 docs, `##` sections), `.claude/scripts/tests/`, `.planning/phases/30-promoted-plugin-research/`
**Files scanned:** ~12
**Pattern extraction date:** 2026-11-20
