# Hands-on: dynamic-eq (O-ParametricEQ 0.12.0)

For Taylor, before or during `/improve-milestone O-ParametricEQ` (verify). The installed bundles are `O-ParametricEQ-dev.vst3` / `.component`, 0.12.0, from the Wave 9 battery (`execute/battery/`). The automated evidence is in SUMMARY.md; this list covers what only ears, eyes and a real host can check.

## 0. Before you start

- [ ] **Restart the DAW.** If Logic or Reaper was open during the Wave 9 install, quit it completely and reopen it, so the host loads 0.12.0 rather than a cached 0.11.0. Logic caches AU I/O per version; 0.12.0 is a new version, so no cache clear is needed beyond the install's.
- [ ] Check the version in the plugin header / host plugin info: **0.12.0**.

## 1. De-ess on vocals (Logic AU and Reaper VST3)

The preset: Bell 6.5 kHz, Q 2, 0 dB static; range −8 dB, Auto threshold on at 0 dB rel, attack 1 ms, release 80 ms, Stereo. No output gain.

- [ ] **Logic AU:** load "De-ess" (#14) on a sibilant vocal. The "s" / "t" / "sh" sounds are tamed, and the vowels are unchanged.
- [ ] **Reaper VST3:** the same, on the same vocal. It should sound the same as in Logic.
- [ ] **Voice-alone trim (~0.5 dB):** on a sustained, sibilance-free passage, De-ess still trims the 6.5 kHz region by up to ~0.5 dB on the loudest moments (FC2d measured 0.48 dB against its 0.5 dB bar). Listen for dullness on sustained bright vowels. If it is audible, the fix is a threshold call (e.g. +2 – 3 dB rel), not a code change.
- [ ] Watch the display: a ring on band 1, the span fill under the bell, the live curve dipping on each sibilant, and the readout "… · −x dB dyn".
- [ ] Transport start: with Auto on, the threshold settles within ~0.35 s (fast start). Check that the first syllables after pressing play are not over-cut.

## 2. Dynamic shelf on a drum bus

- [ ] A Low Shelf (or High Shelf) on a drum bus with range −6 dB, a manual threshold just under the kick / cymbal peaks, attack ~5 – 10 ms, release ~100 – 150 ms. The shelf ducks on hits and recovers between them, with no zipper, click or pumping artefact other than the intended movement.
- [ ] Try a positive range (+4 dB) on a High Shelf: the air lifts on loud hits (upward expansion of the region).
- [ ] At 96 dB/oct, check the shelf still moves smoothly (no grit on fast transients).

## 3. Auto threshold across a quiet → loud passage (fast start)

- [ ] Arm a Bell with Auto on at 0 dB rel and range −6 on material that goes from quiet to loud (a verse into a chorus).
- [ ] The threshold follows the level: the band acts on peaks *relative to* the passage, not on the absolute level, so the chorus is not simply cut harder all the time.
- [ ] After a stop / start or a bypass toggle, the band settles in about a third of a second, not several seconds.
- [ ] Pause the playback (silence) and resume: the average is frozen through silence, so the band does not over-cut on resume.

## 4. 50 Hz range / threshold edit steps (ungated)

The harness measured 4 – 66× d2 on a 50 Hz tone for range / threshold edits (range −12 ↔ 0 is 21 – 66×; threshold −30 ↔ −10 is 3.7 – 5.1×). These are 5 ms raised-cosine moves of up to 12 dB on a low tone; the spec gates edits at 1 kHz only.

- [ ] On a bass or kick with a dynamic Low Shelf / low Bell acting, sweep or jump the Range and Threshold fields, and automate them in the host. Listen for a thump or click on each edit.
- [ ] If it is audible, note which edit and how fast; the follow-up is a longer edit slew for low bands (a design change for a later patch).

## 5. Tone bias (~2.3 dB)

With attack shorter than release, the power follower rides a steady tone's peaks: at 10 / 150 ms a steady tone reads ~2.3 dB over its RMS, so the band acts ~2.3 dB earlier than the dial says on sustained tones.

- [ ] On a sustained synth pad or sine, set a manual threshold just above the measured level and confirm the band starts acting ~2 dB before you expect it to. Decide whether it reads as a problem (it does not affect relative Auto use, which carries the bias on both sides).

## 6. The Dynamics row in French

Eight fr keys are Claude's drafts, marked `reviewed: false` in `Source/ui/public/js/i18n.js` (every other fr row is `true`): the Dynamics caption and the tooltips / aria for Auto threshold (Seuil auto), Threshold (Seuil), Range (Plage), Attack (Attaque), Release (Relâchement), plus the unit tokens.

- [ ] Switch the UI to French, select a Bell band, hover each of the five row-2 controls and read the tooltips.
- [ ] Flip the language on a Notch band too (row 2 is hatched / disabled, "—").
- [ ] Mark the 8 keys `reviewed: true` (or give the corrections) once read.

## 7. Polish visuals

- [ ] **Rings:** an armed band's node has a pigment ring, solid while the band moves (|live| ≥ 0.1 dB), dashed when idle. On the SELECTED node it sits 2.5 px outside the ink selection ring.
- [ ] **Static line:** while a band shows a live curve, its static response stays as a faint thin line under it.
- [ ] **Ghost:** a hollow small circle at the live gain (static gain + live offset), never draggable: clicking it creates a band at the plot instead. On a shelf it sits at the live plateau gain, not on the curve at f0.
- [ ] **Halo:** on a listened dynamic band, the listen halo passes under the dyn ring (the ring stays crisp); with reduced motion on, the static halo sits outside the ring.
- [ ] At 800 × 500 (the minimum size) the display still reads with the taller strip (129 px). If it feels cramped, raising `kMinHeight` is a call for you.

## 8. Owed from 4.2: Shift-to-listen in a host

- [ ] **Logic AU and Reaper VST3:** Shift-click and hold a node, and also press Shift during a plain drag. Listen follows, and ends on Shift up and on release.
- [ ] If a host swallows the Shift `keydown` / `keyup`, Shift-at-press still works; only the mid-hold toggle with a still mouse is lost. Note which host.
- [ ] Known minor (VERIFICATION-4.2 Issue 1): Shift+Delete while holding a node can re-solo the deleted band until release.

## Results

(Fill in at the sitting.)
