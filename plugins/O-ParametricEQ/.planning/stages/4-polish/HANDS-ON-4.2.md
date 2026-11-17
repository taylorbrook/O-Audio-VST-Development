# O-ParametricEQ — Hands-on sitting for 4.2 (PLAN-4.2 W3)

**Installed build:** 0.10.0 `-dev` (VST3 + AU + Standalone). Audio is identical to 4.2's final build; only presets (if re-voiced) and French flags change after this sitting.

**How to report:** reply in the session with each line's result (✓ / ✗ + note). Fill the preset table and the French list in place, or just tell me in words.

Close the DAW before any reinstall. A re-voice reaches `Factory/` through the bank hash, at the same version, after the reinstall.

---

## 1. VERIFICATION-4.1 checklist (verbatim)

- [ ] Analyzer modes Off / Pre / Post / Pre+Post, in Logic and Reaper.
- [ ] Meter against Logic's at a 2048 buffer: steady, no dips (H = 5).
- [ ] Listen by ear: latch, drag, and Delete ends it at once.
- [ ] Standalone with live input.
- [ ] Meter look at 800 × 500 and 1600 × 1000. At 800: the header has no Analyzer caption, and the preset names show in full.
- [ ] Every factory preset in the listening pass (table in § 4).
- [ ] Mono Low End on a mono track: the whole signal is cut below 120 Hz (C2).
- [ ] Host text in Logic (AU) and Reaper (VST3): `1.20 kHz`, `+3.0 dB`. Typing `1k` and `-3 dB`.
- [ ] French spot read in the Standalone, including "signal central" and the preset bar (§ 5).
- [ ] zh at 800 px: 处理前 / 处理后 / 处理前+后 in the analyzer segment.

## 2. Hosts and layouts (COMPAT-02)

| Host | Track | Load | Every factory preset | Save + reopen session |
|---|---|---|---|---|
| Logic AU | mono | [ ] | [ ] | [ ] |
| Logic AU | stereo | [ ] | [ ] | [ ] |
| Reaper VST3 | mono | [ ] | [ ] | [ ] |
| Reaper VST3 | stereo | [ ] | [ ] | [ ] |

- [ ] Reaper: render offline at 96 kHz once with Rumble Cut loaded — no error, no silence.

## 3. The comma call (VERIFICATION-4.1 Issue 3)

Typing `1,200` into the host's frequency field reads 1.2 Hz and clamps to 10 Hz.

- **(a) Keep — recommended.** Comma = decimal point, as JUCE's default parser and the page's own entry do. French `0,7` works. No change.
- **(b) Thousands rule.** A comma followed by exactly three digits and nothing else is a thousands separator (`1,200` → 1200). Cost: French `1,250` meaning 1.25 then reads 1250.

Exponents (`1e3` → 1) are unchanged either way.

**Call:** ( ) a  ( ) b

## 4. Listening pass (FUNC-07, QUAL-01)

Current values (engineering units, b01 up):

| Preset | Bands | Keep / re-voice | Change (Hz / dB / Q / slope) |
|---|---|---|---|
| Default | flat | | |
| Vocal Presence | LC 90 18 · bell 280 −2.5 Q1.2 · bell 3.5k +3 Q0.9 · HS 11k +2 | | |
| Kick Tighten | LC 30 24 · bell 62 +3 Q1.4 · bell 380 −5 Q1.8 · bell 3.8k +4 Q1.6 | | |
| De-Mud | bell 220 −3 Q1 · bell 450 −2 Q1.6 | | |
| Air Shelf | HS 12k +3 | | |
| Rumble Cut | LC 28 96 | | |
| Telephone | LC 300 48 · BP 1.2k Q0.8 · HC 3.4k 48 · auto gain on | | |
| Hum Notch 50 Hz | notch 50 / 100 / 150 Q30 · 200 Q25 | | |
| Hum Notch 60 Hz | notch 60 / 120 / 180 Q30 · 240 Q25 | | |
| Gentle Master Tilt | LC 20 12 · tilt 1k +2 (span) | | |
| Mono Low End | LC 120 24, Side | | |
| Side Air | bell 250 −1.5 Mid · HS 9k +2.5 Side | | |
| L-R Pair Match | bell 180 −1.5 Q1.2 Left · HS 6k +1.5 Right | | |

Rules for a re-voice: |gain| ≤ 5 dB, bands ascending in frequency, never output gain. A re-voice that changes a preset's *defining feature* (FC2: e.g. Rumble Cut's 96 dB/oct, Mono Low End on Side) needs you to say so.

## 5. French read (UI-05)

Rows to reword (id → new text), or "none":

-

After this, fr flips to `reviewed: true` on every row (54 today). zh stays `'mt'`.

---

## Results

Taylor, in session, 2026-11-16: **"all pass"**, plus one change request.

| Section | Result |
|---|---|
| § 1 VERIFICATION-4.1 checklist | All ✓ |
| § 2 Logic AU / Reaper VST3, mono + stereo; Reaper 96 kHz offline render | All ✓ (COMPAT-02 macOS hosts) |
| § 3 Comma call | (a) Keep: no change to `ParamText.h` |
| § 4 Listening pass | All 13 presets keep; no re-voice (FC1 pin unchanged, bank hash unchanged) |
| § 5 French read | No rewording; fr flipped to `reviewed: true` (52 rows) |

**Change request (deviation from PLAN-4.2 D5, taken on Taylor's direct request):** a click or drag on a node must not solo its band; listen on a held node needs Shift (Shift-click and hold, or Shift pressed during the hold). Follow-up answers (AskUserQuestion): Shift is momentary (releasing Shift or the mouse ends it); the two new French sentences describing it were read and approved, so they are `reviewed: true` too.

Implemented in `Source/ui/public/index.html` (page only, no C++; no Windows re-dispatch needed under D1) and the Listen tooltip / display aria text in `i18n.js`. Gated by the new editor-bench row E-listen42 (13 checks); E-listen33 and E-listen33-aria now drag with Shift. Control: the HEAD page fails E-listen42 7 / 13 (`execute-4.2/editor-bench/control/`).
