# O-simpleBeatmaker Notes

## Status
- **Current Status:** 📦 Installed
- **Version:** 1.6.2
- **Type:** Synth (Pedagogical Step-Sequencer Drum Machine)

## Lifecycle Timeline

- **2026-06-25 (v1.0.0):** First release — 6-voice synthesized 808/909-lineage
  step sequencer for the MUSC319 wk09 MIDI & beatmaking session. Built in four
  staged passes, each gated by the offline render-harness + pluginval/auval.
- **2026-07-15:** Deep code review (`CODE_REVIEW.md`) — 2 critical, 3 warning,
  8 info findings.
- **2026-07-15 (v1.0.1):** Resolved all Critical + Warning findings (CR-01
  unwrapped phase accumulators, CR-02 mono +6 dB double-add, WR-01 partial
  preset apply, WR-02 tail underreport, WR-03 audio-thread MIDI realloc).
- **2026-07-15 (v1.0.2):** Resolved the 8 remaining Info findings (IN-01..08):
  muted-voice viz gating, silence-threshold alignment, free-run playhead wrap,
  live sample-rate in the frame event, dblclick-to-default knobs, block-spans-
  pattern enumeration bound, pointer capture/cancel on knob drags, grid-poll
  local-edit holdoff. Render-harness 12/12 probes pass; auval PASS. Installed.
- **2026-07-15 (v1.0.2 rebuild):** Initial 1.0.2 build shipped self-reporting
  1.0.1 (missed CMakeLists VERSION bump — now fixed) and folded in IN-09: viz
  loop constructed a MidiMessage for SysEx on the audio thread; WR-03 raw-byte
  gate applied. Render-harness 12/12 probes pass. Reinstalled.
- **2026-09-01 (v1.2.0):** Hover-help on/off switch added to the settings gear beside the language selector via /improve (the control O-simpleGrain carries; ported with O-simpleFM v1.4.0, O-simpleAdditive v1.2.0, O-simpleSubtractive v1.4.0). localStorage `osbm.tipsEnabled`, WebView-only; harness VersionCode followed to 0x10200. All i18n/UI gates green; built + installed.
- **2026-09-25 (v1.4.0):** 260924-nho Phase C UI pass via /improve: AA text tokens (contrast census 13/135 → 0/135 below AA in en/fr/zh-Hans), 9px floor verified (already met), bundled EB Garamond (modules/ui/eb-garamond), scale-to-fit below the 1060×900 design frame, and the editor opens clamped to the screen. No DSP/param/state change. check-ui-labels, check-i18n and auval pass; built + installed. DAW hands-on pending.
- **2026-11-01 (v1.5.0):** Via /improve: pattern plays only with the DAW (Preview button for auditioning), note numbers on lane labels, twelve pattern slots recalled by MIDI notes 0-11 (steps + length, switched at the note's exact sample). Render harness 26/26, check-i18n, check-ui-labels, auval, pluginval strictness 10 pass; built + installed. DAW hands-on pending.
- **2026-11-01 (v1.6.0):** Swing removed from the sound, page and lesson presets (Triplet Swing gone, five remain). The `swing` parameter stays hidden and inert so saved sessions load. DAW hands-on pending.
- **2026-12-22 (v1.6.2):** Via /improve, from the repo-wide DSP review (O-simpleBeatmaker-1): kick, tom and snare restart their oscillators at phase 0 on every hit, with a 2 ms fade of the previous tail (`TailFade` in `DrumVoiceEngine.h`). Changes the attack of existing patterns. Render harness 33/33. Review findings 2 (Open Hat Tune/Tone and Clap Tune do nothing) and 3 (noise level falls with sample rate) are still open. DAW hands-on pending.

## Known Issues

None.

## Additional Notes

- 42-param APVTS + custom atomic 6×32 step grid persisted in a `PATTERN`
  ValueTree child; sequencer emits GM-mapped note-ons into the same MidiBuffer
  as host MIDI (grid and piano roll are two views of one stream).
- Offline render-harness at `tests/render-harness/` is the DSP correctness gate
  (12 probes incl. mono-parity, viz-truth, block-boundary, quantize-preserves-
  swing). Editor is WebView; harness compiles the processor with
  `JUCE_WEB_BROWSER=0`.
- Review record kept at `CODE_REVIEW.md` (all 14 findings resolved as of v1.0.2).
