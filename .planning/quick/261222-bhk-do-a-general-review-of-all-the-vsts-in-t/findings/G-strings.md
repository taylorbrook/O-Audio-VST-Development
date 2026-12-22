# G-strings — O-Bowed, O-Contrabass, O-Lyrica, O-simplePhysicalModelSynth, bow-friction

Method: the DSP source was read, then each shipping processor was compiled unmodified (release, JUCE 8.0.15) into a scratch command-line host and driven through `processBlock` with MIDI and automation. Unless noted, tests ran at 48 kHz with 512-sample blocks. "Measured" numbers come from those runs. No listening was done and no DAW was used. Paths are relative to the repo root.

### O-Bowed (v1.10.6) — Needs work
Dual-rail bowed waveguide at 2x, with hyperbolic or elasto-plastic friction, a body bank and sympathetic strings. Core tuning is excellent: within 1.2 cents from E2 to C7 at 44.1, 96 and 192 kHz. Pitch bend is accurate (200 c) and is not disturbed by Position or Brightness changes. Note allocation is broken.
Read: string, voice, synthesiser, friction, body, sympathetic, humanize, width, processor to the end of `processBlock`, CODE_REVIEW, NOTES. Not read: editor, tuning engine internals, preset values.

- **[O-Bowed-1] High · measured · new** — Notes are silently dropped after 8 notes, even when the earlier ones are released
  - Where: `plugins/O-Bowed/Source/PluginProcessor.cpp:275-279` (no `setVoiceStealingEnabled(true)`); voice hold at `Source/DSP/WaveguideString.cpp:312`
  - What happens: a detached 15-note scale from G2 (0.25 s notes, 0.3 s apart) at defaults sounds notes 1-8; notes 9-15 are bit-exactly silent. After 8 released low notes, a new note was still silent 4.2 s after release and sounded again at 7.2 s.
  - Why: `juce::MPESynthesiser` defaults `shouldStealVoices` to false, so with no free voice the note is discarded. Released voices stay busy until `energyEstimate` < 1e-7 (about -140 dB). WR-09 in CODE_REVIEW assumes stealing happens; it does not. O-Contrabass sets the flag at its `PluginProcessor.cpp:205`.
  - Fix: enable stealing, with a 2-5 ms fade on the stolen voice and an allocation-free steal (port `OContrabassMPESynthesiser`). Also free released voices near -90 dB.
- **[O-Bowed-2] High · measured · new** — A held note never recovers after CC11 reaches 0
  - Where: `modules/synthesis/bow-friction/cpp/BowModel.cpp:97-104`, called from `plugins/O-Bowed/Source/BowedStringVoice.cpp:358-361`
  - What happens: hold A3, CC11 to 0, then back to 127: -39.5 dB before, below -200 dB after, until the note is replayed. CC11 to 1 instead of 0 recovers fully. See bow-friction-1.
  - Fix: in the module.
- **[O-Bowed-3] Medium · measured · new** — Heap allocation on the audio thread while Brightness moves, and at note-on
  - Where: `plugins/O-Bowed/Source/DSP/WaveguideString.cpp:167`, called per 2x sample from `:178` and `:263`
  - What happens: a 0.5 s Brightness ramp on one held note made 1440 allocations. A fresh voice's first note makes 3 (this one, plus the bow-noise filter's first-use state, IN-02, known-open).
  - Why: `*coefficients = Coefficients<float>(b0,b1,a0,a1)` builds a heap-backed temporary. `prepare()` uses the allocation-free `std::array` form; this update does not, although CR-01 is marked fixed.
  - Fix: assign a `std::array<float, 4>`, or replace the filter with a plain one-pole.
- **[O-Bowed-4] Medium · measured · known-open (WR-02, WR-03)** — Sympathetic strings do not ring, so Width does nothing
  - Where: `plugins/O-Bowed/Source/DSP/SympatheticStringEngine.cpp:219`; `DAMP_POLE = 0.995` in `SympatheticStringEngine.h:64`
  - What happens: with Sympathetic Amount at 100 % and 8 strings, output level changes by under 0.01 dB and the L-R signal is -82 dB. With the amount at 0, Width 0 and Width 1 are bit-identical.
  - Why: the in-loop lowpass has a corner near 38 Hz, so loop gain at A4 is about 0.09. The sympathetic path is the only stereo source.
  - Fix: a much lighter loop filter with phase-delay compensation, scaled by sample rate; give the main voices some body or pan decorrelation.
