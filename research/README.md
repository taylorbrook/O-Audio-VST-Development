# Research corpus contract

`research/` holds the project's research documents: JUCE and DSP technique write-ups, algorithm references, host and licensing notes, and market research. Agents find them through `.claude/resource-index.json` and receive their preambles as injected context.

The generated [coverage audit](coverage-audit.md) lists every research doc with its domain, status and `plugins:`, and every `PLUGINS.md` plugin with the docs that cover it. Regenerate it with `python3 .claude/scripts/generate-coverage-audit.py`; `--check` verifies it, and the corpus check runs that as CHECK 16.

This file is the contract every research doc follows. The lint (`.claude/scripts/research-lint.py`) checks it, and its rules, forms and reserved anchors live as data in `.claude/scripts/research-lint-rules.yaml`. Where this file and the registry disagree, the registry is what runs; fix this file.

README files are never research docs. The index generator, the validator and regeneration hooks, the corpus check and the lint all skip any file named `README.md`, so this file carries no frontmatter and is never injected into agent context.

## Frontmatter fields

Every research doc opens with a YAML frontmatter block. Schema 1.1.0 (`.claude/resource-index.schema.json`, `$defs.DocumentEntry`) is the source of truth; this table copies it.

| Field | Required | Type | Limits |
|-------|----------|------|--------|
| `path` | generated | string | `research/<name>.md`. Written into the index by the generator; never write it in a doc. |
| `title` | yes | string | 1–150 characters |
| `created` | yes | date string | `YYYY-MM-DD` |
| `last_verified` | no | date string | `YYYY-MM-DD`; set only by `verify-freshness.py` (see [Staleness](#staleness)) |
| `juce_version` | no | string | `X.Y.Z`, digits only (e.g. `"8.0.15"`); quote it so YAML keeps it a string |
| `summary` | no | string | 10–500 characters |
| `domain` | yes | enum | `dsp`, `ui`, `architecture`, `tooling`, `market-research`, `ml`, `spatial-audio`, `cross-platform`, `licensing`, `ci`, `testing`, `i18n`, `accessibility`, `host-quirks` |
| `type` | yes | enum | `research`, `algorithm`, `guide`, `market-research`, `deep-research`, `reference`, `research-synthesis` |
| `keywords` | yes | list of strings | 3–20 items, each `^[a-z0-9-]+$` (lowercase, hyphenated) |
| `stages` | no | list of integers | at least 1 item, each 0–4 |
| `agents` | no | list of enum | at least 1 item, each `dsp`, `ui`, `build` or `research` |
| `status` | yes | enum | one of the 8 [status values](#status-values) |
| `superseded_by` | no | list of strings | at least 1 unique item, each a repo-relative `research/<name>.md` path with no whitespace |
| `stale_reason` | no | string | 10–300 characters; one sentence on why the doc is stale, historical, superseded or needs a fix |
| `plugins` | no | list of strings | at least 1 unique item, each `O-<Name>` as in `PLUGINS.md` (`^O-[A-Za-z][A-Za-z0-9]*$`) |
| `promoted_from` | no | string | `<path>@<sha>`, sha 7–40 lowercase hex characters |

- No other field is allowed; an unknown field fails validation.
- Length limits (`title`, `summary`, `stale_reason`) count Python code points (`len()`), not bytes or display width.
- Edit frontmatter with line-level inserts and replacements. Never load and re-dump the YAML: a re-dump reorders keys, rewrites quoting and churns every diff.
- A doc with no frontmatter (or one missing a required field) is skipped by the index and listed in `.claude/scripts/fixtures/research-validator-baseline.txt` until it is fixed. That list may only shrink; fix the doc, never add it to the list.

## Status values

`status` is required (since Phase 33). A doc without it fails validation and is not indexed.

| Value | Meaning | Banner Word | Discovery effect |
|-------|---------|-------------|------------------|
| `current` | Correct for the code as it is today | none | normal |
| `needs-fix` | Contains advice known to be wrong; not yet corrected | `Needs-fix` | excluded |
| `as-built-noted` | The design differs from what shipped; the banner and `## As Built` explain the drift | `As-built-noted` | normal |
| `plan-unbuilt` | Describes a plan that was never built | `Plan-unbuilt` | demoted ×0.5 |
| `stale` | Written against an older JUCE or dependency version and not re-verified | `Stale` | demoted ×0.5 |
| `historical` | Kept as a record of a past decision or state; not current guidance | `Historical` | demoted ×0.5 |
| `snapshot` | A dated snapshot (market scan, audit) correct as of its `created` date | `Snapshot` | demoted ×0.5 |
| `superseded` | Replaced by the docs in `superseded_by` | `Superseded` | excluded |

- **Excluded** docs never appear in discovery output or injected context. **Demoted** docs have their relevance score multiplied by 0.5, which drops a full match out of the primary tier.
- Injected context tags every non-current doc: `[AS-BUILT NOTED]`, `[PLAN-UNBUILT]`, `[STALE]`, `[HISTORICAL]`, `[SNAPSHOT yyyy-mm]`.
- `superseded` requires `superseded_by`. Every non-current status should carry a `stale_reason` and a [status banner](#status-banner).

## Status banner

A doc whose `status` is anything other than `current` carries one banner line. It is a plain blockquote, directly under the H1 and before the first `##`:

```markdown
> **Status: <Word>** — <one-sentence reason>. <pointer>
```

- **One line.** Only the pre-`##` preamble is injected into agent context, inside a small token budget. Detail belongs in the doc's `## As Built` section, not in the banner.
- **Position.** The banner is the first non-blank line after the H1.
- **Word.** `<Word>` is the frontmatter `status` value with its first letter capitalised and hyphens kept: `Stale`, `Needs-fix`, `As-built-noted`, `Plan-unbuilt`, `Historical`, `Snapshot`, `Superseded`. The lint lowercases the Word and compares it to `status`.
- **Separator.** The em dash U+2014 (`—`), with one space on each side. An en dash or a hyphen does not match.
- **Pointer.** A markdown link, either to a `superseded_by` target or to the doc's `## As Built` section.
- **No GitHub alert syntax.** A `> [!WARNING]` block is not a banner.
- A doc whose `status` is `current` carries no banner.

Example of record:

```markdown
> **Status: Stale** — written against JUCE 8.0.4. See [As built](#as-built).
```

## Corrected callout

When a doc's code is fixed, the wrong code is removed and a callout goes on the line directly above the corrected code:

```markdown
> **Corrected <yyyy-mm-dd>** — <what was wrong>. See [<anchor-id>](<hub>.md#<anchor-id>).
```

- **Remove the wrong code.** Do not keep a wrong-then-right pair (no ❌/✅ blocks). A corrected doc needs no suppression.
- **Name the trap, don't quote it.** The callout names the trap by its hub anchor id and links to the hub entry. The link text and the fragment are the same anchor id.
- **Date** is ISO `yyyy-mm-dd`. The separator is the em dash U+2014. `<what was wrong>` ends with a full stop, followed by the `See [...](...).` link.
- **Hub path** is the hub file name, relative to the doc. A doc in a subdirectory of `research/` uses `../` (for example `../juce8-realtime-safety-traps.md#rt-latency-override`).
- Banner and callout lines outside code fences are never matched by the pattern rules, so a callout is never itself a finding.
- **Plain paragraph form.** A fix that is not a registered trap has no hub anchor to link, so it is recorded as a plain paragraph next to the corrected code that starts `Corrected <yyyy-mm-dd>:` (or `Corrected <yyyy-mm-dd> against <what it was checked against>:`) and says what was wrong and what the code does now; it is ordinary prose, so the pattern rules still read it and no check enforces its shape.

Example of record:

```markdown
> **Corrected 2026-11-17** — the override was removed; `getLatencySamples()` is non-virtual in 8.0.15. See [rt-latency-override](juce8-realtime-safety-traps.md#rt-latency-override).
```

## Suppressing a lint finding

Some docs need to show a pattern a rule flags, for example a quoted anti-pattern in a trap entry. There is one suppression spelling:

```markdown
<!-- research-lint: allow <rule-id> reason="<text>" -->
```

Example of record:

```markdown
<!-- research-lint: allow iir-default-ctor reason="quoted anti-pattern" -->
```

Placement and scope:

- The comment sits on its own line, on the line **before** its target.
- It covers the next line. When the next line opens a code fence (```` ``` ```` or `~~~`), it covers the whole fenced block, both fence lines included.
- Consecutive suppression lines stack: each applies to the first following line that is not itself a suppression.
- Never inside a code fence. A suppression-shaped line inside a fence is code: it is neither honoured nor reported.
- There is no per-file suppression.

Errors and warnings:

- A missing reason, `reason=""`, or a whitespace-only reason is an error (`suppression-missing-reason`). The suppression hides nothing.
- `<rule-id>` must be a registered rule id; anything else is an error (`suppression-unknown-rule`) and hides nothing.
- Any other spelling is an error (`suppression-malformed`) and hides nothing. That includes the two legacy spellings from early planning: a reason written after an em dash instead of `reason="..."`, and a colon-style allow comment that does not start with `research-lint:`.
- A suppression that covers no finding of its rule is a warning (`suppression-unused`). Remove it.

## Citations

Every concrete claim (a version, a measurement, a file, an API behaviour) carries one of these anchors. Nothing else counts as a source.

**Memory.** Project auto-memory is cited inline, next to the claim it backs, by slug:

```markdown
The default constructor is first-order (memory: `critical_iir_filter_default_ctor_is_first_order`).
```

- The slug is the memory file name without `.md`, in backticks, inside `(memory: ...)`. This is the one form the citation checker reads.
- Never cite memory by absolute or home-relative path. The auto-memory directory lives in the Claude Code user configuration on the author's machine, outside this repo; its location is never written into a research doc.
- Never copy memory text into a doc. Cite the slug and state the claim in the doc's own words.

**Repo paths.** Repo-relative, in backticks (`plugins/O-Bells/Source/PluginProcessor.cpp`, not an absolute path). The path must resolve in the repo with its exact case; add a grep token when the claim is about a specific line.

**Versions.** Take version facts from pin files, never from memory or another doc:

- JUCE: `.github/juce-version.txt`.
- Fetched dependencies (umappp, nanoflann, anira): the `GIT_TAG` in the plugin's `FetchContent_Declare` block in `plugins/<Name>/CMakeLists.txt`.

**External facts.** A URL plus the date it was fetched, for example `(https://example.com/spec, fetched 2026-11-17)`.

**Otherwise** tag the claim `[UNVERIFIED]`. An unverified claim is allowed; an unmarked one is not.

## Staleness

- **Version (main signal).** A doc's `juce_version` is compared to `.github/juce-version.txt` as an exact string. A mismatch is reported by `juce-version-stale`.
- **Age (backstop).** A `last_verified` date more than **180 days** before today is reported by `age-stale`. Age is whole calendar days.
- **Unstamped.** A doc missing `last_verified` or `juce_version` (or both) is reported once by `never-verified`, at line 1. A doc with no frontmatter, invalid YAML frontmatter or an unparseable `last_verified` (including a date with a time) is reported the same way.
- **Where.** `juce-version-stale` is reported at the frontmatter `juce_version:` line and `age-stale` at the `last_verified:` line. The version comparison is an exact string, so a newer version is reported too. With a missing or malformed pin file the version check is skipped and the lint's summary says `JUCE pin: unresolved`.
- **Exempt.** `historical`, `snapshot` and `superseded` docs are not checked for staleness. Every other status is checked.
- **Stamping.** After actually re-checking a doc against the current code and pins, stamp it with:

  ```bash
  python3 .claude/scripts/verify-freshness.py research/<doc>.md
  ```

  It sets `last_verified` to today and `juce_version` to the pin in `.github/juce-version.txt`, inside the frontmatter only. It rewrites existing lines and never adds one, so a doc missing either field needs a `last_verified:` and a `juce_version:` line inserted into its frontmatter before it is stamped. Batch stamping is disabled: `--all` refuses with exit 1, because it marked unchecked docs as verified. Never hand-edit `last_verified`.

## Hub anchors

Phase 28 writes three hub docs. Spoke docs link into them by fixed anchor ids, which are reserved here and in the `hubs:` section of `.claude/scripts/research-lint-rules.yaml`.

| Hub file | Prefix | Title | Owner |
|----------|--------|-------|-------|
| `research/juce8-realtime-safety-traps.md` | `rt-` | JUCE 8 real-time safety traps | Phase 28 (HUB-01) |
| `research/agpl-licensing-dependencies.md` | `lic-` | AGPL licensing and dependencies | Phase 28 (HUB-02) |
| `research/host-format-quirks.md` | `host-` | Host and format quirks | Phase 28 (HUB-03) |

An anchor is an explicit HTML anchor on its own line, directly above the entry's heading:

```markdown
<a id="rt-iir-default-ctor"></a>
### IIR filter default constructor is first-order
```

An explicit id survives a reworded heading, which the GitHub auto-slug does not, and GitHub renders kramdown `{#id}` as literal text. Anchor ids are lowercase, hyphenated, and start with `rt-`, `lic-` or `host-`; a fourth hub must first extend the registry's anchor form. `<a name="...">` and an anchor placed on the heading line do not match.

Reserved anchors:

| Anchor id | Hub file | Topic |
|-----------|----------|-------|
| `rt-latency-override` | `juce8-realtime-safety-traps.md` | `getLatencySamples()` is non-virtual; report latency with `setLatencySamples()` in `prepareToPlay()` |
| `rt-setlatency-outside-processor` | `juce8-realtime-safety-traps.md` | `setLatencySamples()` called from a class that is not the `AudioProcessor` |
| `rt-latency-int-cast` | `juce8-realtime-safety-traps.md` | Oversampling latency is fractional; an `(int)` cast loses compensation |
| `rt-oversampler-no-chunk` | `juce8-realtime-safety-traps.md` | Oversampler block overrun when the host block exceeds the prepared size |
| `rt-drywet-default-ctor` | `juce8-realtime-safety-traps.md` | Default-constructed `DryWetMixer` ignores `setWetLatency()` |
| `rt-iir-default-ctor` | `juce8-realtime-safety-traps.md` | `IIR::Filter` default constructor is first-order (audio-thread allocation) |
| `rt-coeffs-make-rt` | `juce8-realtime-safety-traps.md` | `Coefficients::make*` allocates; keep it off the audio thread |
| `rt-stock-synthesiser` | `juce8-realtime-safety-traps.md` | Stock `Synthesiser` voice steal allocates |
| `rt-smoothedvalue-reset-nan` | `juce8-realtime-safety-traps.md` | `SmoothedValue::reset()` does not clear a NaN |
| `lic-agpl-position` | `agpl-licensing-dependencies.md` | AGPL-3.0 position (project position) |
| `lic-pwyw` | `agpl-licensing-dependencies.md` | Pay-what-you-want context |
| `lic-permitted-dependencies` | `agpl-licensing-dependencies.md` | Dependencies permitted under AGPL-3.0 |
| `lic-saf-module-licences` | `agpl-licensing-dependencies.md` | SAF per-module licences, from source headers |
| `lic-vst3-sdk-licence` | `agpl-licensing-dependencies.md` | VST3 SDK licence (MIT) |
| `lic-juce-licence-tiers` | `agpl-licensing-dependencies.md` | JUCE licence tiers |
| `lic-juce-security-releases` | `agpl-licensing-dependencies.md` | JUCE 8.0.16 / 8.0.17 security releases (deferred decision) |
| `host-logic-named-surround-formats` | `host-format-quirks.md` | Logic accepts only its named surround formats |
| `host-logic-7-1-device-order` | `host-format-quirks.md` | Logic 7.1 device order differs from buffer order |
| `host-au-unrouted-sidechain-silence` | `host-format-quirks.md` | An unrouted AU sidechain bus delivers silence |
| `host-bypass-sidechain-leak` | `host-format-quirks.md` | Base-class bypass passes a main-input sidechain to the output |
| `host-dorico-keyswitch-routing` | `host-format-quirks.md` | Dorico keyswitch routing |
| `host-dorico-note-expression` | `host-format-quirks.md` | Dorico VST3 Note Expression behaviour |
| `host-vst3-nested-param-write` | `host-format-quirks.md` | A parameter written from inside a VST3 listener never reaches the host |
| `host-au-cache` | `host-format-quirks.md` | AU cache behaviour |
| `host-logic-au-io-config-cache` | `host-format-quirks.md` | Logic caches each AU's I/O configuration per plugin version |
| `host-au-variant-shadowing` | `host-format-quirks.md` | Two dev-branded bundles of one plugin shadow each other in the AU registry |
| `host-dorico-playback-template` | `host-format-quirks.md` | Dorico ignores a standalone expression map; ship a Playback Template |

- The ids are reserved. Never rename or remove one: spoke docs link to them. Phase 28 may append anchors (registry first, then this table).
- A lint rule's hub anchor is the hub prefix plus the rule id: rule `latency-override` documents its trap at `rt-latency-override`.
- A spoke links to an entry as `[<anchor-id>](<hub file name>#<anchor-id>)`, for example `[rt-iir-default-ctor](juce8-realtime-safety-traps.md#rt-iir-default-ctor)`.

## Lint rules

`python3 .claude/scripts/research-lint.py --list-rules` is authoritative. This table lists all 22 registered rule ids with their severity and their `strict:` flag (`--list-rules` prints it as column 6, `strict` or `report`); the corpus check (CHECK 11) fails when the table and `--list-rules` disagree on an id or a severity. Rule ids are never renamed: they appear in suppressions, the baseline report and hub anchors.

| Rule id | Severity | Strict | What it checks |
|---------|----------|--------|----------------|
| `latency-override` | error | yes | Code that overrides `getLatencySamples()`, which is non-virtual in JUCE 8.0.15 (report latency with `setLatencySamples()` in `prepareToPlay()`), and backticked prose telling the reader to override it or report through it |
| `setlatency-outside-processor` | warn | yes | A `setLatencySamples(<arg>)` call (with an argument; empty-paren prose naming the API is not matched) from a class or struct that is not an `AudioProcessor`; inside an enclosing class whose declaration's base list names `AudioProcessor` as a whole word it is reported at `info` (an `AudioProcessorEditor` base does not count) |
| `latency-int-cast` | warn | yes | An `(int)` cast of an oversampler's `getLatencyInSamples()`; the latency is fractional |
| `drywet-default-ctor` | error | yes | A default-constructed `DryWetMixer` member, which ignores `setWetLatency()` |
| `iir-default-ctor` | warn | yes | A default-constructed `IIR::Filter` member, array, declarator list or container (first-order until assigned; the assignment allocates), and backticked `IIR::Filter` prose; reported at `info` only when a Corrected callout linking `#rt-iir-default-ctor`, or a note that real second-order coefficients are seeded before `prepare (`, is within 10 lines. The callout must end in that link, and the seeding note counts only as a `//` comment in code, never as prose advice or with a negation (not, never, no, n't) before `prepare (`. A bare link to the hub entry, a nearby `prepare` call, coefficients assignment or `ArrayCoefficients` does not downgrade it: the assignment is the trap. A fenced hit reads only its own fence and the prose directly beside it |
| `coeffs-make-rt` | warn | yes | A `Coefficients::make*` call, which allocates. `ArrayCoefficients::make*` (returns a `std::array`) and legacy `juce::IIRCoefficients::make*` (a value type) are exempt; reported at `info` only when a note that the call runs on, from or to the message thread, or off the audio thread, is within 10 lines; an "audio thread" or allocation note does not downgrade it, nor does a thread note with a negation (not, never, no, n't) before it on its line |
| `stock-synthesiser` | warn | yes | Use of the stock `juce::Synthesiser`, whose voice steal allocates, including backticked bare `Synthesiser` prose |
| `oversampler-no-chunk` | warn | yes | A `processSamplesUp()` call or backticked `dsp::Oversampling` prose; reported at `info` when chunking of oversized host blocks (`jmin`, chunk, `getMaximumBlockSize`, max block, sub-block) is mentioned within 15 lines |
| `home-path-absolute` | error | yes | An absolute macOS home-directory path (`/Users/` followed by a user name and a slash), in prose or a fence; the repo is public, so write a repo-relative path. The shared folder `/Users/Shared/` and placeholders such as `/Users/<name>/` are not matched |
| `suppression-missing-reason` | error | yes | A suppression with no reason, `reason=""` or a whitespace-only reason |
| `suppression-malformed` | error | yes | A suppression-like comment in any spelling other than the one [suppression form](#suppressing-a-lint-finding) |
| `suppression-unknown-rule` | error | yes | A suppression naming a rule id that is not registered |
| `suppression-unused` | warn | yes | A suppression that covers no finding of its rule |
| `repo-path-missing` | error | yes | A backticked token under one of the registry's `repo_path_roots` (case-sensitive top-level dirs) that does not resolve in the repo with its exact case, in prose and fences. Tokens holding `*`, `?`, `{`, `<` or `$`, and `modules/juce_*` tokens, are skipped; a `:<line>[-<line>]` suffix and a `#anchor` are stripped; a path whose `..` leaves the repo is missing |
| `memory-slug-missing` | error | yes | A ``(memory: `<slug>`)`` citation outside code fences whose slug is not a memory file name (exact case; skipped silently when the memory directory is absent) |
| `memory-path-cited` | error | yes | A line, in prose or a fence, naming the auto-memory directory by path: any `.claude/projects/<x>/memory` path, or `~`, `$HOME` or absolute `.claude/memory` |
| `dep-version-mismatch` | warn | yes | A version literal attributed to a pinned dependency (umappp, nanoflann, anira) that differs from its pin. The name is on the same line or within 3 previous lines of the same paragraph; heading, list-item and table-row lines are attributed from their own line only, and the unpinned names (ORT, ONNX Runtime, onnxruntime, JUCE, CMake, pluginval, Eigen) compete for a literal |
| `juce-version-stale` | warn | no | `juce_version` differs from `.github/juce-version.txt` |
| `age-stale` | warn | no | `last_verified` more than 180 days before today, or after today (a future stamp is reported, never read as fresh) |
| `never-verified` | warn | no | A doc with no or invalid frontmatter, a missing or unparseable `last_verified`, or a missing `juce_version` (one finding per doc, at line 1) |
| `banner-mismatch` | error | yes | A non-current `status` without a matching [status banner](#status-banner) as the first line under the H1, or a banner on a doc whose `status` is absent or `current` |
| `superseded-target-missing` | error | yes | A `superseded_by` entry that does not exist or names the doc itself |

- A pattern hit with an explaining caveat nearby (for example an audio-thread note next to a `Coefficients::make*` call) is reported at `info` instead of its rule's severity, with ` (caveat nearby)` appended. It is downgraded, never cleared: it still counts as a hit and still appears in the report.
- Pattern rules read body lines only; frontmatter is never matched. HTML entities are decoded before matching.

Encoding and comparison:

- Rule ids, anchor ids and memory slugs compare as exact, case-sensitive strings. `RT-latency-override` is not `rt-latency-override`.
- The banner and callout separator is the em dash U+2014 (`—`). An en dash (U+2013) or a hyphen does not match.
- The banner Word compares to `status` case-insensitively, with hyphens kept: `Needs-fix` matches `needs-fix`; `Needsfix` and `Needs fix` do not.
- Length limits in the schema count Python code points (`len()`).

## Running the lint

```bash
python3 .claude/scripts/research-lint.py                          # lint every non-README doc under research/
python3 .claude/scripts/research-lint.py research/<doc>.md        # lint named docs
python3 .claude/scripts/research-lint.py --only <id>,<id>         # run only these rule ids
python3 .claude/scripts/research-lint.py --json <file>            # also write a JSON report
python3 .claude/scripts/research-lint.py --today YYYY-MM-DD       # run date for the staleness rules (default: the system date)
python3 .claude/scripts/research-lint.py --strict <doc>.md        # strict mode: exit 2 on a strict failure
python3 .claude/scripts/research-lint.py --memory-dir <dir>       # memory directory for the slug check
python3 .claude/scripts/research-lint.py --self-test              # check every rule's bad/good samples and every form sample
python3 .claude/scripts/research-lint.py --list-rules             # registered rules
python3 .claude/scripts/research-lint.py --list-anchors           # reserved hub anchors
```

- Findings print one per line as `<path>:<line>: <severity> <rule-id> <message>`, followed by a summary block: `Documents linted`, `Findings` (by severity), `Suppressed`, `Memory dir: present|absent`, `Pins unresolved: <n>`, `JUCE pin: <x.y.z>|unresolved`, then one `rule <id>: <n>` line per rule. `--json` writes the same report with repo-relative paths; its `summary` holds `errors`, `warnings`, `infos`, `suppressed`, `memory_dir`, `pins_unresolved` and `juce_pin`.
- **Run date.** `--today` takes `YYYY-MM-DD` only; any other value is a usage error (exit 1). Age staleness depends on the run date, so a saved report names the date it was run with.
- **Memory directory.** `--memory-dir`, else the environment variable `RESEARCH_LINT_MEMORY_DIR`, else the auto-memory directory derived from the repo location in the Claude Code user configuration. Only its file names are read, and its location is never printed: the summary says `present` or `absent`. When it is absent, `memory-slug-missing` is skipped silently.
- **Report mode.** Without `--strict` the lint is warn-only: it exits 0 whatever it finds, error-severity findings included. Exit 1 means a usage or registry error (missing or invalid YAML, an empty rule list, a duplicate id, a rule without a `strict:` flag, a malformed `--today`, an empty or unknown `--only` id); nothing was linted.
- **Strict mode.** `--strict` prints the same findings and exits 2 when any reported finding of a rule marked `strict: true` (Strict `yes` above) is at `error` or `warn`, else 0. Every rule except the freshness rules `never-verified`, `juce-version-stale` and `age-stale` is strict, so a stale or unstamped doc never fails strict; the rules file decides this, and a rule with no boolean `strict:`, or an `error` rule with `strict: false`, is a registry error (exit 1). A caveat-downgraded finding (`info`, ` (caveat nearby)`) and a suppressed finding never fail. The mode line reads `research-lint: strict mode (<k> strict failure(s), exit <rc>)`, the summary keeps `Suppressed` and adds `Strict failures: <k>` and `Caveat-downgraded: <d>`, and a named doc that cannot be read is exit 1. From 33-18, the corpus check runs strict mode on the touched set (the docs changed since the lint baseline) and a PostToolUse hook runs it on each research doc Claude writes; the whole corpus is not gated, so docs no one touches are not failed retroactively.
- The lint never writes to `research/`.
- `bash .claude/scripts/check-research-corpus.sh` is the corpus acceptance check. Alongside the validator baseline and the index checks, CHECK 11 checks this file (present, unindexed, its anchor and rule tables equal to the registry) and CHECK 12 runs the lint: its self-test, the corpus in report mode (shown, never failed on findings) and the lint fixtures with their exact expected findings. CHECK 13 checks the hub files themselves: every reserved anchor appears exactly once, in its own hub file, directly above a heading, and no hub-form anchor line is unregistered.
- The warn-only baseline for Phase 33 is `.planning/research-lint-baseline.json` (the `--json` report) and `.planning/research-lint-baseline.txt` (dated header, summary and every finding line).
- Phase 33 made `status` required (33-16), added strict mode (33-17) and gates touched docs with it (33-18).
- New or changed rules are edits to `.claude/scripts/research-lint-rules.yaml`, each with a bad and a good sample, then `--self-test`. Add a row to the table above in the same change.
