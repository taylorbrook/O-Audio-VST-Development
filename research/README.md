# Research corpus contract

`research/` holds the project's research documents: JUCE and DSP technique write-ups, algorithm references, host and licensing notes, and market research. Agents find them through `.claude/resource-index.json` and receive their preambles as injected context.

This file is the contract every research doc follows. The lint (`.claude/scripts/research-lint.py`) checks it, and its rules, forms and reserved anchors live as data in `.claude/scripts/research-lint-rules.yaml`. Where this file and the registry disagree, the registry is what runs; fix this file.

README files are never research docs. The index generator, the validator and regeneration hooks, the corpus check and the lint all skip any file named `README.md`, so this file carries no frontmatter and is never injected into agent context.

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
- A doc whose `status` is absent or `current` carries no banner.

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

- The ids are reserved. Never rename or remove one: spoke docs link to them. Phase 28 may append anchors (registry first, then this table).
- A lint rule's hub anchor is the hub prefix plus the rule id: rule `latency-override` documents its trap at `rt-latency-override`.
- A spoke links to an entry as `[<anchor-id>](<hub file name>#<anchor-id>)`, for example `[rt-iir-default-ctor](juce8-realtime-safety-traps.md#rt-iir-default-ctor)`.