- **[O-Bowed-5] Medium · measured · new** — Sub-Harmonics adds no sub-octave
  - Where: `plugins/O-Bowed/Source/DSP/SubHarmonicsGenerator.h:53-55`
  - What happens: A3 with the control at 0 -> 1: f0, 2f0 and 3f0 each rise about 9 dB. The f0/2 bin stays 67 dB below f0, the same as before. The control is mostly a level boost.
  - Why: a memoryless asymmetric tanh on a periodic input can only create energy at multiples of the input frequency.
  - Fix: a zero-crossing divider or a period-doubling term in the friction, plus level compensation.
- **[O-Bowed-6] Low · traced · new** — Humanize depth depends on host block size
  - Where: `plugins/O-Bowed/Source/DSP/HumanizeEngine.h:83-92` (`update`)
  - What happens: at a 4 Hz rate and 48 kHz, the RMS movement is about 3.9 times larger with 1024-sample blocks than with 64 (computed).
  - Why: a new white target is drawn per block; the smoother's output variance is alpha/(2-alpha), and alpha grows with block size.
  - Fix: scale the noise by sqrt((2-alpha)/alpha), or update at a fixed internal interval.

Still open in source, not repeated in detail: WR-04 (bow noise ignores the envelope), WR-06 (CC11 not applied to later notes), WR-09 (tail reported as 0 s).

**Opportunities**
- Friction is evaluated from the previous state with no stick/slip hysteresis. A solved friction curve with hysteresis is the natural next step for bow attacks and for the mode lock-in listed in NOTES.

### O-Contrabass (v1.12.7) — Needs work
Four-string bowed waveguide at 2x with dispersion, body bank and master chain. Voice stealing, block chunking and release behaviour are good (release level matches within 0.4 dB from 44.1 to 192 kHz). Pitch bookkeeping is the weak area.
Read: string, voice, synthesiser, all DSP headers, body, processor, CODE_REVIEW headings. Not read: `RtMPEInstrument.h` in full, editor, preset values.

- **[O-Contrabass-1] High · measured · new** — Any Position, Brightness, CC74 or Expression Macro change cancels pitch bend and string detune
  - Where: `plugins/O-Contrabass/Source/DSP/WaveguideString.cpp:140-167`, called from `:374` and `:385`; the offset is only re-applied while smoothing at `Source/BowedContrabassVoice.cpp:814` and `:855`
  - What happens: a note bent +100 c drops to 0 c the moment Bow Position, Brightness, CC74 or the Expression Macro moves, and stays there. With Detune A = +50, a Brightness move takes the note from +53.8 to +0.7 c.
  - Why: `updateDelayLengths()` rebuilds the rails from `currentFrequency`, set only in `trigger()`. With vibrato depth above 0 the length is rewritten every sample, which hides the fault (checked at 8 c).
  - Fix: store the last requested total delay in the string and have `updateDelayLengths()` split that.
- **[O-Contrabass-2] High · measured · new** — A held note never recovers after CC11 reaches 0
  - Where: `modules/synthesis/bow-friction/cpp/BowModel.cpp:97-104`, called from `plugins/O-Contrabass/Source/BowedContrabassVoice.cpp:638`
  - What happens: A1 at -32 dB; CC11 to 0 and back to 127 leaves it at -75 dB. Separately, CC11 sent before a note is ignored: CC11 = 20 first gives -32.7 dB, the same as no CC, against -44.2 dB when sent during the note.
  - Fix: bow-friction-1, and remember expression per channel for new notes.
