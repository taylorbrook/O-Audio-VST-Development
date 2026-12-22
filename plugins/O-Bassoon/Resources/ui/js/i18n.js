/*
   This file is part of O-Bassoon, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU Affero General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU Affero General Public License for more details.

   You should have received a copy of the GNU Affero General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
// ============================================================================
// i18n.js — O-Bassoon page labels and hover-help, English + French (v1.2.2)
//
// ── v1.7.1: HELP TEXT AFTER THE 1.7.0 RE-VOICING (2026-12-22) ────────────────
// tip.breath, tip.tone, tip.release and tip.voices described the old sound
// engine and are rewritten in all three languages: fr reviewed: false, zh-Hans
// 'mt', until somebody has read them. The other tips were checked against the
// 1.7.1 source and still hold. The v1.2.2 note below describes the old text.
//
// ── v1.2.2: STAGE O, item 36 (2026-08-31) ───────────────────────────────────
// tip.breath said CC2 "takes over" the knob. BassoonVoice.cpp:167 composes
// breathSmoother's target as lastUiBreath * cc2Normalised — a PRODUCT: with the
// knob at 0 a breath controller does nothing, with CC2 at 0 the knob does
// nothing. aria.breathMeter already said so ("UI breath × CC2"); the tip now
// says the same thing in tip form (knob = ceiling, CC2 scales it, both above
// zero) and keeps the true half of the old sentence (the knob alone applies
// again 500 ms after CC2 stops, BassoonVoice.cpp:202-207). French rewritten
// in the same commit, reviewed: false again — a meaning change. Tip height
// at the 260 px cap, measured by tests/ui_tip_render_check.js: en 153.2 ->
// 219.9 px, fr 136.5 -> 219.9 px; bottom clearance 270.8 / 287.5 -> 204.1 px,
// right clearance 117.0 px unchanged, still inside the 900 x 600 frame.
// check-ui-labels byte-identical to its baseline, 0 non-label elements moved.
// No caption, CSS or other version site changed.
//
// ── v1.2.1: FRENCH QA PASS (Stage N, 2026-08-31) ────────────────────────────
// Every fr entry read against its en and against scripts/i18n-fr-glossary.js.
// Changed: 16 entries (5 terminology, 6 typography, 4 grammar/idiom,
// 1 meaning). sameAsEn: kept 4, translated 0. termNote exemptions: 0.
// Left as drafted: the rest. reviewed: false throughout — no native speaker yet.
// i18n-fr-lint --plugin O-Bassoon: 26 findings (11 T4, 9 T7, 2 T5, 2 G1, 2 F1)
// -> 0, --strict exit 0.
//
// The decisions the next reader needs:
//
//   RELÂCHE -> RELÂCH.  The glossary settles Release as Relâchement (Relâch.),
//     and the root term does NOT fit here: measured with Range.selectNodeContents
//     on the real .knob-label at the shipping 900 x 600 frame, RELÂCHEMENT is
//     79.81 px against this box's 78 px max-width — it ellipsises, silently, the
//     half a spill check cannot see. RELÂCH. is 45.59 px, which is 3.64 px
//     NARROWER than the old RELÂCHE (49.23) and 1.35 px narrower than English
//     RELEASE (46.94). Six of the ten captions now shrink into French rather
//     than five. No CSS was touched; Stage N touches none.
//   Relâchement in the TIP TITLE, Relâch. in the caption. The header rule above
//     ("the title is the page's caption") holds for a caption that DISAGREES
//     with the parameter name. This caption is the same word with letters
//     missing, and a 260 px tooltip is where the full term belongs (Stage M2
//     correction 9). Relâch ⊂ Relâchement, so the pair holds by stem. There is
//     no aria-label on any knob here, so WCAG 2.5.3 label-in-name has no
//     accessible name to compare against and does not decide the period.
//   CARACTÈRE stays. The head-noun choice recorded below was re-measured, not
//     inherited: 61.97 px against a 78 px cap, ATTACK CHAR 72.98 px. The
//     v1.2.0 header's whole width table reproduced to the hundredth.
//   ADSR stage names in tip.attack. "ni décroissance ni palier" became "ni
//     étage de déclin ni étage de maintien" — the glossary's textbook ADSR
//     (Déclin / Maintien), and BassoonVoice.cpp:101 really is {attack, 0, 1,
//     release}. tip.release keeps "décroissance" deliberately: there the word
//     names the modal resonance tail's decay, not an envelope stage.
//   "filtrée dans le grave" -> "filtrée en passe-bas" in tip.attackChar. The
//     English says low-passed and Exciter.cpp:50 is a 1-pole LP at 600 Hz;
//     passe-bas is the French term for it.
//   tip.depth had DROPPED the English's "bends the pitch" (Stage N2 correction
//     19). "L'amplitude du vibrato de part et d'autre de la note" became "De
//     combien le vibrato écarte la hauteur de part et d'autre de la note".
//   Bodies are not matched against the glossary TERMS table, and two loanword-
//     free renderings were kept on purpose: "le grain des modes aigus" for the
//     reed buzz in tip.tone, and "traîne de résonance" for the modal tail in
//     tip.release. Both read as French audio prose; neither is a caption.
//   26 U+00A0 landed, all inside fr string VALUES: 12 before a colon, 2 before
//     a semicolon, 12 between a number and its unit. Applied by a state machine
//     over the fr: { } blocks, never a regex over the file — ' , % and every
//     unit appear in the English bodies and in this header. Audited afterwards:
//     grep for U+00A0 outside a t:/b: line returns 0, and importing both
//     revisions and comparing shows 0 en values, 0 keys, 0 TIP_BINDINGS rows,
//     0 I18N_EXEMPT rows and 0 reviewed/sameAsEn flags changed.
//   The one U+00A0 that could have moved geometry is in label.about.blurb
//     ("16 voix"), which makes that pair unbreakable inside a card the header
//     below pins at three line boxes. Measured after: 3 lines and a 242.13 px
//     card in BOTH languages, unchanged. check-ui-labels' output is
//     byte-identical to its pre-change baseline, 0 non-label elements moved.
//   Tip clearance, measured before and after through the committed render gate:
//     three French bodies gained one 16.7 px line box (tip.depth, tip.attack,
//     tip.release). The tightest French bottom clearance went 97.1 -> 80.4 px
//     and the tightest right clearance is unchanged at 29.0 px. 198 PASS,
//     0 FAIL, all three negative controls firing, before and after.
//
// An ES module that EXPORTS ONLY. It must never self-execute: a bare top-level
// statement here throws out of module evaluation and takes every later
// initializer on the page with it (pattern_module_toplevel_init_tdz). This
// plugin's controller is ONE inline <script type="module"> in index.html — the
// O-Bitrot / O-AnalogSaturation shape, not the O-Tapestop one — so that failure
// mode would take the WHOLE UI, not a panel of it. check-i18n assertion 7
// enforces the export-only rule.
//
// FILENAME: no hyphen. juce_add_binary_data STRIPS hyphens rather than
// converting them to underscores, so a second file named i18n-fr.js would have
// to be reached as the symbol i18nfr_js (critical_binary_data_strips_hyphens).
// One combined file for both languages sidesteps the question entirely.
//
// ── v1.2.0 ADDS HOVER-HELP, AND THE COPY IS ONLY HALF OF IT ─────────────────
//
// v1.0.0 carried no data-tip and no data-tooltip anywhere — only three native
// title= attributes, which contract §4 DELETES rather than localizes — and
// v1.1.0 localized the page with I18N and TIP_BINDINGS both empty, which was
// this plugin's correct state rather than a gap.
//
// v1.2.0 authors twelve tips here: the ten APVTS parameters plus #gear-btn and
// #lang-select. That alone would have shipped TWELVE INVISIBLE STRINGS. canon
// v2's applyI18n() writes data-tip-title and data-tip onto the anchors named in
// TIP_BINDINGS and stops there; the thing that reads those attributes and
// paints a surface is per-plugin code, and until v1.2.0 this page had no
// #tooltip element, no .tooltip rule and no hover handler at all. All three
// standing gates would have stayed green through it — check-i18n only counts
// bindings, check-ui-labels has no tooltip awareness whatsoever, and
// boot-all-uis counts aria-label and title and never data-tip. So the renderer
// lands in index.html in the SAME commit as this table, and
// tests/ui_tip_render_check.js is the gate that can actually see a rendered
// tip.
//
// COPY IS textContent ON EVERY PATH — never innerHTML. check-i18n assertion 9
// rejects any innerHTML reference here and any string literal containing an
// angle bracket, so machine-drafted French cannot open a markup path. The one
// innerHTML site the controller had (the tuning-panel load-failure notice) was
// rebuilt with createElement + setLabel in the same commit.
//
// ALL FRENCH IS MACHINE-DRAFTED AND FLAGGED `reviewed: false`. No native
// speaker has read it. `node scripts/check-i18n.js` prints the worklist.
// ============================================================================

export const LANGUAGES = ['en', 'fr', 'zh-Hans'];

// ============================================================================
// I18N — hover-help copy. {en:{t,b}, fr:{t,b,reviewed}}: a title and a body.
//
// AUTHORED IN v1.2.0. Until then this table was empty and TIP_BINDINGS was
// empty with it, which was this plugin's correct state rather than a gap —
// v1.0.0 carried no data-tip anywhere, only three native title= attributes
// that contract §4 deletes.
//
// ── THE TITLE IS THE PAGE'S CAPTION, NOT THE PARAMETER'S NAME ───────────────
//
// Every title below is byte-identical to the .knob-label above the same knob,
// because that is the word the user is reading. The APVTS display names are
// longer and section-qualified ("Vibrato Rate", "Attack Character") and appear
// only in the host's automation lane, which no one is looking at while hovering
// a knob.
//
// ── WHERE THE RANGES COME FROM ──────────────────────────────────────────────
//
// Every body ends with the range and unit, taken from .planning/params.tsv (the
// runtime parameter dump, not a regex over createParameterLayout). Four of the
// ten parameters carry an EMPTY `label` in the dump — breath, tone,
// attack_character and voice_count — so their units were recovered from the
// page's own formatter rather than invented: PARAMS in index.html declares
// `unit: ''` for the first three (index.html:813-815) and `unit: '', isInt:
// true` for voice_count (index.html:818), and formatValue (index.html:907)
// appends nothing. They are genuinely unitless — a 0..1 normalised control and
// a count — and the bodies say "0 to 1" and "1 to 16 voices" accordingly.
//
// One divergence between the dump and the page is deliberate and is NOT a
// defect: vibrato_depth's APVTS label is " cents" while the page's readout
// renders " c" (index.html:811). The body spells the unit out, because a
// tooltip is where a user learns what the abbreviation on the readout means.
//
// ── D-01 ARM 1 STILL NEVER FIRES ON THIS PLUGIN ─────────────────────────────
//
// O-Bassoon has NO AudioParameterChoice: nine AudioParameterFloat and one
// AudioParameterInt. There is no host automation-lane option string anywhere
// for a French body to disagree with. The one place a body names a control's
// end points — attack_character's Soft / Tongued — names the PAGE's own
// end-labels, which are LABELS entries and therefore localized, so the French
// body says "de Doux à Détaché" to match what the page beside it is showing.
//
// ── THE BODIES DESCRIBE THIS MODEL, NOT A GENERIC EFFECT ────────────────────
//
// This is a physical model, so several of these knobs name a modelling quantity
// rather than a familiar effect control and the tooltip is the only place a user
// can learn what one does. Each body was written against the DSP that implements
// it — Vibrato.cpp, NoiseExciter.cpp, ModeBank.cpp, Exciter.cpp and
// BassoonSynthesiser.h — rather than from the parameter's name, and each states
// something a user cannot discover by turning the knob:
//
//   rate         at 0 Hz the LFO stops with a RANDOM per-note phase, so the
//                vibrato freezes into a fixed detune instead of switching off
//                (Vibrato.cpp reset() + getCurrentCents()).
//   breath       level of every note (power 1.5, 0 = silent) and of its noise;
//                velocity is a separate per-note gain. Effective breath is
//                ui_breath x cc2, new notes included (BassoonVoice.cpp startNote);
//                moving the knob 500 ms after the last CC2 message hands the
//                sounding notes back to it (setExpression).
//   tone         a tilt of +-6 dB/oct on all 16 partials
//                (ModeBank.cpp updateToneTables).
//   attack char  snapshotted at note-on and velocity-biased by ±0.15
//                (Exciter.h startOnset, VELOCITY_BIAS_MAGNITUDE 0.3 halved by
//                the (velocity - 0.5) centring).
//   attack       there is no decay and no sustain stage: the ADSR is
//                {attack, 0, 1, release} (BassoonVoice.cpp startNote).
//   release      a fade over a tone that is still being driven, 4 ms at least
//                (BassoonVoice.h MIN_RELEASE_MS).
//   voices       the cap is met at note-on, release tails first, lowest and
//                highest held note last (BassoonSynthesiser.h noteOn).
// ============================================================================

export const I18N = Object.freeze({

    // ── Vibrato ─────────────────────────────────────────────────────────────

    'tip.rate': {
        en: { t: 'Rate',
              b: 'Speed of the pitch vibrato, a sine oscillator per voice that bends the whole mode bank up and down. Each note starts it at a random phase, so at 0 Hz the vibrato freezes into a small fixed detune rather than switching off — Depth at 0 is what silences it. 0 to 10 Hz.' },
        fr: { t: 'Vitesse',
              b: 'Vitesse du vibrato de hauteur, un oscillateur sinusoïdal par voix qui fait monter et descendre tout le banc de modes. Chaque note le démarre à une phase aléatoire : à 0 Hz le vibrato se fige en un léger désaccord constant au lieu de s’arrêter — c’est Profondeur à 0 qui le fait taire. 0 à 10 Hz.',
              reviewed: true },
    
        'zh-Hans': { t: '速率',
              b: '音高颤音的速度。每个声部有一个正弦振荡器，把整个模态组上下弯折。每个音符都以随机相位起振，因此 0 Hz 时颤音会冻结成一个固定的小失谐，而不是关闭——把深度设为 0 才让它静止。0 到 10 Hz。',
              reviewed: 'bt' },
    },

    'tip.depth': {
        en: { t: 'Depth',
              b: 'How far the vibrato bends the pitch either side of the note, in cents — 100 cents is one semitone. A bassoonist’s vibrato lives in the bottom fifth of this range; everything above that is a deliberate effect. 0 to 100 cents.' },
        fr: { t: 'Profondeur',
              b: 'De combien le vibrato écarte la hauteur de part et d’autre de la note, en cents — 100 cents font un demi-ton. Le vibrato d’un bassoniste se tient dans le premier cinquième de la course ; au-dessus, c’est un effet délibéré. 0 à 100 cents.',
              reviewed: true },
    
        'zh-Hans': { t: '深度',
              b: '颤音把音高向音符两侧弯折多远，以音分计——100 音分是一个半音。巴松演奏者的颤音处在这个范围最低的五分之一里，再往上都是刻意为之的效果。0 到 100 音分。',
              reviewed: 'bt' },
    },

    'tip.onset': {
        en: { t: 'Onset',
              b: 'The wait before the vibrato reaches full depth. Every note-on restarts the fade from nothing and ramps it in evenly over this time, which is the straight-then-warming entry a wind player makes. 0 to 2000 ms.' },
        fr: { t: 'Délai',
              b: 'L’attente avant que le vibrato atteigne sa pleine profondeur. Chaque note relance le fondu depuis zéro et le fait monter régulièrement sur cette durée : c’est l’entrée droite puis chaleureuse d’un instrumentiste à vent. 0 à 2000 ms.',
              reviewed: true },
    
        'zh-Hans': { t: '起始',
              b: '颤音达到全深度之前的等待时间。每次触键都让淡入从零重新开始，并在这段时间里均匀地引入，也就是管乐演奏者先平直、再逐渐加温的入音方式。0 到 2000 ms。',
              reviewed: 'bt' },
    },

    // ── Expression ──────────────────────────────────────────────────────────

    'tip.breath': {
        en: { t: 'Breath',
              b: 'How hard the instrument is blown. It sets the level of every note, sounding or new, and the breath noise follows the tone. Velocity adds each note’s own level on top. A MIDI breath controller (CC2) does not replace this knob: the effective breath is knob × CC2, and a new note picks up the last CC2 value. Turning the knob more than half a second after CC2 stops gives the sounding notes back to the knob alone. At 0 the instrument is silent. 0 to 1.' },
        fr: { t: 'Souffle',
              b: 'La force avec laquelle on souffle. Elle règle le niveau de toutes les notes, en cours ou nouvelles, et le bruit de souffle suit le son. La vélocité y ajoute le niveau propre à chaque note. Un contrôleur de souffle MIDI (CC2) ne remplace pas ce bouton : le souffle effectif vaut bouton × CC2, et une nouvelle note reprend la dernière valeur du CC2. Tourner le bouton plus d’une demi-seconde après l’arrêt du CC2 rend les notes en cours au bouton seul. À 0, l’instrument se tait. 0 à 1.',
              reviewed: false },
    
        'zh-Hans': { t: '气息',
              b: '吹奏乐器的用力程度。它设定所有音符的电平，无论是正在发声的还是新触发的，气息噪声也随音色一起变化。触键力度再决定每个音符自身的电平。MIDI 呼吸控制器（CC2）并不取代这个旋钮：实际气息等于旋钮 × CC2，新音符沿用最后一个 CC2 值。CC2 停止超过半秒之后再转动旋钮，正在发声的音符便重新只由旋钮决定。为 0 时乐器无声。0 到 1。',
              reviewed: 'mt' },
    },

    'tip.tone': {
        en: { t: 'Tone',
              b: 'The balance between low and high partials, on every note: a tilt of up to 6 dB per octave either way around 0.5, which is neutral. Low is a dark, rounded reed; high brings the upper partials forward. 0 to 1.' },
        fr: { t: 'Timbre',
              b: 'L’équilibre entre partiels graves et aigus, sur toutes les notes : une inclinaison allant jusqu’à 6 dB par octave de part et d’autre de 0,5, la position neutre. En bas, une anche sombre et ronde ; en haut, les partiels aigus passent au premier plan. 0 à 1.',
              reviewed: false },
    
        'zh-Hans': { t: '音色',
              b: '低阶与高阶分音之间的平衡，对每个音符都有效：以 0.5 为中性位置，向两侧倾斜，每八度最多 6 dB。低值是一支阴暗、圆润的簧片；高值把高阶分音推到前面。0 到 1。',
              reviewed: 'mt' },
    },

    'tip.attackChar': {
        en: { t: 'Attack Char',
              b: 'Morphs the start of the note between two excitation shapes: at 0 a soft 30 ms low-passed swell, at 1 a sharp 7.5 ms noise burst — a tongued articulation. Note velocity shifts the value by up to 0.15 either way, and the result is frozen at note-on, so automating it during a note does nothing. 0 to 1, Soft to Tongued.' },
        fr: { t: 'Caractère',
              b: 'Fait passer le début de la note d’une forme d’excitation à l’autre : à 0 une montée douce de 30 ms filtrée en passe-bas, à 1 une brève salve de bruit de 7,5 ms — un coup de langue. La vélocité décale la valeur de 0,15 au plus dans un sens ou l’autre, et le résultat est figé au début de la note : l’automatiser en cours de note ne change rien. 0 à 1, de Doux à Détaché.',
              reviewed: true },
    
        'zh-Hans': { t: '起音特性',
              b: '在两种激励形状之间渐变音符的开头：为 0 时是一次柔和的 30 ms 低通涌起，为 1 时是一记锐利的 7.5 ms 噪声爆发，也就是吐音式的发音。音符力度会把这个值上下移动最多 0.15，结果在触键瞬间被冻结，因此在音符进行中自动化它没有作用。0 到 1，从柔和到吐音。',
              reviewed: 'bt' },
    },

    // ── Envelope ────────────────────────────────────────────────────────────

    'tip.attack': {
        en: { t: 'Attack',
              b: 'How long the amplitude envelope takes to climb to full level once a note starts. There is no decay and no sustain stage — the envelope simply holds until the key is released — so this and Release are the whole shape. 0 to 2000 ms.' },
        fr: { t: 'Attaque',
              b: 'Le temps que met l’enveloppe d’amplitude à monter au niveau plein dès le début de la note. Il n’y a ni étage de déclin ni étage de maintien : l’enveloppe se tient simplement au niveau plein jusqu’au relâchement de la touche, si bien que ce réglage et Relâchement en constituent toute la forme. 0 à 2000 ms.',
              reviewed: true },
    
        'zh-Hans': { t: '起音',
              b: '音符开始之后，振幅包络爬到满电平需要多久。这里没有衰减段也没有延音段——包络只是保持到松键为止——所以起音和释音就是整个形状。0 到 2000 ms。',
              reviewed: 'bt' },
    },

    'tip.release': {
        en: { t: 'Release',
              b: 'How long the note takes to fade once the key is lifted. The tone keeps its colour while it fades. Settings under 4 ms still fade over 4 ms, so even the shortest one ends without a click. 0 to 3000 ms.' },
        fr: { t: 'Relâchement',
              b: 'Le temps de disparition de la note une fois la touche relâchée. Le son garde sa couleur pendant qu’il s’éteint. En dessous de 4 ms, le fondu dure tout de même 4 ms, si bien que le réglage le plus court se termine sans claquer. 0 à 3000 ms.',
              reviewed: false },
    
        'zh-Hans': { t: '释音',
              b: '松键之后音符淡出需要多久。淡出期间音色保持不变。低于 4 ms 的设定仍以 4 ms 淡出，因此最短的设定也不会产生咔哒声。0 到 3000 ms。',
              reviewed: 'mt' },
    },

    // ── Voicing & Output ────────────────────────────────────────────────────

    'tip.voices': {
        en: { t: 'Voices',
              b: 'The most notes that may sound at once. The limit is checked at each note-on: past it a voice is taken back with a very short fade, preferring one already in its release tail and otherwise the oldest note, sparing the lowest and highest where it can. Lowering the limit cuts nothing straight away: the next note takes back as many voices as needed. 1 to 16 voices.' },
        fr: { t: 'Voix',
              b: 'Le nombre maximal de notes pouvant sonner en même temps. La limite est vérifiée à chaque nouvelle note : au-delà, une voix est reprise en un fondu très bref, de préférence une déjà en fin de relâchement, sinon la plus ancienne, en épargnant si possible la plus grave et la plus aiguë. Baisser la limite ne coupe rien sur le moment : la note suivante reprend autant de voix qu’il le faut. 1 à 16 voix.',
              reviewed: false },
    
        'zh-Hans': { t: '复音数',
              b: '最多可以同时发声的音符数。这个上限在每次触键时检查：超过之后就以极短的淡出收回一个声部，优先收回已经进入释音尾巴的那个，否则收回最早的音符，并尽量保留最低音和最高音。调低上限不会立刻切断任何音符：下一个音符会收回所需数量的声部。1 到 16 个声部。',
              reviewed: 'mt' },
    },

    'tip.output': {
        en: { t: 'Output',
              b: 'The final level applied to the summed voices, ramped across each block so a move never clicks. Sixteen voices together are a great deal louder than one, so this is where a dense passage gets pulled back. −24 to +6 dB.' },
        fr: { t: 'Sortie',
              b: 'Le niveau final appliqué à la somme des voix, lissé sur chaque bloc pour qu’un mouvement ne claque jamais. Seize voix ensemble sont bien plus fortes qu’une seule : c’est ici qu’on rattrape un passage dense. −24 à +6 dB.',
              reviewed: true },
    
        'zh-Hans': { t: '输出',
              b: '施加在各声部总和上的最终电平，在每个块里做斜坡处理，因此推动它不会产生咔哒声。十六个声部一起要比一个响得多，所以密集段落就在这里往回拉。−24 到 +6 dB。',
              reviewed: 'bt' },
    },

    // ── The two chrome controls ─────────────────────────────────────────────
    //
    // The gear tip is what tells a user hover-help exists at all, so its body
    // describes ONLY what the popover actually holds.
    //
    // v1.4.0 — THE EXCLUSIVITY CLAUSE IS DELETED, in en and fr alike. It said
    // the panel held the language row and nothing besides, which was true when
    // it was written and stopped being true the moment v1.3.0 added the
    // hover-help switch. No gate in this repo could see it: check-i18n assertion
    // [16] REQUIRES that switch to exist, keyed and bound, which is precisely
    // what makes the clause false. Deleted rather than widened to two rows,
    // because a body that counts a panel's controls has to be re-edited every
    // time the panel grows, in every language, and it is that edit that gets
    // forgotten.

    'tip.gearBtn': {
        en: { t: 'Settings',
              b: 'Opens the panel that sets the language of this interface. The captions on this page and this hover help change with it, and the choice is kept with the session, so a project reopens in the language it was saved in.' },
        fr: { t: 'Réglages',
              b: 'Ouvre le panneau qui règle la langue de cette interface. Les libellés de cette page et ces infobulles changent avec elle, et le choix est conservé avec la session — un projet se rouvre dans la langue où il a été enregistré.',
              reviewed: true },
    
        'zh-Hans': { t: '设置',
              b: '打开设定本界面语言的面板。本页的说明文字和这些悬停帮助会随之改变，所选语言随会话一起保留，因此工程会以保存时的语言重新打开。',
              reviewed: 'bt' },
    },

    // The last sentence is a statement of fact recorded in I18N_EXEMPT below:
    // every caption inside the Tuning tab belongs to the shared
    // scala-tuning-engine module and is not this plugin's to translate. A user
    // who switches to French and then opens that tab deserves to have been
    // told, rather than reading it as a bug.
    'tip.langSelect': {
        en: { t: 'Language',
              b: 'The language of the captions on this page and of this hover help. Value readouts stay as numbers and units in every language, and the Tuning tab stays in English — its panel comes from a shared module that is not part of this plugin.' },
        fr: { t: 'Langue',
              b: 'La langue des libellés de cette page et de ces infobulles. Les valeurs affichées restent des nombres et des unités dans toutes les langues, et l’onglet Accord demeure en anglais : son panneau provient d’un module partagé qui n’appartient pas à ce plugin.',
              reviewed: true },
    
        'zh-Hans': { t: '语言',
              b: '本页说明文字和这些悬停帮助所用的语言。数值读数在每种语言中都保持为数字和单位，而调音选项卡仍是英文——它的面板来自一个共享模块，不属于这个插件。',
              reviewed: 'bt' },
    },
    // v1.3.0 — the switch that reaches this whole layer.
    'tip.tipsToggle': {
        en: { t: 'Hover Help',
              b: 'Turns this hover help on and off. With it off, only the gear and this '
               + 'switch keep explaining themselves.' },
        fr: { t: 'Infobulles',
              b: 'Active ou désactive ces infobulles. Une fois désactivées, seuls '
               + 'l’engrenage et ce commutateur continuent de s’expliquer.',
              reviewed: true },
    
        'zh-Hans': { t: '悬停帮助',
              b: '开启或关闭这些悬停帮助。关闭后，只有齿轮和这个开关仍会自我说明。',
              reviewed: 'bt' },
    },
});

// ============================================================================
// LABELS — the visible text of the page. {en:{t}, fr:{t, reviewed}}.
//
// One string per entry, no body: a label is not a tooltip.
//
// ── THE D-01 TEST ON THIS PLUGIN ────────────────────────────────────────────
//
// ARM 1 NEVER FIRES HERE. O-Bassoon has NO AudioParameterChoice at all: its ten
// parameters are nine AudioParameterFloat plus one AudioParameterInt
// (PluginProcessor.cpp createParameterLayout). There is therefore no host
// automation-lane option string anywhere for a French caption to disagree with,
// and every knob caption below is a page caption rather than an option word.
//
// ARM 2 / ARM 3 CARRY THE WHOLE EXEMPTION LOAD instead — the five .knob-value
// nodes. See the READOUTS note in I18N_EXEMPT.
//
// ── GEOMETRY: THE ONE TIGHT BOX ON THIS PAGE ────────────────────────────────
//
// `.knob-label` is `max-width: 78px; white-space: nowrap; overflow: hidden;
// text-overflow: ellipsis` at 9.5px uppercase with 0.6px tracking. It is the
// only clipping box in the layout, and it clips SILENTLY — an over-long French
// caption renders an ellipsis rather than overflowing, which is exactly the
// half a spill check cannot see. Every caption was measured as RENDERED in the
// shipping 900 x 600 frame, not estimated from a font probe (text-transform and
// letter-spacing are not in getComputedStyle().font):
//
//     RATE        27.5 -> VITESSE     43.2
//     DEPTH       35.8 -> PROFONDEUR  72.8    5.2 px of the 78 px cap left
//     ONSET       34.8 -> DÉLAI       32.1    SHRANK
//     BREATH      42.7 -> SOUFFLE     47.1
//     TONE        28.8 -> TIMBRE      41.1
//     ATTACK CHAR 73.0 -> CARACTÈRE   62.0    SHRANK  (see the note on the key)
//     ATTACK      40.8 -> ATTAQUE     49.2
//     RELEASE     46.9 -> RELÂCH.     45.6    SHRANK  (v1.2.1; was RELÂCHE 49.2)
//     VOICES      38.3 -> VOIX        26.3    SHRANK
//     OUTPUT      42.6 -> SORTIE      38.5    SHRANK
//
// Re-measured at v1.2.1 with the same method: every row above reproduced to the
// hundredth, so this table was honest. RELEASE is the one that moved, because
// Stage N applied the glossary's Relâch. — RELÂCHEMENT is 79.81 px and would
// have ellipsised against the 78 px cap.
//
// Six of the ten SHRINK. That is the half of the risk a clip check is blind to
// and the half Stage J found four times in twelve, and it is the reason the
// before/after diff is run in both directions rather than only looking for
// growth.
//
// The two `.knob-endlabels` spans share a 78 px space-between row:
// SOFT 23.5 + TONGUED 46.1 = 69.6 in English, DOUX 27.2 + DÉTACHÉ 44.3 = 71.5
// in French. 6.5 px of gap survives, so the pair never collides.
//
// No pin was added anywhere on this page. Nothing needed one, and a pin whose
// negative control passes is decoration.
// ============================================================================

export const LABELS = Object.freeze({

    // ── Header strip ────────────────────────────────────────────────────────
    // The TITLE beside this is the product name and is exempt; the subtitle is
    // this page's own description of what the product is, so it localizes.
    // `margin-left: auto` in a 900 px flex bar means it can grow leftward for
    // free — French is 6.7 px wider and nothing else in the bar moves.
    'label.subtitle': {
        en: { t: 'Ouaricon · Modal Synthesis Bassoon' },
        fr: { t: 'Ouaricon · Basson à synthèse modale', reviewed: true },
     'zh-Hans': { t: 'Ouaricon · 模态合成巴松', reviewed: 'bt' }},

    // ── Tab bar ─────────────────────────────────────────────────────────────
    // Three `flex: 1` buttons, 300 px each, centred text. The widest French
    // caption is 72.5 px, so the row cannot be pushed by any of them.
    'label.tab.sound':  { en: { t: 'Sound' },  fr: { t: 'Son',      reviewed: true } , 'zh-Hans': { t: '声音', reviewed: 'bt' }},
    'label.tab.tuning': { en: { t: 'Tuning' }, fr: { t: 'Accord',   reviewed: true } , 'zh-Hans': { t: '调音', reviewed: 'bt' }},
    'label.tab.about':  { en: { t: 'About' },  fr: { t: 'À propos', reviewed: true } , 'zh-Hans': { t: '关于', reviewed: 'bt' }},

    // ── Section headings ────────────────────────────────────────────────────
    // `sameAsEn: true` is an ASSERTION, not a shrug: "Vibrato" and "Expression"
    // are the same word in French, and the flag is what stops assertion 4
    // reading an identical string as an untranslated one. Without it the gate
    // cannot tell a deliberate cognate from a forgotten entry.
    'label.section.vibrato': {
        en: { t: 'Vibrato' },
        fr: { t: 'Vibrato', reviewed: true, sameAsEn: true },
     'zh-Hans': { t: '颤音', reviewed: 'bt' }},
    'label.section.expression': {
        en: { t: 'Expression' },
        fr: { t: 'Expression', reviewed: true, sameAsEn: true },
     'zh-Hans': { t: '表情', reviewed: 'bt' }},
    'label.section.envelope': {
        en: { t: 'Envelope' },
        fr: { t: 'Enveloppe', reviewed: true },
     'zh-Hans': { t: '包络', reviewed: 'bt' }},
    'label.section.voicing': {
        en: { t: 'Voicing & Output' },
        fr: { t: 'Voix et sortie', reviewed: true },
     'zh-Hans': { t: '声部与输出', reviewed: 'bt' }},

    // ── Knob captions ───────────────────────────────────────────────────────
    // Captions under the knob, never the value beside them: the .knob-value
    // sibling is a separate node and stays untouched (contract §5 — the split
    // this page already had).
    'label.knob.rate':   { en: { t: 'Rate' },   fr: { t: 'Vitesse',    reviewed: true } , 'zh-Hans': { t: '速率', reviewed: 'bt' }},
    'label.knob.depth':  { en: { t: 'Depth' },  fr: { t: 'Profondeur', reviewed: true } , 'zh-Hans': { t: '深度', reviewed: 'bt' }},

    // vibrato_onset is the DELAY before the vibrato speaks, 0-2000 ms
    // (PluginProcessor.cpp, "Vibrato Onset"). "Délai" is the French term for
    // that delay; "Début" would name the moment rather than the wait.
    'label.knob.onset':  { en: { t: 'Onset' },  fr: { t: 'Délai',      reviewed: true } , 'zh-Hans': { t: '起始', reviewed: 'bt' }},

    'label.knob.breath': { en: { t: 'Breath' }, fr: { t: 'Souffle',    reviewed: true } , 'zh-Hans': { t: '气息', reviewed: 'bt' }},
    'label.knob.tone':   { en: { t: 'Tone' },   fr: { t: 'Timbre',     reviewed: true } , 'zh-Hans': { t: '音色', reviewed: 'bt' }},

    // attack_character, whose English caption is ALREADY an abbreviation of the
    // parameter's display name "Attack Character" and already runs to 73.0 px of
    // the 78 px cap. The literal French, "Car. attaque", measures 76.2 px — it
    // fits, by 1.8 px, which is inside the margin where a Windows/WebView2 font
    // metric difference decides whether a caption ellipsises. Windows metrics
    // are the named hardware-blocked deferral for this whole rollout, so the
    // head noun alone is used instead: it is 62.0 px with 16 px to spare, the
    // section heading above it already reads EXPRESSION, and the two end-labels
    // under it (DOUX ↔ DÉTACHÉ) name the two ends of the attack it shapes.
    'label.knob.attackChar': {
        en: { t: 'Attack Char' },
        fr: { t: 'Caractère', reviewed: true },
     'zh-Hans': { t: '起音特性', reviewed: 'bt' }},

    'label.knob.attack':  { en: { t: 'Attack' },  fr: { t: 'Attaque', reviewed: true } , 'zh-Hans': { t: '起音', reviewed: 'bt' }},
    'label.knob.release': { en: { t: 'Release' }, fr: { t: 'Relâch.', reviewed: true } , 'zh-Hans': { t: '释音', reviewed: 'bt' }},
    'label.knob.voices':  { en: { t: 'Voices' },  fr: { t: 'Voix',    reviewed: true } , 'zh-Hans': { t: '复音数', reviewed: 'bt' }},
    'label.knob.output':  { en: { t: 'Output' },  fr: { t: 'Sortie',  reviewed: true } , 'zh-Hans': { t: '输出', reviewed: 'bt' }},

    // ── The attack_character end-label pair ─────────────────────────────────
    // "Détaché" is the bassoon articulation term a French player would use for a
    // tongued note; "Coup de langue" is the literal phrase and is twice as wide
    // in a 78 px row that already carries two captions.
    'label.end.soft':    { en: { t: 'Soft' },    fr: { t: 'Doux',    reviewed: true } , 'zh-Hans': { t: '柔和', reviewed: 'bt' }},
    'label.end.tongued': { en: { t: 'Tongued' }, fr: { t: 'Détaché', reviewed: true } , 'zh-Hans': { t: '吐音', reviewed: 'bt' }},

    // ── About card ──────────────────────────────────────────────────────────
    // "Version" is the same word in French, hence the flag. The NUMBER beside it
    // was split into its own span in this commit and carries no key: a version
    // string is not copy, and leaving it inside the localized string would put
    // the shipping version behind a translation nobody re-checks (contract §5).
    'label.about.version': {
        en: { t: 'Version' },
        fr: { t: 'Version', reviewed: true, sameAsEn: true },
     'zh-Hans': { t: '版本', reviewed: 'bt' }},
    'label.about.tagline': {
        en: { t: 'Modal-synthesis bassoon for sustained microtonal long tones.' },
        fr: { t: 'Basson à synthèse modale pour de longues tenues microtonales.', reviewed: true },
     'zh-Hans': { t: '用于持续微分音长音的模态合成巴松。', reviewed: 'bt' }},

    // AUTHORED TO THE ENGLISH LINE COUNT, not merely translated. The card is
    // `max-width: 540px` and its `.about-meta` row below is NOT a label, so a
    // French blurb of a different HEIGHT moves it — and assertion 7 reports
    // that, correctly, as a French string moving page furniture.
    //
    // The first draft was too SHORT, not too long: at two line boxes against
    // English's three it shrank the card by 19.4px (exactly one 12.5px/1.55
    // line) and pulled the byline UP. That is the shrink half of the risk, the
    // half a clip check cannot see, and the geometry diff caught it. The
    // wording below is the fuller and more faithful translation, and it lands
    // on three lines and a 242.1px card in both languages.
    'label.about.blurb': {
        en: { t: 'Polyphonic 1–16 voices, VST3 Note Expression + MPE for Dorico microtonal playback, breath/CC2 expression, vibrato, and the Ouaricon tuning-system family. Built on JUCE 8.' },
        fr: { t: 'Polyphonie de 1 à 16 voix, VST3 Note Expression + MPE pour la lecture microtonale dans Dorico, expression au souffle/CC2, vibrato et la famille de systèmes d’accord Ouaricon. Conçu avec JUCE 8.', reviewed: true },
     'zh-Hans': { t: '1–16 声部复音，支持 VST3 Note Expression + MPE，用于 Dorico 的微分音回放，气息/CC2 表情，颤音，以及 Ouaricon 调音系统家族。基于 JUCE 8 构建。', reviewed: 'bt' }},
    'label.about.madeBy': {
        en: { t: 'Made by' },
        fr: { t: 'Réalisé par', reviewed: true },
     'zh-Hans': { t: '制作', reviewed: 'bt' }},

    // ── The company name, KEYED rather than exempt, and why ─────────────────
    //
    // "Ouaricon" is never translated — `sameAsEn: true` is the assertion that
    // its identity is deliberate. What it is NOT is exempt, and the difference
    // is geometry rather than translation.
    //
    // The product name in the header strip and in the About card's title IS
    // exempt: each is alone in its own block, so nothing sits beside it to be
    // pushed. This one is the second half of a CENTRED line of text whose first
    // half localizes — "Made by" -> "Réalisé par" is 13.6px wider, so the line
    // re-centres and the link moves 6.8px right. That is a centred sentence
    // behaving exactly as a centred sentence should, but an EXEMPT element is
    // page furniture to assertion 7 and it was reported as a French geometry
    // failure. Keying it says what is actually true — it is text on a localized
    // line — and leaves assertions 4, 5, 6 and 8 still measuring it.
    //
    // No pin was added for this. A width pin on the "Made by" span would also
    // hold the link still, but it would freeze a centred line into a two-column
    // layout to satisfy a gate, which is the shape of a decorative fix.
    'label.about.company': {
        en: { t: 'Ouaricon' },
        fr: { t: 'Ouaricon', reviewed: true, sameAsEn: true },
     'zh-Hans': { t: 'Ouaricon', reviewed: 'bt', sameAsEn: true,
                                  termNote: 'the brand word — a brand is never translated. sameAsEn says this was looked at and translates to itself, where silence would say nothing' }},

    // ── The settings popover (v1.1.0) ───────────────────────────────────────
    'label.language': { en: { t: 'Language' }, fr: { t: 'Langue', reviewed: true } , 'zh-Hans': { t: '语言', reviewed: 'bt' }},

    // v1.3.0. All four renderings below are settled glossary ROOTS, copied
    // rather than authored: scripts/i18n-fr-glossary.js carries them as the
    // roots for 'hover help', 'on', 'off' and 'toggle hover help'. They take
    // the same review mark this file's other roots carry, and for the same
    // reason — they are not new machine output.
    'label.hoverHelp': { en: { t: 'Hover help' }, fr: { t: 'Infobulles', reviewed: true } , 'zh-Hans': { t: '悬停帮助', reviewed: 'bt' }},
    'ui.on':           { en: { t: 'On' },         fr: { t: 'Marche', reviewed: true } , 'zh-Hans': { t: '开', reviewed: 'bt' }},
    'ui.off':          { en: { t: 'Off' },        fr: { t: 'Arrêt',  reviewed: true } , 'zh-Hans': { t: '关', reviewed: 'bt' }},

    // ── The one JS-written string on this page ──────────────────────────────
    // The tuning panel is lazy-mounted on the first Tuning-tab activation and
    // this is what the container says if that dynamic import fails. It is
    // written through setLabel(), so the node becomes a [data-i18n] element from
    // that moment on and the language sweep owns it — a failure notice stranded
    // in the previous language is exactly the bug contract §3 exists to prevent.
    'label.tuningLoadFailed': {
        en: { t: 'Tuning panel failed to load.' },
        fr: { t: 'Échec du chargement du panneau d’accord.', reviewed: true },
     'zh-Hans': { t: '调音面板载入失败', reviewed: 'bt' }},

    // ── Tuning panel (modules/tuning/scala-tuning-engine/js/tuning-panel.js) ──
    //
    // 37 rows for the SHARED module the CMakeLists embeds by path. The module
    // declares these keys in the markup it injects and calls window.__reapplyI18n
    // after each injection; trLabel() returns the KEY on a miss and applyLabel
    // writes it to textContent, so without these rows the tuning tab would paint
    // the literal text `label.vizCircle`. en/fr are COPIES, not an authoring pass:
    // verbatim from O-MicrotonalSampler's plugin-owned copy, which took them from
    // O-Bells v4.2.0. check-i18n scans the module file for this plugin as of the
    // same change, so a missing row fails assertion 15 rather than shipping.
    //
    // NOT keyed, and deliberately: note names, the true-keys A->B readout, the
    // numeric matrix/rotation cells and headers, tuning names, the Hz and stretch
    // value readouts, the `c` unit and the arrow glyphs. Those are data.
    'label.vizCircle':        { en: { t: 'Circle' }, fr: { t: 'Cercle', reviewed: true } , 'zh-Hans': { t: '圆周', reviewed: 'bt' }},
    'label.vizPolar':         { en: { t: 'Polar' }, fr: { t: 'Polaire', reviewed: true } , 'zh-Hans': { t: '极坐标', reviewed: 'bt' }},
    'label.vizMatrix':        { en: { t: 'Matrix' }, fr: { t: 'Matrice', reviewed: true } , 'zh-Hans': { t: '矩阵', reviewed: 'bt' }},
    'label.vizTrueKeys':      { en: { t: 'True Keys' }, fr: { t: 'Touches', reviewed: true } , 'zh-Hans': { t: '真实键位', reviewed: 'bt' }},
    'label.vizRotation':      { en: { t: 'Rotation' }, fr: { t: 'Rotation', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '旋转', reviewed: 'bt' }},
    'label.scaleIntervals':   { en: { t: 'Scale Intervals' }, fr: { t: 'Intervalles de la gamme', reviewed: true } , 'zh-Hans': { t: '音阶音程', reviewed: 'bt' }},
    'label.tkHint':           { en: { t: 'Hold 2+ notes to see intervals' }, fr: { t: 'Tenir 2 notes ou plus pour voir les intervalles', reviewed: true } , 'zh-Hans': { t: '按住 2 个以上音符可查看音程', reviewed: 'bt' }},
    'label.rotationMode':     { en: { t: 'Mode' }, fr: { t: 'Mode', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '模式', reviewed: 'bt' }},
    // The count arrives in data-i18n-vars from the panel, so no inflection logic
    // lives in the string (contract §6). The fuller 'Intervalles · notes : {n}' is
    // two lines in the 142 px interval column and pushes the whole list down; the
    // one-line 'Intervalles · {n} notes' fits but inflects wrongly at n=1, so the
    // count stays after the colon beside an invariant noun.
    'label.intervalsCount':   { en: { t: 'Intervals · notes: {n}' }, fr: { t: 'Interv. · notes : {n}', reviewed: true } , 'zh-Hans': { t: '音程 · 音符：{n}', reviewed: 'bt' }},
    'label.tonic':            { en: { t: 'Tonic' }, fr: { t: 'Tonique', reviewed: true } , 'zh-Hans': { t: '主音', reviewed: 'bt' }},
    'label.tuningLibrary':    { en: { t: 'Tuning Library' }, fr: { t: 'Bibliothèque de gammes', reviewed: true } , 'zh-Hans': { t: '调音库', reviewed: 'bt' }},
    'label.catAll':           { en: { t: 'All Categories' }, fr: { t: 'Toutes catégories', reviewed: true } , 'zh-Hans': { t: '全部类别', reviewed: 'bt' }},
    'label.catHistorical':    { en: { t: 'Historical' }, fr: { t: 'Historiques', reviewed: true } , 'zh-Hans': { t: '历史音律', reviewed: 'bt' }},
    'label.catJust':          { en: { t: 'Just Intonation' }, fr: { t: 'Intonation juste', reviewed: true } , 'zh-Hans': { t: '纯律', reviewed: 'bt' }},
    'label.catEdo':           { en: { t: 'Equal Divisions' }, fr: { t: 'Divisions égales', reviewed: true } , 'zh-Hans': { t: '等分', reviewed: 'bt' }},
    'label.catNonOctave':     { en: { t: 'Non-Octave' }, fr: { t: 'Non octaviantes', reviewed: true } , 'zh-Hans': { t: '非八度', reviewed: 'bt' }},
    'label.catWorld':         { en: { t: 'World' }, fr: { t: 'Du monde', reviewed: true } , 'zh-Hans': { t: '世界音律', reviewed: 'bt' }},
    'label.noteCount':        { en: { t: 'notes: {n}' }, fr: { t: 'notes : {n}', reviewed: true } , 'zh-Hans': { t: '音符：{n}', reviewed: 'bt' }},
    // A4 stays A4: it is letter pitch notation, which the C++ TuningEngine and the
    // .scl/.kbm formats also speak. Only REF is a word.
    'label.a4Ref':            { en: { t: 'A4 REF' }, fr: { t: 'RÉF. A4', reviewed: true } , 'zh-Hans': { t: 'A4 基准', reviewed: 'bt' }},
    'label.stretch':          { en: { t: 'Stretch' }, fr: { t: 'Étirement', reviewed: true } , 'zh-Hans': { t: '延展', reviewed: 'bt' }},
    'label.loadScl':          { en: { t: 'Load .SCL' }, fr: { t: 'Ouvrir .SCL', reviewed: true } , 'zh-Hans': { t: '载入 .scl', reviewed: 'bt' }},
    'label.loadKbm':          { en: { t: 'Load .KBM' }, fr: { t: 'Ouvrir .KBM', reviewed: true } , 'zh-Hans': { t: '载入 .kbm', reviewed: 'bt' }},
    'label.saveScl':          { en: { t: 'Save .SCL' }, fr: { t: 'Enreg. .SCL', reviewed: true } , 'zh-Hans': { t: '保存 .scl', reviewed: 'bt' }},
    'label.saveKbm':          { en: { t: 'Save .KBM' }, fr: { t: 'Enreg. .KBM', reviewed: true } , 'zh-Hans': { t: '保存 .kbm', reviewed: 'bt' }},
    'label.exportHtml':       { en: { t: 'Export HTML' }, fr: { t: 'Exporter HTML', reviewed: true } , 'zh-Hans': { t: '导出 HTML', reviewed: 'bt' }},
    'label.generateScale':    { en: { t: 'Generate Scale' }, fr: { t: 'Générer une gamme', reviewed: true } , 'zh-Hans': { t: '生成音阶', reviewed: 'bt' }},
    'label.genEdo':           { en: { t: 'EDO (Equal Division)' }, fr: { t: 'EDO (division égale)', reviewed: true } , 'zh-Hans': { t: '等分八度 (EDO)', reviewed: 'bt' }},
    'label.genHarmonic':      { en: { t: 'Harmonic Series' }, fr: { t: 'Série harmonique', reviewed: true } , 'zh-Hans': { t: '泛音列', reviewed: 'bt' }},
    'label.genRank2':         { en: { t: 'Rank-2 Temperament' }, fr: { t: 'Tempérament de rang 2', reviewed: true } , 'zh-Hans': { t: '二阶音律', reviewed: 'bt' }},
    'label.genDivisions':     { en: { t: 'Divisions' }, fr: { t: 'Divisions', reviewed: true, sameAsEn: true } ,
        'zh-Hans': { t: '等分数', reviewed: 'bt',
                     termNote: 'the glossary root for `divisions` is the GENERIC 分割 (cutting a thing apart), and this field is not that. It is the COUNT of equal divisions of the period, and it sits two cells from label.catEdo, whose English "Equal Divisions" takes the glossary root 等分. Shipping 分割 here would put two renderings of one concept in one generator panel. 等分数 is 等分 plus the count morpheme, so the two cells read as one vocabulary' }},
    'label.genPeriod':        { en: { t: 'Period (c)' }, fr: { t: 'Période (c)', reviewed: true } , 'zh-Hans': { t: '周期 (C)', reviewed: 'bt' }},
    'label.genStartHarmonic': { en: { t: 'Start Harmonic' }, fr: { t: 'Harmonique de départ', reviewed: true } , 'zh-Hans': { t: '起始泛音', reviewed: 'bt' }},
    'label.genEndHarmonic':   { en: { t: 'End Harmonic' }, fr: { t: 'Harm. de fin', reviewed: true } , 'zh-Hans': { t: '终止泛音', reviewed: 'bt' }},
    'label.genGenerator':     { en: { t: 'Generator (c)' }, fr: { t: 'Génér. (c)', reviewed: true } , 'zh-Hans': { t: '生成元 (C)', reviewed: 'bt' }},
    // The SECOND 'Period (c)': one <label> in the EDO row, one in the Rank-2 row.
    // Each is its own element and so needs its own key.
    'label.genR2Period':      { en: { t: 'Period (c)' }, fr: { t: 'Période (c)', reviewed: true } , 'zh-Hans': { t: '周期 (C)', reviewed: 'bt' }},
    'label.genNotes':         { en: { t: 'Notes' }, fr: { t: 'Notes', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '音符', reviewed: 'bt' }},
    'label.generate':         { en: { t: 'Generate' }, fr: { t: 'Générer', reviewed: true } , 'zh-Hans': { t: '生成', reviewed: 'bt' }},

    // ── Accessible names ────────────────────────────────────────────────────
    // Resolved through the same sweep via data-i18n-aria, so a screen reader
    // hears the language the page is showing.
    //
    // THE THREE BELOW ARE NOT NEW PROSE. Each is the exact text of a native
    // title= attribute that v1.0.0 carried and that contract §4 deletes; where a
    // title= was an element's only help, its text MOVES to data-i18n-aria. The
    // English side of each is byte-identical to what HEAD had, apart from the
    // "x" in the breath meter becoming the multiplication sign the sentence
    // always meant.
    'aria.vibratoDot': {
        en: { t: 'Vibrato envelope' },
        fr: { t: 'Enveloppe du vibrato', reviewed: true },
     'zh-Hans': { t: '颤音包络', reviewed: 'bt' }},
    'aria.breathMeter': {
        en: { t: 'Effective breath (UI breath × CC2)' },
        fr: { t: 'Souffle effectif (souffle de l’interface × CC2)', reviewed: true },
     'zh-Hans': { t: '实际气息（界面气息 × CC2）', reviewed: 'bt' }},
    'aria.voiceDots': {
        en: { t: 'Live active voice count' },
        fr: { t: 'Nombre de voix actives en temps réel', reviewed: true },
     'zh-Hans': { t: '实时活动声部数', reviewed: 'bt' }},

    'aria.settings': {
        en: { t: 'Settings' },
        fr: { t: 'Réglages', reviewed: true },
     'zh-Hans': { t: '设置', reviewed: 'bt' }},
    'aria.langSelect': {
        en: { t: 'Interface language' },
        fr: { t: 'Langue de l’interface', reviewed: true },
     'zh-Hans': { t: '界面语言', reviewed: 'bt' }},
    'aria.helpToggle': { en: { t: 'Toggle hover help' }, fr: { t: 'Activer ou désactiver les infobulles', reviewed: true } , 'zh-Hans': { t: '开关悬停帮助', reviewed: 'bt' }},
});

// ============================================================================
// I18N_EXEMPT — reasoned exclusions, never silence
//
// Every visible string the coverage scan finds must be a [data-i18n] element, a
// setLabel() call, or an entry HERE WITH A REASON. A bare skip list would let a
// missed label hide as a deliberate one.
//
// ── THE FIVE READOUTS, AND WHY THEY ARE NOT LISTED INDIVIDUALLY ─────────────
//
// The extractor classes five `.knob-value` nodes READOUT: "5.00 Hz", "400 ms",
// "300 ms", "800 ms" and "0.0 dB" — and the five it does NOT class READOUT
// ("15.0 c", "0.70", "0.50", "0.00", "8") are the same node in the same class
// holding a bare number. All ten are the authored PLACEHOLDER of a node that
// formatValue() overwrites on the first valueChangedEvent and on every drag
// afterwards. They are exempt on D-01 arm 2 (a number and its unit are
// language-neutral, D-03) AND on arm 3 (a readout node is never a [data-i18n]
// element, whatever parameter type is behind it — keying one would make the
// element enter and leave the sweep as the knob turns). They are not listed as
// I18N_EXEMPT entries because the coverage scan already classes them non-LABEL,
// and ten entries whose text changes on the first mouse drag would be ten
// entries that never match anything again.
// ============================================================================

export const I18N_EXEMPT = [
    ['O-Bassoon',
     'the product name — never translated. It is the registered PRODUCT_NAME in CMakeLists.txt and it appears twice on the page, in the header strip and as the About card\'s title'],

    // "Ouaricon" is deliberately NOT here. It is never translated, but it is
    // the second half of a centred line whose first half localizes, so it is a
    // LABELS entry with sameAsEn: true rather than an exemption — see the note
    // on label.about.company above.

    // ── Endonyms ────────────────────────────────────────────────────────────
    ['English',  'endonym — a language name is never translated'],
    ['Français', 'endonym — a language name is never translated'],

    // ── The shared tuning module ────────────────────────────────────────────
    // CORRECTED at module v3.1.0. The entry that stood here said the Tuning tab
    // was English in both languages and that localizing it was out of scope for
    // a per-plugin change. BOTH HALVES ARE NOW FALSE: the module's 37 captions
    // are keyed, this table carries all 37 rows, and check-i18n scans
    // modules/tuning/scala-tuning-engine/js/tuning-panel.js for this plugin. A
    // scope statement that outlives its scope is a false claim in a file whose
    // whole job is to be true, so it is replaced rather than amended.
    //
    // What genuinely remains exempt inside that tab is DATA:
    ['12-TET Standard',
     'the tuning name the C++ TuningEngine reports through getTuningName(); it is written into .scl files and the exported HTML, so it is data, not copy — D-02. The static literal in the panel template is the same datum, seeding the node until loadInitialState() overwrites it',
     '#scale-name-display'],
];

// ============================================================================
// TIP_BINDINGS — [selector, key] or [selector, key, wrapper] (v1.2.0)
//
// applyI18n() runs document.querySelector(selector), walks closest(wrapper) if
// a wrapper is given, and writes data-tip-title + data-tip onto whatever it
// lands on. setupTooltips() in index.html reads those attributes and paints the
// surface; neither half is any use without the other.
//
// ── NO WRAPPER IS NEEDED ON THIS PAGE, AND THAT IS UNUSUAL ──────────────────
//
// T17 says "bind to the ids the UI already uses", and as on the three pilots
// that is FALSE here: none of the ten knobs carries an id. But unlike those
// pilots the third element of the triple is not needed either, because
// `.knob-control[data-param="..."]` IS the hover cell — a 78px flex column
// holding the 60px SVG, the caption and the readout. Binding the SVG and
// walking up to the column is what the other plugins have to do; here the
// per-parameter element and the cell the user aims at are the same node, so a
// wrapper argument would be a no-op dressed as a decision.
//
// The two chrome anchors are ids, both of which this page already had.
//
// Order matches the page's reading order — Vibrato, Expression, Envelope,
// Voicing & Output, then the header cluster — so a reviewer walking this list
// walks the UI.
// ============================================================================

export const TIP_BINDINGS = [
    ['.knob-control[data-param="vibrato_rate"]',     'tip.rate'],
    ['.knob-control[data-param="vibrato_depth"]',    'tip.depth'],
    ['.knob-control[data-param="vibrato_onset"]',    'tip.onset'],

    ['.knob-control[data-param="breath"]',           'tip.breath'],
    ['.knob-control[data-param="tone"]',             'tip.tone'],
    ['.knob-control[data-param="attack_character"]', 'tip.attackChar'],

    ['.knob-control[data-param="attack_time"]',      'tip.attack'],
    ['.knob-control[data-param="release_time"]',     'tip.release'],

    ['.knob-control[data-param="voice_count"]',      'tip.voices'],
    ['.knob-control[data-param="output_gain"]',      'tip.output'],

    ['#gear-btn',                                    'tip.gearBtn'],
    ['#lang-select',                                 'tip.langSelect'],
    ['#tips-toggle',                                 'tip.tipsToggle'],
];

// The tooltip lookup. Returns {t, b} — never null, never a bare key without a
// console.warn saying so, because a silently-missing tip renders as an empty
// surface that looks like a positioning bug rather than a missing entry.
//
// LIVE as of v1.2.0: applyI18n() calls it once per TIP_BINDINGS entry, twelve
// times per language switch. Its shape is unchanged from v1.1.0 — it was
// exported verbatim while the loop was empty precisely so that adding bodies
// would need no edit here, and it needed none.
export function tr(key, lang, vars) {
    const entry = I18N[key];
    if (!entry) { console.warn(`i18n: missing key ${key}`); return { t: key, b: '' }; }
    const s = entry[lang] || entry.en;

    // A var VALUE that is itself an I18N key resolves to that key's localized
    // title; anything else is used literally.
    const resolve = (v) => {
        const nested = I18N[v];
        return nested ? String((nested[lang] || nested.en).t) : String(v);
    };

    const fill = (str) => (vars
        ? String(str).replace(/\{(\w+)\}/g, (m, n) => (n in vars ? resolve(vars[n]) : m))
        : String(str));

    return { t: fill(s.t), b: fill(s.b) };
}
