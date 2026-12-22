# DSP review brief (shared by all reviewers)

Repo: /Users/taylorbrook/Dev/VST-development. JUCE 8.0.15 C++ plugins in `plugins/<Name>/Source`, shared modules in `modules/`.
JUCE source: /Users/taylorbrook/JUCE (check behaviour there instead of relying on memory).

## Hard rules
- READ-ONLY for the repo. The only repo file you may write is your findings file. No builds in `build/`, no git writes, no installs. Other sessions share this checkout.
- Scratch code (small standalone C++/Python numeric checks) goes in your own new subfolder of /private/tmp/claude-501/s/884428528956/scratchpad.
- Do not spawn further agents.

## What to look for: how it sounds and whether the audio path is right
1. Correctness: wrong coefficient/formula, wrong units, gain/pan law, tuning error, sample-rate dependence, wrong time constants, channel mix-ups, mono/multichannel handling.
2. Artefacts: aliasing from nonlinearities/oscillators/pitch shift without band-limiting, zipper noise, clicks on parameter/bypass/preset/voice-steal/loop events, denormals, DC, poor interpolation, modulated-delay noise.
3. Stability: feedback loops, filters near Nyquist or under modulation, NaN/Inf with no recovery, behaviour at 44.1k / 96k / 192k and at block sizes 1, 4096 and larger than prepared.
4. Latency: reported vs actual, dry/wet alignment, oversampling latency, tail length.
5. Real-time safety in the audio thread: allocation, locks, string/ValueTree work, unbounded loops, data races that reach the audio.
6. Level: gain staging, makeup, polyphony headroom, level jumps between modes.
7. Model quality: does the algorithm credibly do what the plugin claims, and what would most improve the sound? Keep this as separate "Opportunities", at most 2 per plugin.

Out of scope: UI look, translations, licensing, code style, release tooling.

## Method
- Trace the real signal path from processBlock/renderNextBlock down; follow parameter ranges to the extremes the user can reach. Read all DSP files of the smaller plugins; for the largest, cover the live audio path and say what you did not read.
- Before reporting, look for the guard that would defeat the finding (caller clamps, param ranges, smoothing upstream, comments that explain a deliberate choice, CHANGELOG entries). Many apparent defects here are deliberate and documented.
- Check the plugin's CODE_REVIEW.md and CHANGELOG. An issue already listed as open there may be reported, marked `known-open`; do not re-report fixed ones unless the fix is absent from the source.
- Known carry-forward to confirm or clear against current source: O-Wind / O-Strata oversampler overrun on oversized host blocks; O-Detune / O-Orbit IIR coefficients set in processBlock; O-Texture sidechain leak on host bypass; stock juce::Synthesiser voice-steal allocation; analog-eq-unit per-block parameter-ID strings (O-Marimba).
- Where arithmetic settles a finding, do the arithmetic or run a small scratch check and give the number.
- Report no finding you could not support with a specific line. A plugin with no significant defects is a valid result; say so. Do not pad.

## Severity
- High: audibly wrong, unstable, crash or memory error, in settings a user would plausibly reach.
- Medium: audible or measurable in particular settings, sample rates or hosts; or real RT risk.
- Low: small measurable deviation, worth fixing when next in the file.

Confidence: `measured` (you ran something), `traced` (followed code end to end), `suspected` (one named link unchecked).

## Output format: findings/<batch>.md
For each plugin or module:
### <Name> (v<version>) — <Solid | Minor issues | Needs work>
One or two sentences on DSP design and quality. Files read / not read.
Then findings, each:
- **[<Name>-N] <Severity> · <confidence> · <known-open|new>** — title
  - Where: path:line
  - What happens: trigger settings -> audible or measured result
  - Why: the mechanism in the code
  - Fix: smallest sound fix
Then **Opportunities** (max 2, optional).

Final reply to the orchestrator (under 400 words): verdict per plugin on one line each, then only the High and strongest Medium findings with path:line, plus any pattern seen across plugins, plus anything not covered.