- **[O-Contrabass-3] Medium · measured · new** — Low notes go badly sharp at high sample rates
  - Where: `plugins/O-Contrabass/Source/DSP/WaveguideString.cpp:52-54, 160-161, 184-185`
  - What happens: at 192 kHz, E1 is +36 c, D1 +214 c, B0 +478 c. At 96 kHz, E1 with Detune E = -1200 is +38 c. 48 kHz is correct down to A0.
  - Why: rail capacity is fixed at 8192 samples, but the string runs at twice the host rate; the neck rail for E1 at 192 kHz needs about 8390.
  - Fix: size the rails in `prepare()` from the sample rate and the lowest reachable pitch.
- **[O-Contrabass-4] Medium · measured · known-open (IN-07, understated)** — Deep notch at 800 Hz in mono, and at Width 0
  - Where: `plugins/O-Contrabass/Source/DSP/StereoWidth.h:119-131`
  - What happens: relative to the left channel at Width 1, the mono sum loses 31 dB at 800 Hz and 16-17 dB at 700 and 900 Hz. Width 0 gives the same hole in both channels. This affects string tone, not only bow noise as IN-07 says.
  - Why: mid is (x + allpass(x))/2, which cancels where the allpass reaches 180 degrees.
  - Fix: use the dry signal as mid and the allpass output, scaled by Width, as side.
- **[O-Contrabass-5] Medium · measured · known-open (NOTES)** — Pitch wheel range is fixed at +/-24 semitones
  - Where: `plugins/O-Contrabass/Source/PluginProcessor.cpp:212`
  - What happens: a full wheel is two octaves, with no parameter to change it. O-Bowed, O-Formant and O-Reed use 2.
  - Fix: default to 2 with a range parameter. This changes existing sessions that contain bend data.
- **[O-Contrabass-6] Low · measured · new** — Notes run sharp from approximate filter compensation
  - Where: `plugins/O-Contrabass/Source/DSP/WaveguideString.cpp:146-156`; coefficient set per block at `Source/BowedContrabassVoice.cpp:685`
  - What happens: default patch at 44.1 kHz: +3.8 c at E1, +6.4 c at C4, +12 c at G4, +15.5 c at C5. About half that at 96 kHz. With String Stiffness 0, low notes are within 1 c.
  - Why: compensation uses approximate group delay instead of phase delay at the fundamental. By reading, the dispersion coefficient also changes after the note-on length is computed, without a length update; the two causes were not separated.
  - Fix: compensate with phase delay at f0 and recompute the length after the coefficient changes.
- **[O-Contrabass-7] Low · measured · new** — Each voice allocates 8 times on its first rendered block
  - Where: body mode filters, `plugins/O-Contrabass/Source/DSP/BodyResonator.cpp:123` (allocation occurs in `IIR::Filter::check()` from `processBlock`)
  - What happens: 32 allocations in total across the 4 voices, then none. Steals add none.
  - Why: default-constructed `IIR::Filter` is first order; its state is resized when second-order coefficients first run.
  - Fix: install second-order coefficients before `prepare()`.

### O-Lyrica (v2.6.10) — Needs work
Plucked dual-rail waveguide harp with material models, sympathetic resonators, glissando and effects. Loop length is accurate and decay is consistent below C5, but the loop sign is wrong. Reverb decay is steady across sample rates (6.0-6.2 s).
Read: string, stiffness, exciter, sympathetic, voice, synthesiser, `processBlock`, effects, most of the glissando controller. Not read: editor, tuning import/export, preset values.

- **[O-Lyrica-1] High · measured · new** — Every note sounds one octave low, with odd harmonics only
  - Where: `plugins/O-Lyrica/Source/DSP/WaveguideString.cpp:192` (and `:177`); `calculateRailDelay()` at `:600-617`; output tap at `:266`
  - What happens: MIDI 57 (220 Hz) at defaults has partials at 110, 330, 550 and 770 Hz. Energy at 220 Hz is over 115 dB below the 110 Hz partial. Same pattern at MIDI 45, 69 and 81.
  - Why: the nut inverts and the bridge does not, so the round trip has a net sign of -1 while its length is one full period of the target pitch. Such a loop resonates at f/2, 3f/2, 5f/2.
  - Fix: invert at both ends and take the output from one rail (`upperOut`) rather than the sum. Tested in a scratch copy: 220 Hz at +2.2 c, even and odd harmonics present, f/2 absent, DC negligible. Flipping only the nut sign is not enough: the summed output then cancels the fundamental and leaves DC. This changes the pitch and tone of every preset and existing session, so it needs a product decision and a listening pass.
- **[O-Lyrica-2] High · measured · new** — Heap overrun when the host block exceeds the prepared size
  - Where: `plugins/O-Lyrica/Source/HarpSynthVoice.cpp:718`; buffer sized at `:69`; no chunking at `Source/PluginProcessor.cpp:929`
  - What happens: prepared at 512, called with 1024: AddressSanitizer reports a heap-buffer-overflow write on the first note. A 512 block is clean.
  - Fix: split `processBlock` into chunks of at most the prepared size, as O-Bowed and O-Contrabass now do.
- **[O-Lyrica-3] Medium · measured · new** — Sympathetic resonators detune when more than one voice drives them
  - Where: `plugins/O-Lyrica/Source/DSP/SympatheticResonance.cpp:347-363`
  - What happens: a 440 Hz resonator peaks at 439 Hz with one driving voice, 881 Hz with two and 1325 Hz with three; response at 440 Hz falls about 24 dB. Response is also 6 dB higher at 96 kHz than at 48 kHz. Affects octave and fifth chords.
  - Why: each driving voice calls `processSample` on the target's single filter, so it advances several times per sample. `energyDecay` is a fixed per-sample value.
  - Fix: sum all drivers into the slot input, then run each resonator once per sample. Derive the decay from the sample rate.
- **[O-Lyrica-4] Medium · measured · new** — Notes started with the pitch wheel held are not bent
  - Where: `plugins/O-Lyrica/Source/HarpSynthVoice.cpp:142` (wheel argument ignored); `:545-561`
  - What happens: wheel at full before the note gives +2 c; moving it during the note gives +202 c. By reading, a wheel move also discards the note's Note Expression and Humanize pitch offsets, because frequency is recomputed from the tuning table alone.
  - Fix: apply the wheel in `startNote`, and keep the per-note ratio as a separate multiplier.
- **[O-Lyrica-5] Medium · measured · new** — Changing Delay Time clicks
  - Where: `plugins/O-Lyrica/Source/DSP/DelayProcessor.cpp:70-74`, set per block at `Source/PluginProcessor.cpp:1047`
  - What happens: a 0.2 -> 0.3 s step, or a 1 s ramp from 0.2 to 0.5 s, produces sample jumps as large as the signal peak (0.26 on a 0.26 peak; 0.005 when static).
  - Fix: smooth the delay per sample, or crossfade two taps.
- **[O-Lyrica-6] Medium · measured · new** — Scale-Locked glissando allocates on the audio thread
  - Where: `plugins/O-Lyrica/Source/HarpSynthVoice.cpp:322, 347-359, 373-380`; `Source/DSP/TuningEngine.cpp:847-857`
  - What happens: 12 allocations for two notes with Scale-Locked on; none in the plain, voice-steal, free-glissando, tone-automation or reverb-automation tests.
  - Fix: fixed `std::array` buffers with a count.
- **[O-Lyrica-7] Low · traced · new** — Per-note velocity and Humanize offsets on Brightness, Decay and Attack Noise are lost at once
  - Where: set at `plugins/O-Lyrica/Source/HarpSynthVoice.cpp:211-229`; overwritten at `:573-600`, called from `:659`
  - What happens: the first render block writes the raw parameter values back. Velocity still changes tone through the exciter, so the loss is partial.
  - Fix: store per-note multipliers and apply them in `updateParametersFromAPVTS`.
- **[O-Lyrica-8] Low · measured · new** — Dense playing can exceed full scale
  - Where: `plugins/O-Lyrica/Source/PluginProcessor.cpp:1087` (master gain is the last level stage)
  - What happens: 12 notes at velocity 110, default settings, peak at 1.60 (+4 dBFS).
  - Fix: a gentle output limiter, or lower per-voice gain. O-Lyrica-1 should be fixed first because it changes level.

**Opportunities**
- Treble decay is set by three in-loop lowpass filters, not Decay Time: at 20 s, C5 rings 6.3 s, C6 1.0 s and C7 0.13 s. Scaling the filter cutoffs with pitch would restore the top octaves.
- Pluck Position only balances the excitation between the rails, so it does not place the comb notches of a real pluck point. Injecting at a delay offset would.

### O-simplePhysicalModelSynth (v1.5.2) — Minor issues
Exciter-resonator teaching synth: pluck, strike or bow-noise into a Karplus-Strong string or modal bank. String tuning is within 0.1 c from E1 to A5 at 44.1, 96 and 192 kHz. Bend is accurate and showed no block-rate zipper. No allocations in the note and steal tests.
Read: all DSP headers, processor, synthesiser, CODE_REVIEW. Not read: editor, visualiser, preset values.

- **[O-simplePhysicalModelSynth-1] Low · measured · new** — Pluck and Bow get quieter as the sample rate rises
  - Where: `plugins/O-simplePhysicalModelSynth/Source/PluckExciter.h:78`; Bow noise in `Source/BowNoiseGenerator.h`
  - What happens: from 44.1 to 192 kHz, Bow drops about 6 dB on every note and Pluck 2-7 dB depending on the note. Strike changes by about 2 dB or less.
  - Why: white noise of fixed amplitude spreads over a wider band, so less lands in the audible range.
  - Fix: scale the noise by sqrt(sampleRate / 44100).
- **[O-simplePhysicalModelSynth-2] Low · traced · new** — DC blocker corner rises with sample rate
  - Where: `plugins/O-simplePhysicalModelSynth/Source/StringResonator.h:197`
  - What happens: the fixed 0.995 pole puts the corner at 35 Hz at 44.1 kHz, 76 Hz at 96 kHz and 153 Hz at 192 kHz. E1 loses about 12 dB at 192 kHz (computed).
  - Fix: `R = exp(-2*pi*20/sampleRate)`.
- **[O-simplePhysicalModelSynth-3] Low · measured · new** — Dense playing exceeds full scale
  - Where: output stage in `plugins/O-simplePhysicalModelSynth/Source/PluginProcessor.cpp`; no limiter
  - What happens: 12 notes at velocity 127, default settings, peak at 1.95 (+5.8 dBFS).
  - Fix: lower per-voice gain or add a soft limiter.
- **[O-simplePhysicalModelSynth-4] Low · traced · new** — Voice steal cuts the old note with no fade
  - Where: `plugins/O-simplePhysicalModelSynth/Source/PhysicalModelVoice.h:193-200`
  - What happens: the hard-stop path resets the voice, so a loud ringing note ends in one sample. The step was not measured.
  - Fix: a 2-5 ms fade before reuse.

Still open in CODE_REVIEW: IN-01 (Bow leaves Color, Position and Velocity inert), IN-02 ("Waveguide" string model does nothing), IN-05 (position comb clamps low notes at 96 kHz and above).

**Opportunities**
- Decay sets gain per pass, so ring time shrinks as pitch rises. Deriving the gain from a target decay time would make the keyboard even.

### modules/synthesis/bow-friction (v1.0.0) — Needs work
Small, allocation-free hyperbolic friction junction plus a bow envelope. The friction code is bounded and behaved well in both bowed plugins across sample rates. The envelope has one serious state bug.
Read: all code and `module.yaml`.

- **[bow-friction-1] High · measured · new** — Bow speed of zero latches the bow off
  - Where: `modules/synthesis/bow-friction/cpp/BowModel.cpp:97-104`
  - What happens: once `setBowSpeed(0)` is called on an active bow, later non-zero speeds have no effect until the next note. Measured in O-Bowed-2 and O-Contrabass-2. By reading, a note started at speed 0 has the same problem.
  - Why: the velocity multiplier is recovered as `v_bow_target / bowSpeedParam`. At zero both are lost, and the `> 0.0001f` guard then skips every later update.
  - Fix: store the multiplier from `startBow()` in its own member and compute `v_bow_target = speed * multiplier`.
