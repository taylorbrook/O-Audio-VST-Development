/*
   This file is part of O-Bells, an Ouaricon Audio plugin.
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
// i18n.js — O-Bells UI copy, English + French (v4.3.2, canon v2)
//
// ── v4.10.1: PITCH ENVELOPE HELP, SECOND READING (2026-12-23) ─────────────
// tip.pitchEnvTime called the setting the length of the rise and said short
// values click. The setting is a time constant (BellVoice.cpp startNote():
// exp(-1 / (time * sample rate))): 63 % of the rise is done after it, 98 %
// after four times as long. At 5 ms the first 30 ms carry the same energy
// above 3 kHz as with the envelope off, so nothing clicks. Rewritten in all
// three languages. tip.pitchEnvelope: English unchanged, French and Chinese
// reworded ("juste dans" read as "only in"; "trop bas" sounded like a fault).
// Titles unchanged. fr read and approved 2026-12-23; zh-Hans 'mt'.
//
// ── v4.10.0: PITCH ENVELOPE HELP (2026-12-22) ─────────────────────────────
// tip.pitchEnvelope and tip.pitchEnvTime said the pitch falls after the
// strike. The note starts LOW (50 cents at 100 %) and rises: see
// BellVoice.cpp processPitchEnvelope(). Both rewritten in all three
// languages: fr reviewed: false, zh-Hans 'mt', until somebody has read them.
//
// ── v4.3.2: ENGLISH READ AGAINST THE DSP (Stage O, 2026-08-31) ────────────
// Two bodies said more than the code does, in both languages (item 66):
//  - tip.partialTuning claimed "the upper partials". BellVoice.cpp
//    calculatePartialFrequency() scales ONE ratio, partialIndex == 2 — the
//    tierce, 2.4x in bellRatios — by 2^(cents/1200). Hum (0.5x), prime (1x)
//    and partials 3-7 never move. The body now names the third partial.
//  - tip.damping claimed "the bell's partials". The live reach of `damping`
//    is updateMultiStageCoefficients() (hum-stage coefficients of partials
//    0-1 only, x3 at 0 -> x1.4 at 1) and stopNote()'s release
//    (jmap(damping, 3.0 s, 0.5 s)). Strike/body-stage decay of every partial
//    and hum-stage decay of partials 2-7 come from the stage times, Material
//    and Acoustic Brightness. The body now says exactly that, with the two
//    release endpoints.
// Both French bodies rewritten for the meaning change: reviewed: false on
// those two entries; the other 184 keep the developer's reviewed: true.
// Heights at the 260 px cap, en/fr: damping 103.2/103.2 -> 153.2/186.5
// (bottom clearance 289.6 -> 239.6/206.3); partialTuning 103.2/103.2 ->
// 153.2/153.2 (bottom clearance 96.6 -> 46.6). Measured by
// tests/ui_tip_render_check.js, both languages, every tab.
//
// ── v4.3.1: FRENCH QA PASS (Stage N, 2026-08-31) ──────────────────────────
// Every fr entry read against its en and against scripts/i18n-fr-glossary.js.
// Changed: 72 of 186 entries (29 terminology, 56 typography, 0 grammar/
// agreement, 4 meaning, 2 idiom/register — 19 entries took both passes).
// sameAsEn: kept 15, translated 0, ADDED 1 (label.mix — Mix is the glossary
// root AND the English word, so check-i18n assertion 4 needs the flag).
// termNote exemptions: 0 — every glossary term applied, root or listed
// abbreviation, and nothing on this page needed a contextual exemption.
// Left as drafted: the rest. reviewed: false throughout — no native speaker yet.
//
// DECISIONS THE NEXT READER NEEDS, each with the measurement behind it:
//
//  - RÉVERB, NOT RÉVERBÉRATION. The .fx-title box is 62.00 px and the root
//    measures 109.38 px against Réverb's 51.84. So the six reverb tip TITLES
//    all read "… de la réverb" as well, matching the caption the user can see,
//    rather than putting the root in the titles and the abbreviation on screen.
//  - FILTRE PB stays on the caption — .lp-filter-toggle's content box is 78 px
//    and "Filtre passe-bas" measures 100.16 — while tip.lpFilterEnabled's title
//    spells it out. Both are listed forms of one glossary row, and a 260 px
//    surface is where an abbreviation stops being necessary (M2 finding 9).
//  - AMOUNT → QUANTITÉ. Dosage is forbidden and Ampleur is forbidden too (it is
//    the suite's Depth). The three fine-band BODIES already said "la quantité
//    d'éclosion", so the caption is settled by its own body. Measured 116.09 /
//    97.41 / 106.72 / 87.89 / 110.59 px against 234 / 169 / 169 / 169 / 234 px
//    cells — every one fits with room.
//  - HUM SUSTAIN → MAINTIEN BOURDON. Tenue is forbidden, and unlike O-Bowed and
//    O-Formant this page has NO competing Sustain control, so there is nothing
//    for a termNote to exempt. 114.19 px in a 169 px cell. tip.damping's body
//    follows it — one page, one word for sustain.
//  - TUNING TAB → ACCORD, not Gamme. The glossary keeps two words for two
//    things and this page has both: the tab is the ACCORD, the library holds
//    GAMMES. 63.19 px in a 265 px flex:1 tab.
//  - PARTIAL TUNE → "Accord des partiels" on the CAPTION as well as in the tip,
//    because the root fits: 125.92 px in a 174.5 px cell. One control, one
//    French name — the caption and the tip title no longer differ.
//  - "EXP." / "LOG." KEEP THEIR FRENCH ABBREVIATING PERIOD, and
//    tip.velocityCurve's body still names the ENGLISH faces "Exp" and "Log".
//    The lint reports both captions as straight copies because its norm()
//    strips a trailing period; check-i18n compares bytes and does not. NEITHER
//    may take sameAsEn — flagging one disarms assertion 4 for it (N3
//    correction 26). Reported to the orchestrator as a lint over-report.
//  - tip.highFidelity's BODY IS NO LONGER THE v4.1.5 PROSE VERBATIM IN FRENCH.
//    The draft said "pour une tenue maximale" where the English says "for
//    maximum sustain fidelity" — it had dropped the fidelity, which is the
//    whole point of the control. The ENGLISH is still verbatim. It is also the
//    only tip that grew: 103.2 → 119.9 px, bottom clearance 53.6 → 37.0, top
//    pinned at 443.2, so it grew DOWNWARD and never reached the y floor.
//  - CHOICE-PARAMETER FACES STAY ENGLISH inside the French bodies (Bronze, Cast
//    Iron, Click, Thud, Ping, Normal, PingPong, Linear) because they are
//    I18N_EXEMPT and render English on screen; LOCALIZED faces are named in
//    French — the four bypass bodies say "affiche Marche" and ui.on IS Marche.
//    N4 correction 34 and N8 correction 53, both arms, checked on this page.
//  - THE TYPOGRAPHY PASS added 69 U+00A0 (30 before %, 4 before a colon, 11
//    before ; ! ?, 24 between a number and its unit), scoped by a state machine
//    over the fr: blocks with comment lines skipped, and audited afterwards:
//    zero U+00A0 outside a t:/b: value, zero en entries changed by import
//    comparison, TIP_BINDINGS and I18N_EXEMPT byte-identical.
//
// LABELS AND HOVER-HELP. v4.2.0 localized the page's captions and shipped I18N
// empty with TIP_BINDINGS = [], because the plugin had no tooltip renderer at
// all — no #tooltip surface, no .tooltip rule, no hover handler. v4.3.0 adds
// the renderer (index.html, setupTooltips(), ported from O-simpleFM's delegated
// cursor-following family) and 65 hover-help entries in the SAME commit.
//
// That pairing is the point. canon v2's applyI18n() writes data-tip-title and
// data-tip ATTRIBUTES onto the anchors in TIP_BINDINGS and stops there; the
// thing that reads them and paints a surface is per-plugin code outside the
// canon. Authoring the copy alone would have shipped 65 invisible strings and
// three green gates — check-i18n reads the table statically, check-ui-labels
// has no tooltip awareness whatsoever, and boot-all-uis counts aria-label and
// title and never data-tip. tests/ui_tip_render_check.js is the assertion none
// of those three can make, and it is the first runnable gate this plugin has.
//
// An ES module that EXPORTS ONLY. It must never self-execute: a bare top-level
// statement here throws out of module evaluation and takes every later
// initializer on the page with it (pattern_module_toplevel_init_tdz).
// check-i18n assertion 7 enforces it.
//
// SERVED ROOT IS Resources/ui, read from CMakeLists.txt before a byte was
// written here — NOT Source/ui/public, which this plugin does not have. The
// binary-data target O-Bells_UIResources carries no namespace argument, so it
// takes the default BinaryData namespace and works only because it is the only
// such target in this plugin; this file was added to that EXISTING SOURCES list
// rather than to a second target, which would collide on the BinaryData
// namespace (critical_dual_binary_data_namespace_collision).
//
// FOUR PLACES, ONE COMMIT: this file on disk, the SOURCES list in
// CMakeLists.txt, a getResource() branch in PluginEditor.cpp, and the import in
// the inline module in index.html. Miss one and the page 404s at runtime and
// presents as a dead panel with no other symptom (assertion 8).
//
// FILENAME: no hyphen. juce_add_binary_data STRIPS hyphens rather than
// converting them to underscores, so a second file named i18n-fr.js would have
// to be reached as the symbol i18nfr_js (critical_binary_data_strips_hyphens).
// One combined file for both languages sidesteps the question entirely.
//
// NO MARKUP. This table is data, never HTML. check-i18n assertion 9 rejects any
// innerHTML reference here and any string literal containing an opening angle
// bracket.
//
// ── WHERE THE COPY LIVES, AND WHY THE COUNT IS NOT THE EXTRACTOR'S ─────────
//
// scripts/i18n-extract.js skips js/tuning-panel.js BY FILENAME
// (i18n-extract.js:442), with no ownership test. That skip is correct for
// O-Wind, which consumes the MODULE file by reference from
// ${CMAKE_SOURCE_DIR}/modules/. It is wrong here: this plugin owns its copy —
// the header says "part of O-Bells", it is 279 lines diverged from
// modules/tuning/scala-tuning-engine/js/tuning-panel.js, and O-Bells has no
// dependencies.json listing the module, so /module-upgrade will not revert an
// edit to it. So the Tuning tab IS in scope and its ~34 strings are keyed here,
// on top of the 79 the extractor found in index.html.
//
// Half of that file IS reachable by the gates and half is not, which is worth
// stating precisely rather than repeating the dispatch's blanket claim that
// neither gate sees it:
//   - check-i18n assertions 12/13/15 DO scan js/tuning-panel.js — pageModules
//     is built from every top-level .js in the served js/ directory.
//   - assertion 10 does NOT, because it walks index.html's text nodes only.
//   - assertion 12's innerHTML arm reads only a literal sitting on the RHS of
//     the assignment, so the panel's `html += ...` accumulators (the interval
//     list, the matrix, the rotation table, the library list) are invisible to
//     it. They are keyed here regardless, and driven in the browser to prove it.
//
// ALL FRENCH IS MACHINE-DRAFTED AND FLAGGED `reviewed: false`. No native
// speaker has read it. `node scripts/check-i18n.js` prints the worklist.
//
// The tuning-panel and effects-chain French below is taken VERBATIM from
// O-IntonationPad v2.9.0, which localized the same panel and the same
// Chorus/Delay/EQ/Reverb chain. Two hand-copies of one panel disagreeing about
// the French would be a worse outcome than either translation alone.
// ============================================================================

export const LANGUAGES = ['en', 'fr', 'zh-Hans'];

// ── HOVER-HELP (v4.3.0, Stage M batch M3) ──────────────────────────────────
//
// 63 parameter tips + 2 chrome tips = 65 entries, one per BOUND anchor below.
// v4.2.0 shipped this object EMPTY and TIP_BINDINGS as [], because the page had
// no renderer to paint what applyI18n() writes. v4.3.0 adds the renderer
// (index.html, setupTooltips()) and this copy in the same commit; either one
// alone is invisible.
//
// TITLE. The page's own caption, verbatim from LABELS, wherever the caption and
// the parameter name agree. Where the caption is that name with letters missing
// — P.Env Time, Pre-dly, Sub, Oct, Mid Freq, A4 REF — the tip spells it out:
// a 260px surface is exactly where an abbreviation stops being necessary, and
// the spelled form is also the automation-lane name. That is M2 finding 9's
// rule, and it is NOT the same as overruling a caption that disagrees.
//
// BODY. What the control does, when to reach for it, ending with the range and
// unit. Prose, so it takes FRENCH convention: decimal COMMA, a space before %,
// U+2212 for the minus. The READOUT keeps its point (0.50, 1.00) because D-03
// exempts the readout NODE and that has not moved. They differ on purpose.
//
// WHERE THE RANGES COME FROM. plugins/O-Bells/.planning/params.tsv is the
// runtime inventory and is authoritative for the parameter's own range. 45 of
// the 65 rows carry a real `label`; for the other 20 the unit is recovered from
// the page's OWN formatter and the file:line is cited on the entry. Three
// ranges are recovered even though a label exists, because the page's formatter
// disagrees with the raw range and the user reads the page:
//   - every 0..1 percentage renders 0-100 % (index.html:2034 and its 20 siblings);
//   - delayTime dumps `s` 0.001..2.000 and the knob renders MILLISECONDS
//     (index.html:3008, setupFxKnob('delayTime', ..., 1, 2000, ' ms'));
//   - unisonDetune / partialTuning dump `cents` and the readout writes `ct`
//     (index.html:2060, :2064) — the body says "cents" because that is the
//     word, and the readout's abbreviation is not prose.
//
// CHOICE OPTION STRINGS INSIDE A BODY. Bronze / Cast Iron / Click / Ping /
// Normal / PingPong / Linear stay in ENGLISH inside the French bodies, and this
// is deliberate rather than an oversight: they are AudioParameterChoice options
// the host shows in its automation lane and the page shows unlocalized under
// D-01 arm 1 (see I18N_EXEMPT). A body that translated them would name buttons
// that do not exist. The SENTENCE around them is French; the identifiers are
// not. The Off/On of a boolean is a different case — Off and On are not
// rendered anywhere as option text on this page, so the body says
// "Arrêt ou Marche", matching the ui.off / ui.on captions the FX buttons wear.
//
// TWO PARAMETERS HAVE NO ENTRY, AND THAT IS A FINDING, NOT A GAP:
// tuning_pitchBendRange and tuning_temperamentPreset are host-reachable and
// page-unreachable. See the note above TIP_BINDINGS.
//
// ALL FRENCH IS A MACHINE DRAFT, `reviewed: false` on all 65.
export const I18N = Object.freeze({

    // ── Instrument tab: Synthesis ───────────────────────────────────────────
    'tip.damping': {
        en: { t: 'Damping',
              b: 'Sets how quickly the hum and the prime — the two lowest partials — give up their energy once the strike and body stages have passed, and how fast the bell fades after the key is released: a 3 s release at 0 %, 0.5 s at 100 %. The higher partials are not touched; the stage times, Material and Acoustic Brightness set their decay. 0 to 100 %.' },
        fr: { t: 'Amortissement',
              b: 'Règle la vitesse à laquelle le bourdon et la prime — les deux partiels les plus graves — perdent leur énergie une fois les étapes de frappe et de corps passées, et la vitesse à laquelle la cloche s’éteint après le relâchement de la touche : relâchement de 3 s à 0 %, de 0,5 s à 100 %. Les partiels aigus ne sont pas touchés ; les durées d’étape, le matériau et la brillance acoustique règlent leur déclin. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '阻尼',
              b: '设定嗡鸣与基音（最低的两个分音）在击奏段和共鸣体段结束之后放弃能量的快慢，以及松键之后钟声消失的速度：0% 时释音为 3 s，100% 时为 0.5 s。更高的分音不受影响，它们的衰减由各段时长、材质和声学明亮度决定。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.overtoneBrightness': {
        en: { t: 'Overtone Brightness',
              b: 'Balances the upper partials against the fundamental. Raise it for a glassy, bell-like shimmer; lower it for a darker, more wooden strike. 0 to 100 %.' },
        fr: { t: 'Brillance harmonique',
              b: 'Équilibre les partiels aigus par rapport au fondamental. Augmentez pour un miroitement vitreux ; diminuez pour une frappe plus sombre et boisée. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '泛音明亮度',
              b: '在高阶分音与基频之间取得平衡。调高可得到玻璃般的钟声微光，调低则是更暗、更接近木质的击奏。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.acousticBrightness': {
        en: { t: 'Acoustic Brightness',
              b: 'Tilts the whole resonator towards the treble, the way a thinner casting or a harder alloy would. It colours the body rather than the strike. 0 to 100 %.' },
        fr: { t: 'Brillance acoustique',
              b: 'Incline tout le résonateur vers l’aigu, comme le ferait une fonte plus fine ou un alliage plus dur. Colore le corps plutôt que la frappe. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '声学明亮度',
              b: '把整个共鸣体向高音方向倾斜，就像更薄的铸件或更硬的合金那样。它着色的是共鸣体，而不是击奏。0 到 100%。',
              reviewed: 'bt' },
    },
    // The option words stay English on BOTH sides — D-01 arm 1, and they are
    // also what the .param-value readout writes (arm 3). See I18N_EXEMPT.
    'tip.material': {
        en: { t: 'Material',
              b: 'Chooses the alloy the resonator models, which sets its partial ratios and its natural decay. Bronze is the orchestral tubular-bell voice; Cast Iron is the heaviest and the slowest to die away. Bronze, Brass, Steel, Aluminum or Cast Iron.' },
        fr: { t: 'Matériau',
              b: 'Choisit l’alliage modélisé par le résonateur, ce qui fixe ses rapports de partiels et sa décroissance naturelle. Bronze est la voix de cloche tubulaire d’orchestre ; Cast Iron est la plus lourde et la plus lente à s’éteindre. Bronze, Brass, Steel, Aluminum ou Cast Iron.',
              reviewed: true },
    
        'zh-Hans': { t: '材质',
              b: '选择共鸣体所模拟的合金，它决定分音比例和自然衰减。Bronze 是管钟在乐队中的音色；Cast Iron 最重，也最慢消失。Bronze、Brass、Steel、Aluminum 或 Cast Iron。',
              reviewed: 'bt' },
    },
    'tip.inharmonicity': {
        en: { t: 'Inharmonicity',
              b: 'Pushes the partials away from whole-number ratios, which is what makes a bell sound like a bell rather than an organ pipe. Too much and the pitch turns ambiguous. 0 to 100 %.' },
        fr: { t: 'Inharmonicité',
              b: 'Écarte les partiels des rapports entiers, ce qui donne à une cloche son timbre plutôt que celui d’un tuyau d’orgue. Trop d’inharmonicité rend la hauteur ambiguë. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '非谐性',
              b: '把分音推离整数比，正是这一点让钟听起来像钟而不像管风琴的音管。推得太多，音高就变得含糊。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.airAbsorption': {
        en: { t: 'Air Absorption',
              b: 'Models the high frequencies losing energy to the air as the note travels. It darkens the tail progressively rather than all at once. 0 to 100 %.' },
        fr: { t: 'Absorption air',
              b: 'Modélise la perte d’énergie des aigus dans l’air pendant que la note voyage. Assombrit la queue progressivement plutôt que d’un seul coup. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '空气吸收',
              b: '模拟音符传播时高频向空气流失能量的过程。它让尾音逐步变暗，而不是一次性变暗。0 到 100%。',
              reviewed: 'bt' },
    },
    // UNIT RECOVERED — params.tsv `label` is empty. index.html:2038-2042 renders
    // ms below one second and seconds above it.
    'tip.airAbsorptionTime': {
        en: { t: 'Air Time',
              b: 'Sets how long that air-absorption darkening takes to run its course. Short values dull the tail almost immediately; long values keep the top open for seconds. 100 ms to 10.0 s.' },
        fr: { t: 'Durée air',
              b: 'Règle le temps que met cet assombrissement par absorption de l’air à s’accomplir. Les valeurs courtes ternissent la queue presque aussitôt ; les longues gardent l’aigu ouvert pendant des secondes. 100 ms à 10,0 s.',
              reviewed: true },
    
        'zh-Hans': { t: '空气时间',
              b: '设定那种空气吸收的变暗过程走完需要多久。短值几乎立刻让尾音变钝，长值则让高频敞开数秒。100 ms 到 10.0 s。',
              reviewed: 'bt' },
    },
    // UNIT RECOVERED — empty `label`; index.html:2048 renders 25 + v*375 ms.
    'tip.bloomSpeed': {
        en: { t: 'Bloom Speed',
              b: 'Bloom is the swell that arrives just after the strike, as the partials come into phase. This sets how long that swell takes to arrive. 25 to 400 ms.' },
        fr: { t: 'Vitesse éclosion',
              b: 'L’éclosion est l’enflement qui suit immédiatement la frappe, quand les partiels se mettent en phase. Règle le temps que met cet enflement à venir. 25 à 400 ms.',
              reviewed: true },
    
        'zh-Hans': { t: '绽放速度',
              b: '绽放是击奏之后随分音进入同相而到来的那一次涨起。这里设定那次涨起到来所需的时间。25 到 400 ms。',
              reviewed: 'bt' },
    },
    'tip.bloomAmount': {
        en: { t: 'Bloom Amount',
              b: 'Sets how much of that post-strike swell is audible. At zero the bell simply decays from its loudest point. 0 to 100 %.' },
        fr: { t: 'Quantité éclosion',
              b: 'Règle la part audible de cet enflement après la frappe. À zéro, la cloche décroît simplement depuis son maximum. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '绽放量',
              b: '设定击奏之后那次涨起有多少能被听见。为零时，钟声只是从最响处开始衰减。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.shimmer': {
        en: { t: 'Shimmer',
              b: 'Adds a slow beating between closely detuned partials — the flutter a real bell gets from its own asymmetry. 0 to 100 %.' },
        fr: { t: 'Shimmer',
              b: 'Ajoute un battement lent entre des partiels légèrement désaccordés — le frémissement qu’une vraie cloche tient de sa propre asymétrie. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '微光',
              b: '在彼此略微失谐的分音之间加入缓慢的拍频，也就是真实的钟因自身不对称而产生的颤动。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.bloomFineEnabled': {
        en: { t: 'Bloom Fine Controls',
              b: 'Replaces the two main Bloom sliders with six per-band controls, so low, mid and high partials can bloom at different speeds and depths. The two main sliders are disabled while it is on. Off or On.' },
        fr: { t: 'Réglages fins d’éclosion',
              b: 'Remplace les deux curseurs principaux d’éclosion par six commandes par bande, afin que les partiels graves, médiums et aigus éclosent à des vitesses et des profondeurs différentes. Les deux curseurs principaux sont désactivés tant qu’il est actif. Arrêt ou Marche.',
              reviewed: true },
    
        'zh-Hans': { t: '绽放精细控制',
              b: '用六个分频段控制取代两个主绽放滑块，让低、中、高分音能以不同的速度和深度绽放。开启期间两个主滑块被禁用。关闭或开启。',
              reviewed: 'bt' },
    },
    // UNIT RECOVERED for all three — empty `label`; index.html:2051, :2052,
    // :2053 render 15 + v*235, 25 + v*375 and 50 + v*750 milliseconds.
    'tip.bloomSpeedLow': {
        en: { t: 'Speed Low',
              b: 'Sets the bloom time for the low partials alone. Large bells swell slowest down here. Available only while Bloom Fine Controls is on. 15 to 250 ms.' },
        fr: { t: 'Vitesse grave',
              b: 'Règle le temps d’éclosion des seuls partiels graves. C’est ici que les grandes cloches enflent le plus lentement. Disponible seulement quand les réglages fins d’éclosion sont actifs. 15 à 250 ms.',
              reviewed: true },
    
        'zh-Hans': { t: '低频速度',
              b: '只设定低分音的绽放时间。大钟在这一段涨得最慢。仅在绽放精细控制开启时可用。15 到 250 ms。',
              reviewed: 'bt' },
    },
    'tip.bloomSpeedMid': {
        en: { t: 'Speed Mid',
              b: 'Sets the bloom time for the middle partials, the band that carries most of the perceived pitch. Available only while Bloom Fine Controls is on. 25 to 400 ms.' },
        fr: { t: 'Vitesse médium',
              b: 'Règle le temps d’éclosion des partiels médiums, la bande qui porte l’essentiel de la hauteur perçue. Disponible seulement quand les réglages fins d’éclosion sont actifs. 25 à 400 ms.',
              reviewed: true },
    
        'zh-Hans': { t: '中频速度',
              b: '设定中分音的绽放时间，这一段承载了大部分可感知的音高。仅在绽放精细控制开启时可用。25 到 400 ms。',
              reviewed: 'bt' },
    },
    'tip.bloomSpeedHigh': {
        en: { t: 'Speed High',
              b: 'Sets the bloom time for the high partials. Slow values here make the top of the bell arrive noticeably after the strike. Available only while Bloom Fine Controls is on. 50 to 800 ms.' },
        fr: { t: 'Vitesse aigu',
              b: 'Règle le temps d’éclosion des partiels aigus. Une valeur lente fait arriver le haut de la cloche nettement après la frappe. Disponible seulement quand les réglages fins d’éclosion sont actifs. 50 à 800 ms.',
              reviewed: true },
    
        'zh-Hans': { t: '高频速度',
              b: '设定高分音的绽放时间。这里取慢值，会让钟的高频明显晚于击奏才到来。仅在绽放精细控制开启时可用。50 到 800 ms。',
              reviewed: 'bt' },
    },
    'tip.bloomAmountLow': {
        en: { t: 'Amount Low',
              b: 'Sets how much bloom the low partials get. Available only while Bloom Fine Controls is on. 0 to 100 %.' },
        fr: { t: 'Quantité grave',
              b: 'Règle la quantité d’éclosion appliquée aux partiels graves. Disponible seulement quand les réglages fins d’éclosion sont actifs. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '低频量',
              b: '设定低分音获得多少绽放。仅在绽放精细控制开启时可用。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.bloomAmountMid': {
        en: { t: 'Amount Mid',
              b: 'Sets how much bloom the middle partials get. Available only while Bloom Fine Controls is on. 0 to 100 %.' },
        fr: { t: 'Quantité médium',
              b: 'Règle la quantité d’éclosion appliquée aux partiels médiums. Disponible seulement quand les réglages fins d’éclosion sont actifs. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '中频量',
              b: '设定中分音获得多少绽放。仅在绽放精细控制开启时可用。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.bloomAmountHigh': {
        en: { t: 'Amount High',
              b: 'Sets how much bloom the high partials get. Available only while Bloom Fine Controls is on. 0 to 100 %.' },
        fr: { t: 'Quantité aigu',
              b: 'Règle la quantité d’éclosion appliquée aux partiels aigus. Disponible seulement quand les réglages fins d’éclosion sont actifs. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '高频量',
              b: '设定高分音获得多少绽放。仅在绽放精细控制开启时可用。0 到 100%。',
              reviewed: 'bt' },
    },

    // ── Instrument tab: Partials (v4.7.1) ───────────────────────────────────
    // Controls for the four v4.7.0 timbral-range parameters. Bodies read against
    // BellVoice.cpp / CHANGELOG 4.7.0: the prime is ratio 1.0 in every model;
    // on a model Inharmonicity stretches the one table (slots 2-7) instead of
    // morphing three; Hum Follow reaches EVERY partial's hum stage and is masked
    // by the Damping-driven release once the key is up. The model option words
    // stay English on every arm — D-01 arms 1 and 3, as tip.material.
    // fr drafted this step: reviewed: false. zh-Hans machine draft: 'mt'.
    'tip.partialModel': {
        en: { t: 'Partial Model',
              b: 'Chooses which struck body the partial ratios and levels come from. Classic is the original O-Bells voice, where Inharmonicity morphs harmonic into bell into gamelan. Tubular is a chime, Plate a clangorous metal disc, Bowl a singing bowl and Glass a wine glass; on these four, Inharmonicity stretches or squeezes the one table instead. The prime stays on the played pitch in every model, so the tuning holds. Classic, Tubular, Plate, Bowl or Glass.' },
        fr: { t: 'Modèle de partiels',
              b: 'Choisit le corps frappé dont proviennent les rapports et les niveaux des partiels. Classic est la voix d’origine d’O-Bells, où l’inharmonicité passe de l’harmonique à la cloche puis au gamelan. Tubular est une cloche tubulaire, Plate un disque de métal au timbre discordant, Bowl un bol chantant et Glass un verre à pied ; sur ces quatre modèles, l’inharmonicité étire ou resserre plutôt la table unique. La prime reste sur la hauteur jouée dans chaque modèle, donc l’accord tient. Classic, Tubular, Plate, Bowl ou Glass.',
              reviewed: false },

        'zh-Hans': { t: '分音模型',
              b: '选择分音比例和电平取自哪一种被击奏的物体。Classic 是 O-Bells 原本的音色，其中非谐性从谐波过渡到钟再到甘美兰。Tubular 是管钟，Plate 是铿锵的金属圆板，Bowl 是颂钵，Glass 是高脚酒杯；在这四种模型上，非谐性改为拉伸或压缩这一张表。在每种模型中基音都保持在所演奏的音高上，因此调音不受影响。Classic、Tubular、Plate、Bowl 或 Glass。',
              reviewed: 'mt' },
    },
    'tip.humLevel': {
        en: { t: 'Hum Level',
              b: 'Sets the level of the hum — the lowest partial, an octave under the strike tone. Lower, the bell turns lighter; higher, it gains weight. The Sub and Oct layers follow it. −24 to +6 dB.' },
        fr: { t: 'Niveau bourdon',
              b: 'Règle le niveau du bourdon — le partiel le plus grave, une octave sous le son de frappe. Plus bas, la cloche s’allège ; plus haut, elle prend du poids. Les couches Sub et Oct le suivent. −24 à +6 dB.',
              reviewed: false },

        'zh-Hans': { t: '嗡鸣电平',
              b: '设定嗡鸣的电平，也就是最低的分音，比击奏音低一个八度。调低，钟声更轻；调高，钟声更有分量。低音层和八度层随之变化。−24 到 +6 dB。',
              reviewed: 'mt' },
    },
    'tip.primeLevel': {
        en: { t: 'Prime Level',
              b: 'Sets the level of the prime — the partial on the played pitch, the one the ear takes as the note. Lower, the upper partials and the hum carry the sound; higher, the bell is plainer and more clearly pitched. The Sub and Oct layers follow it. −24 to +6 dB.' },
        fr: { t: 'Niveau prime',
              b: 'Règle le niveau de la prime — le partiel situé sur la hauteur jouée, celui que l’oreille prend pour la note. Plus bas, les partiels aigus et le bourdon portent le son ; plus haut, la cloche est plus simple et sa hauteur plus nette. Les couches Sub et Oct le suivent. −24 à +6 dB.',
              reviewed: false },

        'zh-Hans': { t: '基音电平',
              b: '设定基音的电平，也就是位于所演奏音高上的分音，耳朵把它听作这个音。调低，由较高的分音和嗡鸣来承载声音；调高，钟声更朴素、音高更明确。低音层和八度层随之变化。−24 到 +6 dB。',
              reviewed: 'mt' },
    },
    'tip.humFollow': {
        en: { t: 'Hum Follow',
              b: 'Ties the length of the last stage of every partial — the hum stage — to Body Time. At 0 % that tail runs on its own clock, so even a short body rings for seconds; at 100 % a short Body Time gives a short tail and a long one a long tail. It is heard on held notes: after the key is released, Damping sets the fade. 0 to 100 %.' },
        fr: { t: 'Suivi bourdon',
              b: 'Lie la durée de la dernière étape de chaque partiel — l’étape du bourdon — à la durée du corps. À 0 %, cette queue suit sa propre horloge, si bien que même un corps court résonne plusieurs secondes ; à 100 %, une durée de corps courte donne une queue courte, une longue une queue longue. S’entend sur les notes tenues : après le relâchement de la touche, c’est l’amortissement qui règle l’extinction. 0 à 100 %.',
              reviewed: false },

        'zh-Hans': { t: '嗡鸣跟随',
              b: '把每个分音的最后一段（嗡鸣段）的长度与共鸣体时间联系起来。0% 时这条尾音按自己的时钟走，所以即使共鸣体很短也会响上好几秒；100% 时，共鸣体时间短则尾音短，长则尾音长。它在保持的音符上才听得出来：松键之后，由阻尼决定释音的快慢。0 到 100%。',
              reviewed: 'mt' },
    },

    // ── Instrument tab: Ensemble ────────────────────────────────────────────
    // UNIT RECOVERED — empty `label`; index.html:2059 renders a bare count.
    'tip.unisonCount': {
        en: { t: 'Unison',
              b: 'Stacks slightly detuned copies of the bell for a wider, thicker strike. Every extra voice costs CPU on every note. 1 to 4 voices.' },
        fr: { t: 'Unisson',
              b: 'Empile des copies légèrement désaccordées de la cloche pour une frappe plus large et plus épaisse. Chaque voix supplémentaire coûte du processeur à chaque note. 1 à 4 voix.',
              reviewed: true },
    
        'zh-Hans': { t: '齐奏',
              b: '叠加略微失谐的钟声副本，得到更宽、更厚的击奏。每多一个声部，每个音符都要多花 CPU。1 到 4 个声部。',
              reviewed: 'bt' },
    },
    'tip.unisonDetune': {
        en: { t: 'Detune',
              b: 'Spreads the unison voices apart in pitch. A little thickens; a lot produces a chorus and then sours. Has no effect at one voice. 0 to 50 cents.' },
        fr: { t: 'Désaccord',
              b: 'Écarte les voix d’unisson en hauteur. Un peu épaissit ; beaucoup produit un chorus puis une fausseté. Sans effet à une seule voix. 0 à 50 cents.',
              reviewed: true },
    
        'zh-Hans': { t: '失谐',
              b: '把齐奏各声部在音高上拉开。少量会加厚，大量先形成合唱、随后变得刺耳。只有一个声部时没有作用。0 到 50 音分。',
              reviewed: 'bt' },
    },
    'tip.octaveBlendSub': {
        en: { t: 'Sub Octave',
              b: 'Blends in a copy of the bell an octave below, for weight underneath the strike. 0 to 100 %.' },
        fr: { t: 'Sous-octave',
              b: 'Mélange une copie de la cloche une octave plus bas, pour donner du poids sous la frappe. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '低八度',
              b: '混入一份低八度的钟声副本，为击奏下方增添分量。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.octaveBlendOct': {
        en: { t: 'Octave Up',
              b: 'Blends in a copy of the bell an octave above, for sparkle on the attack. 0 to 100 %.' },
        fr: { t: 'Octave supérieure',
              b: 'Mélange une copie de la cloche une octave plus haut, pour donner de l’éclat à l’attaque. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '高八度',
              b: '混入一份高八度的钟声副本，为起音增添闪亮。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.stereoSpread': {
        en: { t: 'Spread',
              b: 'Places the unison and octave voices across the stereo field. At zero everything sits in the centre. 0 to 100 %.' },
        fr: { t: 'Étalement',
              b: 'Répartit les voix d’unisson et d’octave dans le champ stéréo. À zéro, tout reste au centre. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '扩散',
              b: '把齐奏声部和八度声部安排在立体声场中。为零时一切都位于正中。0 到 100%。',
              reviewed: 'bt' },
    },

    // ── Instrument tab: Onsets ──────────────────────────────────────────────
    'tip.strikePosition': {
        en: { t: 'Strike',
              b: 'Moves the striking point along the bell. Near the rim the upper partials dominate; near the crown the fundamental does. 0 to 100 %.' },
        fr: { t: 'Frappe',
              b: 'Déplace le point de frappe le long de la cloche. Près du bord, les partiels aigus dominent ; près du sommet, c’est le fondamental. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '击奏',
              b: '沿着钟体移动敲击点。靠近钟口时高阶分音占主导，靠近钟顶时则是基频。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.malletHardness': {
        en: { t: 'Mallet',
              b: 'Sets how hard the mallet head is. Soft heads excite the low partials and little else; hard heads put a bright click on the front of the note. 0 to 100 %.' },
        fr: { t: 'Maillet',
              b: 'Règle la dureté de la tête de maillet. Une tête douce n’excite guère que les partiels graves ; une tête dure place un clic brillant en tête de la note. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '槌',
              b: '设定槌头的硬度。软槌头主要激发低分音，别的很少；硬槌头会在音符前端加上一记明亮的咔哒声。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.attackLevel': {
        en: { t: 'Attack Amount',
              b: 'Sets how loud the strike transient is against the ringing body that follows it. 0 to 100 %.' },
        fr: { t: 'Quantité attaque',
              b: 'Règle le niveau du transitoire de frappe par rapport au corps résonant qui le suit. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '起音量',
              b: '设定击奏瞬态相对于其后鸣响的共鸣体有多响。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.strikeNoiseChar': {
        en: { t: 'Noise',
              b: 'Chooses the character of the contact noise at the instant of the strike. Click is dry and wooden, Thud is dull and low, Ping is bright and metallic. Click, Thud or Ping.' },
        fr: { t: 'Bruit',
              b: 'Choisit le caractère du bruit de contact à l’instant de la frappe. Click est sec et boisé, Thud est sourd et grave, Ping est brillant et métallique. Click, Thud ou Ping.',
              reviewed: true },
    
        'zh-Hans': { t: '噪声',
              b: '选择击奏瞬间接触噪声的性格。Click 干燥而木质，Thud 沉闷而低，Ping 明亮而金属。Click、Thud 或 Ping。',
              reviewed: 'bt' },
    },
    // The BODY names the three buttons the page shows (Linear / Exp / Log), not
    // the parameter's own option list (Linear / Exponential / Logarithmic): the
    // user is reading the page. Exp and Log are keyed captions; Linear is the
    // one of the three that is byte-identical to its option and therefore exempt.
    'tip.velocityCurve': {
        en: { t: 'Velocity',
              b: 'Maps how hard you play onto how loud the bell speaks. Linear is one-to-one, Exp needs a firmer touch for the same level, and Log lifts quiet playing. Linear, Exp or Log.' },
        fr: { t: 'Vélocité',
              b: 'Détermine comment la force de jeu se traduit en niveau sonore. Linear est proportionnel, Exp demande un toucher plus ferme pour le même niveau, et Log relève le jeu doux. Linear, Exp ou Log.',
              reviewed: true },
    
        'zh-Hans': { t: '力度',
              b: '把演奏的力度映射到钟声的响度。Linear 是一对一，指数曲线要达到同样的电平需要更实的触键，对数曲线则抬升轻奏。Linear、指数或对数。',
              reviewed: 'bt' },
    },

    // ── Instrument tab: Advanced ────────────────────────────────────────────
    'tip.partialTuning': {
        en: { t: 'Partial Tune',
              b: 'Shifts the third partial alone — the tierce, the partial that carries a church bell’s minor third — against the fundamental without moving the perceived pitch. The hum, the prime and the higher partials stay where they are. It is the shortest road from a tuned bell to a clangorous one. −100 to +100 cents.' },
        fr: { t: 'Accord des partiels',
              b: 'Ne décale que le troisième partiel — la tierce, le partiel qui porte la tierce mineure de la cloche d’église — par rapport au fondamental, sans déplacer la hauteur perçue. Le bourdon, la prime et les partiels aigus restent en place. C’est le chemin le plus court d’une cloche juste à une cloche au timbre discordant. −100 à +100 cents.',
              reviewed: true },
    
        'zh-Hans': { t: '分音调音',
              b: '只把第三分音（三度音，也就是承载教堂钟小三度的那个分音）相对基频移动，而不改变可感知的音高。嗡鸣、基音和更高的分音都留在原处。这是从一口调准的钟走向铿锵刺耳的钟最短的路。−100 到 +100 音分。',
              reviewed: 'bt' },
    },
    'tip.pitchEnvelope': {
        en: { t: 'Pitch Envelope',
              b: 'Sets how far below its pitch the note starts. It rises to the true pitch in the first instants. 100 % starts 50 cents low. 0 to 100 %.' },
        fr: { t: 'Enveloppe de hauteur',
              b: 'Abaisse la hauteur de départ de la note, qui monte ensuite à sa hauteur exacte dans les premiers instants. À 100 %, la note commence 50 cents plus bas. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '音高包络',
              b: '设定音符起始时音高偏低多少，随后在片刻之间升到准确的音高。100% 时，起始音高偏低 50 音分。0 到 100%。',
              reviewed: 'mt' },
    },
    'tip.pitchEnvTime': {
        en: { t: 'Pitch Envelope Time',
              b: 'Sets how fast the pitch rises to the note. After this time about two thirds of the rise is done; the pitch settles after about four times as long. Short values are over almost at once; long values are heard as a bend up to the note. 5 to 200 ms.' },
        fr: { t: 'Durée d’enveloppe de hauteur',
              b: 'Règle la vitesse à laquelle la hauteur monte jusqu’à la note. Au bout de la durée réglée, la montée est faite aux deux tiers environ ; il faut à peu près quatre fois cette durée pour que la hauteur se stabilise. Une valeur courte rend la montée presque immédiate ; une valeur longue la fait entendre comme un glissando ascendant. 5 à 200 ms.',
              reviewed: true },
    
        'zh-Hans': { t: '音高包络时间',
              b: '设定音高升到音符本身音高的快慢。经过所设时间，上升约完成三分之二；约四倍时间后音高稳定下来。短值几乎立刻完成，长值听起来是向上的滑音。5 到 200 ms。',
              reviewed: 'mt' },
    },
    'tip.nonlinearEffects': {
        en: { t: 'Nonlinear',
              b: 'Adds the amplitude-dependent coupling a real bell shows when it is struck hard: partials trade energy and the timbre changes with level. 0 to 100 %.' },
        fr: { t: 'Non linéaire',
              b: 'Ajoute le couplage dépendant de l’amplitude qu’une vraie cloche manifeste sous une frappe forte : les partiels échangent de l’énergie et le timbre change avec le niveau. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '非线性',
              b: '加入真实的钟被重击时表现出的、依赖振幅的耦合：分音之间交换能量，音色随电平变化。0 到 100%。',
              reviewed: 'bt' },
    },

    // ── Instrument tab: Multi-Stage Envelope ────────────────────────────────
    'tip.strikeTime': {
        en: { t: 'Strike Time',
              b: 'Sets the length of the first envelope stage — the strike itself — before the body of the note takes over. 5 to 100 ms.' },
        fr: { t: 'Durée frappe',
              b: 'Règle la durée de la première étape d’enveloppe — la frappe elle-même — avant que le corps de la note prenne le relais. 5 à 100 ms.',
              reviewed: true },
    
        'zh-Hans': { t: '击奏时间',
              b: '设定第一个包络段（击奏本身）的长度，之后由音符的共鸣体接手。5 到 100 ms。',
              reviewed: 'bt' },
    },
    'tip.brilliance': {
        en: { t: 'Brilliance',
              b: 'Sets how long the highest partials survive into the decay. Low values let the top die first, which is what a large bell does. 0 to 100 %.' },
        fr: { t: 'Brillance',
              b: 'Règle la durée de survie des partiels les plus aigus dans la décroissance. Une valeur basse laisse l’aigu mourir en premier, comme le fait une grande cloche. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '亮泽',
              b: '设定最高的分音在衰减中能存活多久。低值让高频先消失，大钟正是这样。0 到 100%。',
              reviewed: 'bt' },
    },
    // UNIT RECOVERED for the upper end — params.tsv gives `ms` 100..5000 and
    // index.html:2074-2077 switches the readout to seconds at 1000 ms.
    'tip.bodyTime': {
        en: { t: 'Body Time',
              b: 'Sets the length of the middle envelope stage — the ringing body between the strike and the hum. 100 ms to 5.0 s.' },
        fr: { t: 'Durée corps',
              b: 'Règle la durée de l’étape médiane de l’enveloppe — le corps résonant entre la frappe et le bourdon. 100 ms à 5,0 s.',
              reviewed: true },
    
        'zh-Hans': { t: '共鸣体时间',
              b: '设定中间那个包络段的长度，也就是击奏与嗡鸣之间鸣响的共鸣体。100 ms 到 5.0 s。',
              reviewed: 'bt' },
    },
    'tip.humSustain': {
        en: { t: 'Hum Sustain',
              b: 'Sets how long the hum note holds — the lowest partial, an octave under the strike tone — once everything above it has gone. 0 to 100 %.' },
        fr: { t: 'Maintien bourdon',
              b: 'Règle la durée de maintien du bourdon — le partiel le plus grave, une octave sous le son de frappe — une fois que tout ce qui est au-dessus a disparu. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '嗡鸣延音',
              b: '设定在它上方的一切都消失之后，嗡鸣音（最低的分音，比击奏音低一个八度）还能保持多久。0 到 100%。',
              reviewed: 'bt' },
    },

    // ── Instrument tab: Filter ──────────────────────────────────────────────
    'tip.lpFilterEnabled': {
        en: { t: 'LP Filter',
              b: 'Switches a low-pass filter into the output path, for taming the top of a bright bell without retuning it. Off or On.' },
        fr: { t: 'Filtre passe-bas',
              b: 'Insère un filtre passe-bas dans le trajet de sortie, pour adoucir l’aigu d’une cloche brillante sans la réaccorder. Arrêt ou Marche.',
              reviewed: true },
    
        'zh-Hans': { t: '低通滤波器',
              b: '把一个低通滤波器接入输出路径，用来驯服明亮钟声的高频而不必重新调音。关闭或开启。',
              reviewed: 'bt' },
    },
    // UNIT RECOVERED — empty `label`; index.html:2080-2084 renders Hz below one
    // kilohertz and kHz above it.
    'tip.lpFilterCutoff': {
        en: { t: 'Cutoff',
              b: 'Sets where that low-pass filter starts to cut. It does nothing until LP Filter is switched on. 200 Hz to 20.0 kHz.' },
        fr: { t: 'Coupure',
              b: 'Règle la fréquence à laquelle ce filtre passe-bas commence à couper. Sans effet tant que le filtre passe-bas n’est pas activé. 200 Hz à 20,0 kHz.',
              reviewed: true },
    
        'zh-Hans': { t: '截止',
              b: '设定那个低通滤波器从哪里开始削减。低通滤波器开启之前它不起任何作用。200 Hz 到 20.0 kHz。',
              reviewed: 'bt' },
    },

    // ── Instrument tab: Performance ─────────────────────────────────────────
    // The BODY is the v4.1.5 .toggle-tooltip prose VERBATIM, both languages,
    // plus the range sentence every body ends with. That bespoke :hover-only
    // note was DELETED in v4.3.0 — it was a second hover surface at z-index 100
    // and would have painted alongside this one. No new prose invented, which
    // is the same rule contract §4 applies to a native title=.
    'tip.highFidelity': {
        en: { t: 'High Fidelity',
              b: 'Disables voice culling for maximum sustain fidelity. May cause CPU overload with long-decay presets and dense polyphony. Off or On.' },
        fr: { t: 'Haute fidélité',
              b: 'Désactive l’élagage des voix pour une fidélité maximale du maintien. Peut surcharger le processeur avec des préréglages à longue décroissance et une polyphonie dense. Arrêt ou Marche.',
              reviewed: true },
    
        'zh-Hans': { t: '高保真',
              b: '禁用声部裁剪，以获得最高的延音保真度。配合长衰减预设和密集复音时可能导致 CPU 过载。关闭或开启。',
              reviewed: 'bt' },
    },

    // ── Instrument tab: Output ──────────────────────────────────────────────
    'tip.humanize': {
        en: { t: 'Humanize',
              b: 'Varies timing, level and tuning very slightly from note to note, so repeated strikes stop sounding identical. 0 to 100 %.' },
        fr: { t: 'Humanisation',
              b: 'Fait varier très légèrement le placement, le niveau et l’accord d’une note à l’autre, pour que les frappes répétées cessent d’être identiques. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '人性化',
              b: '让每个音符的时值、电平和音准都产生极轻微的变化，使重复的击奏不再听起来一模一样。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.outputGain': {
        en: { t: 'Gain',
              b: 'Sets the level leaving the plugin, after the whole effects chain. −24 to +12 dB.' },
        fr: { t: 'Gain',
              b: 'Règle le niveau en sortie, après toute la chaîne d’effets. −24 à +12 dB.',
              reviewed: true },
    
        'zh-Hans': { t: '增益',
              b: '设定经过整条效果链之后离开插件的电平。−24 到 +12 dB。',
              reviewed: 'bt' },
    },

    // ── Tuning tab (js/tuning-panel.js, lazily imported) ────────────────────
    // These two anchors live in the panel imported at index.html:3051, which is
    // absent from the DOM when initI18n() runs. They bind on the
    // window.__reapplyI18n() the panel's own init calls once it has mounted —
    // see the note above TIP_BINDINGS, which records the cost.
    //
    // A4 stays A4 in the French body. Letter pitch notation is deliberately not
    // localized anywhere on this page (see the note above I18N_EXEMPT); writing
    // "la3" here would name something the panel does not say.
    'tip.tuning_masterTune': {
        en: { t: 'A4 Reference',
              b: 'Sets the reference frequency the whole tuning is built from — A4, the concert-pitch anchor. Drag the knob up or down. 400.0 to 480.0 Hz.' },
        fr: { t: 'Référence A4',
              b: 'Règle la fréquence de référence sur laquelle repose tout l’accord — A4, l’ancrage du diapason. Glissez le bouton vers le haut ou vers le bas. 400,0 à 480,0 Hz.',
              reviewed: true },
    
        'zh-Hans': { t: 'A4 基准音高',
              b: '设定整套调音所依据的基准频率，也就是音乐会标准音的锚点 A4。上下拖动旋钮即可。400.0 到 480.0 Hz。',
              reviewed: 'bt' },
    },
    // UNIT RECOVERED — empty `label`, and the value is a RATIO with no unit:
    // js/tuning-panel.js:972 renders it as a bare two-decimal number.
    'tip.tuning_octaveStretch': {
        en: { t: 'Octave Stretch',
              b: 'Widens or narrows every octave by a fixed ratio, the way a piano is stretch-tuned so its inharmonic partials agree. 1.00 leaves the octave pure. 0.95 to 1.25.' },
        fr: { t: 'Étirement d’octave',
              b: 'Élargit ou resserre chaque octave d’un rapport fixe, comme un piano dont l’accord étiré fait concorder les partiels inharmoniques. 1,00 laisse l’octave pure. 0,95 à 1,25.',
              reviewed: true },
    
        'zh-Hans': { t: '八度延展',
              b: '按固定比例加宽或收窄每一个八度，就像钢琴做延展调音以让非谐分音彼此吻合那样。1.00 让八度保持纯正。0.95 到 1.25。',
              reviewed: 'bt' },
    },

    // ── Effects tab: Chorus ─────────────────────────────────────────────────
    // A bypass button's own caption is Marche / Arrêt (ui.on / ui.off), so the
    // tip is titled with the SECTION it switches, which is what sits beside it.
    'tip.chorusBypass': {
        en: { t: 'Chorus',
              b: 'Switches the chorus section in and out of the signal path. The button reads On while the effect is running. Off or On.' },
        fr: { t: 'Chorus',
              b: 'Insère ou retire la section chorus du trajet du signal. Le bouton affiche Marche tant que l’effet fonctionne. Arrêt ou Marche.',
              reviewed: true },
    
        'zh-Hans': { t: '合唱',
              b: '把合唱部分接入或移出信号路径。效果运行时按钮显示“开”。关闭或开启。',
              reviewed: 'bt' },
    },
    'tip.chorusRate': {
        en: { t: 'Chorus Rate',
              b: 'Sets how fast the chorus delay is modulated. Slow settings widen the image; fast settings warble. 0.10 to 10.00 Hz.' },
        fr: { t: 'Vitesse du chorus',
              b: 'Règle la vitesse de modulation du retard du chorus. Les réglages lents élargissent l’image ; les rapides font trembler. 0,10 à 10,00 Hz.',
              reviewed: true },
    
        'zh-Hans': { t: '合唱速率',
              b: '设定合唱延迟被调制的速度。慢速会加宽声像，快速则产生颤音。0.10 到 10.00 Hz。',
              reviewed: 'bt' },
    },
    'tip.chorusDepth': {
        en: { t: 'Chorus Depth',
              b: 'Sets how far the chorus delay swings. A little thickens; a lot detunes audibly. 0 to 100 %.' },
        fr: { t: 'Profondeur du chorus',
              b: 'Règle l’amplitude du balayage du retard du chorus. Un peu épaissit ; beaucoup désaccorde de façon audible. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '合唱深度',
              b: '设定合唱延迟摆动的幅度。少量会加厚，大量则听得出失谐。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.chorusMix': {
        en: { t: 'Chorus Mix',
              b: 'Balances the chorused signal against the dry bell. 0 to 100 %.' },
        fr: { t: 'Mix du chorus',
              b: 'Équilibre le signal traité par le chorus et la cloche sèche. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '合唱混合',
              b: '在加了合唱的信号与干声钟声之间取得平衡。0 到 100%。',
              reviewed: 'bt' },
    },

    // ── Effects tab: Delay ──────────────────────────────────────────────────
    'tip.delayBypass': {
        en: { t: 'Delay',
              b: 'Switches the delay section in and out of the signal path. The button reads On while the effect is running. Off or On.' },
        fr: { t: 'Délai',
              b: 'Insère ou retire la section de délai du trajet du signal. Le bouton affiche Marche tant que l’effet fonctionne. Arrêt ou Marche.',
              reviewed: true },
    
        'zh-Hans': { t: '延迟',
              b: '把延迟部分接入或移出信号路径。效果运行时按钮显示“开”。关闭或开启。',
              reviewed: 'bt' },
    },
    // RANGE RECOVERED FROM THE PAGE, against the dump. params.tsv gives `s`
    // 0.001..2.000; the knob is built with a 1..2000 ms display range and a
    // ' ms' suffix at index.html:2955. The user reads the knob.
    'tip.delayTime': {
        en: { t: 'Delay Time',
              b: 'Sets the gap between the bell and its first echo. 1 to 2000 ms.' },
        fr: { t: 'Durée du délai',
              b: 'Règle l’écart entre la cloche et son premier écho. 1 à 2000 ms.',
              reviewed: true },
    
        'zh-Hans': { t: '延迟时间',
              b: '设定钟声与它第一次回声之间的间隔。1 到 2000 ms。',
              reviewed: 'bt' },
    },
    'tip.delayFeedback': {
        en: { t: 'Delay Feedback',
              b: 'Sets how much of each echo is fed back to make the next one. High values build long trails that fade slowly. 0 to 95 %.' },
        fr: { t: 'Réinjection du délai',
              b: 'Règle la part de chaque écho réinjectée pour produire le suivant. Les valeurs élevées créent de longues traînées qui s’effacent lentement. 0 à 95 %.',
              reviewed: true },
    
        'zh-Hans': { t: '延迟反馈',
              b: '设定每一次回声有多少被送回去生成下一次。高值会堆出缓慢淡出的长尾。0 到 95%。',
              reviewed: 'bt' },
    },
    'tip.delayMode': {
        en: { t: 'Delay Mode',
              b: 'Chooses how the repeats are placed in the stereo field. Normal keeps each echo where the bell was; PingPong alternates them left and right. Normal or PingPong.' },
        fr: { t: 'Mode de délai',
              b: 'Choisit le placement des répétitions dans le champ stéréo. Normal garde chaque écho là où était la cloche ; PingPong les alterne à gauche et à droite. Normal ou PingPong.',
              reviewed: true },
    
        'zh-Hans': { t: '延迟模式',
              b: '选择重复声在立体声场中的摆放方式。Normal 让每次回声留在钟声原来的位置，PingPong 则让它们左右交替。Normal 或 PingPong。',
              reviewed: 'bt' },
    },
    'tip.delayMix': {
        en: { t: 'Delay Mix',
              b: 'Balances the echoes against the dry bell. 0 to 100 %.' },
        fr: { t: 'Mix du délai',
              b: 'Équilibre les échos et la cloche sèche. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '延迟混合',
              b: '在回声与干声钟声之间取得平衡。0 到 100%。',
              reviewed: 'bt' },
    },

    // ── Effects tab: EQ ─────────────────────────────────────────────────────
    'tip.eqBypass': {
        en: { t: 'EQ',
              b: 'Switches the three-band equaliser in and out of the signal path. The button reads On while the effect is running. Off or On.' },
        fr: { t: 'EQ',
              b: 'Insère ou retire l’égaliseur trois bandes du trajet du signal. Le bouton affiche Marche tant que l’effet fonctionne. Arrêt ou Marche.',
              reviewed: true },
    
        'zh-Hans': { t: '均衡',
              b: '把三段均衡器接入或移出信号路径。效果运行时按钮显示“开”。关闭或开启。',
              reviewed: 'bt' },
    },
    'tip.eqLowGain': {
        en: { t: 'EQ Low',
              b: 'Cuts or boosts the low shelf, where the hum note lives. −12 to +12 dB.' },
        fr: { t: 'EQ grave',
              b: 'Atténue ou accentue le plateau grave, là où se trouve le bourdon. −12 à +12 dB.',
              reviewed: true },
    
        'zh-Hans': { t: '均衡低频',
              b: '削减或提升低频搁架，嗡鸣音就住在那里。−12 到 +12 dB。',
              reviewed: 'bt' },
    },
    'tip.eqMidGain': {
        en: { t: 'EQ Mid',
              b: 'Cuts or boosts a peaking band centred on the Mid Freq knob beside it. −12 to +12 dB.' },
        fr: { t: 'EQ médium',
              b: 'Atténue ou accentue une bande en cloche centrée sur la fréquence réglée par le bouton Fréq. méd. voisin. −12 à +12 dB.',
              reviewed: true },
    
        'zh-Hans': { t: '均衡中频',
              b: '削减或提升一个峰型频段，其中心由旁边的中频频率旋钮决定。−12 到 +12 dB。',
              reviewed: 'bt' },
    },
    'tip.eqMidFreq': {
        en: { t: 'EQ Mid Frequency',
              b: 'Sets where the mid band sits. Sweep it to find the ringing partial you want to lift or tame. 200 to 8000 Hz.' },
        fr: { t: 'Fréquence médium de l’EQ',
              b: 'Règle la position de la bande médium. Balayez-la pour trouver le partiel résonant à relever ou à adoucir. 200 à 8000 Hz.',
              reviewed: true },
    
        'zh-Hans': { t: '均衡中频频率',
              b: '设定中频段所在的位置。扫动它，找到你想提升或驯服的那个鸣响分音。200 到 8000 Hz。',
              reviewed: 'bt' },
    },
    'tip.eqHighGain': {
        en: { t: 'EQ High',
              b: 'Cuts or boosts the high shelf, where the strike noise and the brightest partials sit. −12 to +12 dB.' },
        fr: { t: 'EQ aigu',
              b: 'Atténue ou accentue le plateau aigu, là où se trouvent le bruit de frappe et les partiels les plus brillants. −12 à +12 dB.',
              reviewed: true },
    
        'zh-Hans': { t: '均衡高频',
              b: '削减或提升高频搁架，击奏噪声和最明亮的分音都在那里。−12 到 +12 dB。',
              reviewed: 'bt' },
    },

    // ── Effects tab: Reverb ─────────────────────────────────────────────────
    'tip.reverbBypass': {
        en: { t: 'Reverb',
              b: 'Switches the reverb section in and out of the signal path. The button reads On while the effect is running. Off or On.' },
        fr: { t: 'Réverb',
              b: 'Insère ou retire la section de réverbération du trajet du signal. Le bouton affiche Marche tant que l’effet fonctionne. Arrêt ou Marche.',
              reviewed: true },
    
        'zh-Hans': { t: '混响',
              b: '把混响部分接入或移出信号路径。效果运行时按钮显示“开”。关闭或开启。',
              reviewed: 'bt' },
    },
    'tip.reverbSize': {
        en: { t: 'Reverb Size',
              b: 'Sets how large the modelled space is, and with it how long the tail runs. 0 to 100 %.' },
        fr: { t: 'Taille de la réverb',
              b: 'Règle la taille de l’espace modélisé, et par là même la longueur de la queue. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '混响尺寸',
              b: '设定所模拟空间的大小，也随之决定尾音持续多久。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.reverbDamp': {
        en: { t: 'Reverb Damp',
              b: 'Sets how fast the high frequencies disappear from the tail, as soft furnishings would take them. 0 to 100 %.' },
        fr: { t: 'Amortissement de la réverb',
              b: 'Règle la vitesse à laquelle les aigus disparaissent de la queue, comme le feraient des matériaux absorbants. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '混响阻尼',
              b: '设定高频从尾音中消失的速度，就像柔软的陈设会吸走它们那样。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.reverbPredelay': {
        en: { t: 'Reverb Pre-delay',
              b: 'Holds the reverb back after the strike, which keeps the attack clear and pushes the room further away. 0 to 200 ms.' },
        fr: { t: 'Pré-délai de la réverb',
              b: 'Retarde la réverbération après la frappe, ce qui garde l’attaque nette et éloigne la pièce. 0 à 200 ms.',
              reviewed: true },
    
        'zh-Hans': { t: '混响预延迟',
              b: '在击奏之后把混响拖住，这既让起音保持清晰，也把房间推得更远。0 到 200 ms。',
              reviewed: 'bt' },
    },
    'tip.reverbMod': {
        en: { t: 'Reverb Mod',
              b: 'Moves the reverb’s internal delays slowly, which stops a long tail settling into a metallic ring. 0 to 100 %.' },
        fr: { t: 'Modulation de la réverb',
              b: 'Déplace lentement les retards internes de la réverbération, ce qui empêche une longue queue de se figer en résonance métallique. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '混响调制',
              b: '缓慢移动混响内部的延迟，避免长尾音沉淀成金属般的嗡响。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.reverbShimmer': {
        en: { t: 'Reverb Shimmer',
              b: 'Feeds an octave-up copy of the tail back into the reverb, so the decay rises instead of only fading. 0 to 100 %.' },
        fr: { t: 'Shimmer de la réverb',
              b: 'Réinjecte dans la réverbération une copie de la queue transposée à l’octave supérieure, de sorte que la décroissance monte au lieu de seulement s’effacer. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '混响微光',
              b: '把尾音高八度的副本送回混响，让衰减在消退之外还能上行。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.reverbMix': {
        en: { t: 'Reverb Mix',
              b: 'Balances the reverb against the dry bell. 0 to 100 %.' },
        fr: { t: 'Mix de la réverb',
              b: 'Équilibre la réverbération et la cloche sèche. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '混响混合',
              b: '在混响与干声钟声之间取得平衡。0 到 100%。',
              reviewed: 'bt' },
    },

    // ── Chrome ──────────────────────────────────────────────────────────────
    //
    // v4.5.0 — BOTH BODIES BELOW LOST AN ENUMERATION, in en and fr alike.
    //
    // The gear body counted the popover's controls and named the only one it
    // found. That stopped being true when v4.4.0 added the hover-help switch,
    // and no gate in this repo could see it: check-i18n assertion [16] REQUIRES
    // that switch to exist, keyed and bound, which is precisely what makes the
    // clause false. It is DELETED rather than widened to two rows, because a
    // body that counts a panel's controls has to be re-edited every time the
    // panel grows, in every language, and it is that edit that gets forgotten.
    //
    // The language body named the selector's options in full, twice — once in
    // prose and once as a trailing range clause. That was true for exactly as
    // long as the selector held two entries and became false the moment this
    // version added a third. Deleted for the same reason, and because the
    // selector already lists the languages in their own endonyms — the one
    // place the list cannot go stale. The superseded phrasings are recorded in
    // the CHANGELOG and deliberately not repeated here, so a repo grep for
    // either stays at zero.
    'tip.gearBtn': {
        en: { t: 'Settings',
              b: 'Opens the settings panel below the gear. Value readouts stay in English whichever language is chosen.' },
        fr: { t: 'Réglages',
              b: 'Ouvre le panneau de réglages sous l’engrenage. Les valeurs affichées restent en anglais quelle que soit la langue choisie.',
              reviewed: true },
    
        'zh-Hans': { t: '设置',
              b: '打开齿轮下方的设置面板。无论选择哪种语言，数值读数都保持英文。',
              reviewed: 'bt' },
    },
    'tip.langSelect': {
        en: { t: 'Language',
              b: 'Switches every caption and every hover-help note on the page into the language you pick. Value readouts stay in English so they keep matching the host’s automation lane.' },
        fr: { t: 'Langue',
              b: 'Bascule chaque libellé et chaque infobulle de la page dans la langue choisie. Les valeurs affichées restent en anglais afin de continuer à correspondre à la piste d’automation de l’hôte.',
              reviewed: true },
    
        'zh-Hans': { t: '语言',
              b: '把页面上的每一个标签和每一条悬停帮助切换成所选的语言。数值读数保持英文，以便继续与宿主的自动化通道相符。',
              reviewed: 'bt' },
    },
    // v4.4.0 — the switch that reaches this whole layer.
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

// ── THE ONE GLOSSARY COLLISION THIS PAGE PRODUCES, SCREENED AND CHECKED ─────
//
// Pushing this plugin's English label set through scripts/i18n-zh-glossary.js
// reports exactly one root reached by two DIFFERENT English keys:
//
//     阻尼   label.damping "Damping"   and   label.damp "Damp"
//
// R3 says qualify BOTH sides of a collision, never one. It does not apply here,
// and the reason was measured rather than assumed: the two controls live in
// MUTUALLY EXCLUSIVE tab panels and can never be on screen together.
// `.tab-content { display: none }` with `.tab-content.active { display: block }`
// (index.html :179 :191), and the tab handler removes `.active` from every panel
// before adding it to one (:2074). label.damping is inside #instrument-tab at
// :1505; label.damp is generated into #effects-tab at :3037. A reader on this
// page cannot confuse them because a reader on this page can only see one.
//
// Qualifying anyway would have cost twice. Both sides would need a termNote to
// clear rule Z5, which exists for a real collision and not for a hypothetical
// one; and the reverb side is a knob caption in a narrow column whose widest
// sibling is three characters, so a four-character qualification would have been
// the widest caption in that row — a geometry defect introduced to solve a
// collision that does not occur. The English pair carries exactly the same near
// identity and has always shipped.
//
// The MECHANICAL downstream check (group the authored zh renderings, report any
// two different keys sharing one, excluding same-control and same-English pairs)
// finds this pair and nothing else. label.pitchEnv / tip.pitchEnvelope also share
// 音高包络 and are the same control, which is the excluded case.

export const LABELS = Object.freeze({

    // ── Header: preset browser ──────────────────────────────────────────────
    // The two arrows and the name display are NOT keyed: the arrows are glyphs
    // and the name display shows a preset name, which is the JSON filename
    // (D-02, and I18N_EXEMPT below).
    'label.presetSave':  { en: { t: 'Save' }, fr: { t: 'Enreg.', reviewed: true } , 'zh-Hans': { t: '保存', reviewed: 'bt' }},
    'label.presetLoad':  { en: { t: 'Load' }, fr: { t: 'Ouvrir', reviewed: true } , 'zh-Hans': { t: '载入', reviewed: 'bt' }},

    // ── Tab row ─────────────────────────────────────────────────────────────
    'label.tabInstrument': { en: { t: 'Instrument' }, fr: { t: 'Instrument', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '乐器', reviewed: 'bt' }},
    'label.tabTuning':     { en: { t: 'Tuning' },     fr: { t: 'Accord',     reviewed: true } , 'zh-Hans': { t: '调音', reviewed: 'bt' }},
    'label.tabEffects':    { en: { t: 'Effects' },    fr: { t: 'Effets',     reviewed: true } , 'zh-Hans': { t: '效果', reviewed: 'bt' }},

    // ── The CPU warning banner, SPLIT — and the readout moved to the FRONT ──
    // v4.1.5 wrote this as one .cpu-warning-text span holding two text nodes
    // with the live estimate element BETWEEN them: "Estimated bell decay: ~18s.
    // Long decays...". Keying that span whole would make applyLabel's
    // `el.textContent = s` delete the estimate — contract §5's split rule, and
    // the extractor flagged both halves as UNSURE for exactly this reason.
    //
    // Splitting it into prefix + readout + suffix was the first attempt and it
    // FAILED the geometry diff: the French prefix is 54.41px wider than the
    // English one, so the readout moved by exactly that, and no word choice can
    // land two translations within the gate's 0.5px tolerance. Contract §6
    // authors the copy around a constraint rather than engineering around it, so
    // the readout now LEADS — its x is the start of the text block and is
    // language-invariant — and everything after it is this one keyed span, which
    // the diff excludes because it is a label. The number keeps its own bold
    // .cpu-warning-estimate styling, which folding the whole banner into a single
    // composed {s} label would have thrown away.
    'label.cpuWarning': { en: { t: 'estimated bell decay. Long decays with polyphony may cause high CPU usage, distortion, or stuttering.' },
                          fr: { t: 'de décroissance estimée. Les décroissances longues avec polyphonie peuvent provoquer une charge CPU élevée, de la distorsion ou des coupures.', reviewed: true } , 'zh-Hans': { t: '为预计的钟声衰减时长。长衰减配合复音可能导致 CPU 占用过高、失真或卡顿。', reviewed: 'bt' }},

    // ── Instrument tab: Synthesis ───────────────────────────────────────────
    'label.secSynthesis':       { en: { t: 'Synthesis' },           fr: { t: 'Synthèse', reviewed: true } , 'zh-Hans': { t: '合成', reviewed: 'bt' }},
    'label.damping':            { en: { t: 'Damping' },             fr: { t: 'Amortissement', reviewed: true } , 'zh-Hans': { t: '阻尼', reviewed: 'bt' }},
    'label.overtoneBrightness': { en: { t: 'Overtone Brightness' }, fr: { t: 'Brillance harmonique', reviewed: true } , 'zh-Hans': { t: '泛音明亮度', reviewed: 'bt' }},
    'label.acousticBrightness': { en: { t: 'Acoustic Brightness' }, fr: { t: 'Brillance acoustique', reviewed: true } , 'zh-Hans': { t: '声学明亮度', reviewed: 'bt' }},
    'label.material':           { en: { t: 'Material' },            fr: { t: 'Matériau', reviewed: true } , 'zh-Hans': { t: '材质', reviewed: 'bt' }},
    'label.inharmonicity':      { en: { t: 'Inharmonicity' },       fr: { t: 'Inharmonicité', reviewed: true } , 'zh-Hans': { t: '非谐性', reviewed: 'bt' }},
    'label.airAbsorption':      { en: { t: 'Air Absorption' },      fr: { t: 'Absorption air', reviewed: true } , 'zh-Hans': { t: '空气吸收', reviewed: 'bt' }},
    'label.airTime':            { en: { t: 'Air Time' },            fr: { t: 'Durée air', reviewed: true } , 'zh-Hans': { t: '空气时间', reviewed: 'bt' }},

    // "Bloom" is the bell-acoustics term for the swell that follows the strike.
    // "Éclosion" is the French rendering; it is NOT kept in English the way
    // "Shimmer" is, because "shimmer" is a shipped effect NAME across this suite
    // and "bloom" here is a described behaviour.
    'label.bloomSpeed':     { en: { t: 'Bloom Speed' },  fr: { t: 'Vitesse éclosion', reviewed: true } , 'zh-Hans': { t: '绽放速度', reviewed: 'bt' }},
    'label.bloomAmount':    { en: { t: 'Bloom Amount' }, fr: { t: 'Quantité éclosion', reviewed: true } , 'zh-Hans': { t: '绽放量', reviewed: 'bt' }},
    'label.shimmer':        { en: { t: 'Shimmer' },      fr: { t: 'Shimmer', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '微光', reviewed: 'bt' }},
    'label.bloomFineToggle': { en: { t: 'Bloom Fine Controls (Override Mode)' },
                               fr: { t: 'Réglages fins d’éclosion (mode prioritaire)', reviewed: true } , 'zh-Hans': { t: '绽放精细控制（覆盖模式）', reviewed: 'bt' }},
    'label.bloomFineHint':  { en: { t: 'Per-band control - main sliders disabled when active' },
                              fr: { t: 'Réglage par bande - curseurs principaux désactivés', reviewed: true } , 'zh-Hans': { t: '分频段控制——启用时主滑块将被禁用', reviewed: 'bt' }},
    'label.speedLow':       { en: { t: 'Speed Low' },   fr: { t: 'Vitesse grave', reviewed: true } , 'zh-Hans': { t: '低频速度', reviewed: 'bt' }},
    'label.speedMid':       { en: { t: 'Speed Mid' },   fr: { t: 'Vitesse médium', reviewed: true } , 'zh-Hans': { t: '中频速度', reviewed: 'bt' }},
    'label.speedHigh':      { en: { t: 'Speed High' },  fr: { t: 'Vitesse aigu', reviewed: true } , 'zh-Hans': { t: '高频速度', reviewed: 'bt' }},
    'label.amountLow':      { en: { t: 'Amount Low' },  fr: { t: 'Quantité grave', reviewed: true } , 'zh-Hans': { t: '低频量', reviewed: 'bt' }},
    'label.amountMid':      { en: { t: 'Amount Mid' },  fr: { t: 'Quantité médium', reviewed: true } , 'zh-Hans': { t: '中频量', reviewed: 'bt' }},
    'label.amountHigh':     { en: { t: 'Amount High' }, fr: { t: 'Quantité aigu', reviewed: true } , 'zh-Hans': { t: '高频量', reviewed: 'bt' }},

    // ── Instrument tab: Partials (v4.7.1) ───────────────────────────────────
    // Captions are a 4-column .param-row-4 (min-width: 0), so a caption that
    // outgrows its column WRAPS and pushes the row. Widest on each arm measured
    // by check-ui-labels; "Niveau bourdon" is the widest of the twelve.
    'label.secPartials':  { en: { t: 'Partials' },    fr: { t: 'Partiels', reviewed: false } , 'zh-Hans': { t: '分音', reviewed: 'mt' }},
    'label.partialModel': { en: { t: 'Model' },       fr: { t: 'Modèle', reviewed: false } , 'zh-Hans': { t: '模型', reviewed: 'mt' }},
    'label.humLevel':     { en: { t: 'Hum Level' },   fr: { t: 'Niveau bourdon', reviewed: false } , 'zh-Hans': { t: '嗡鸣电平', reviewed: 'mt' }},
    'label.primeLevel':   { en: { t: 'Prime Level' }, fr: { t: 'Niveau prime', reviewed: false } , 'zh-Hans': { t: '基音电平', reviewed: 'mt' }},
    'label.humFollow':    { en: { t: 'Hum Follow' },  fr: { t: 'Suivi bourdon', reviewed: false } , 'zh-Hans': { t: '嗡鸣跟随', reviewed: 'mt' }},

    // ── Instrument tab: Ensemble ────────────────────────────────────────────
    'label.secEnsemble': { en: { t: 'Ensemble' }, fr: { t: 'Ensemble', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '合奏', reviewed: 'bt' }},
    'label.unison':      { en: { t: 'Unison' },   fr: { t: 'Unisson',  reviewed: true } , 'zh-Hans': { t: '齐奏', reviewed: 'bt' }},
    'label.detune':      { en: { t: 'Detune' },   fr: { t: 'Désacc.',  reviewed: true } , 'zh-Hans': { t: '失谐', reviewed: 'bt' }},
    // "Sub" and "Oct" are the octave-below and octave-above blend amounts. Both
    // are the same truncation in French (sub-octave, octave), so both carry
    // sameAsEn rather than a fabricated difference.
    'label.sub':         { en: { t: 'Sub' },      fr: { t: 'Sub',      reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '低音', reviewed: 'bt' }},
    'label.oct':         { en: { t: 'Oct' },      fr: { t: 'Oct',      reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '八度', reviewed: 'bt' }},
    'label.spread':      { en: { t: 'Spread' },   fr: { t: 'Étalement', reviewed: true } , 'zh-Hans': { t: '扩散', reviewed: 'bt' }},

    // ── Instrument tab: Onsets ──────────────────────────────────────────────
    'label.secOnsets':    { en: { t: 'Onsets' },        fr: { t: 'Attaques', reviewed: true } , 'zh-Hans': { t: '起振', reviewed: 'bt' }},
    'label.strike':       { en: { t: 'Strike' },        fr: { t: 'Frappe', reviewed: true } , 'zh-Hans': { t: '击奏', reviewed: 'bt' }},
    'label.mallet':       { en: { t: 'Mallet' },        fr: { t: 'Maillet', reviewed: true } , 'zh-Hans': { t: '槌', reviewed: 'bt' }},
    'label.attackAmount': { en: { t: 'Attack Amount' }, fr: { t: 'Quantité attaque', reviewed: true } , 'zh-Hans': { t: '起音量', reviewed: 'bt' }},
    'label.noise':        { en: { t: 'Noise' },         fr: { t: 'Bruit', reviewed: true } , 'zh-Hans': { t: '噪声', reviewed: 'bt' }},
    'label.velocity':     { en: { t: 'Velocity' },      fr: { t: 'Vélocité', reviewed: true } , 'zh-Hans': { t: '力度', reviewed: 'bt' }},
    // The velocityCurve group is three buttons over ONE AudioParameterChoice
    // whose options are Linear / Exponential / Logarithmic. Only the first
    // caption is byte-identical to its option, so only that one is exempt under
    // D-01 arm 1; "Exp" and "Log" are the plugin's own abbreviations and are
    // plain captions that localize. French takes a point on a truncated
    // abbreviation, which is what makes these genuinely different strings and
    // not a sameAsEn pair.
    'label.velExp':       { en: { t: 'Exp' }, fr: { t: 'Exp.', reviewed: true } , 'zh-Hans': { t: '指数', reviewed: 'bt' }},
    'label.velLog':       { en: { t: 'Log' }, fr: { t: 'Log.', reviewed: true } , 'zh-Hans': { t: '对数', reviewed: 'bt' }},

    // ── Instrument tab: Advanced ────────────────────────────────────────────
    'label.secAdvanced': { en: { t: 'Advanced' },     fr: { t: 'Avancé', reviewed: true } , 'zh-Hans': { t: '进阶', reviewed: 'bt' }},
    'label.partialTune': { en: { t: 'Partial Tune' }, fr: { t: 'Accord des partiels', reviewed: true } , 'zh-Hans': { t: '分音调音', reviewed: 'bt' }},
    'label.pitchEnv':    { en: { t: 'Pitch Env' },    fr: { t: 'Env. hauteur', reviewed: true } , 'zh-Hans': { t: '音高包络', reviewed: 'bt' }},
    // The English is ALREADY abbreviated to fit a quarter-width cell, so the
    // French is held to the same budget rather than spelled out.
    'label.pEnvTime':    { en: { t: 'P.Env Time' },   fr: { t: 'Durée env.', reviewed: true } , 'zh-Hans': { t: '音高包络时间', reviewed: 'bt' }},
    'label.nonlinear':   { en: { t: 'Nonlinear' },    fr: { t: 'Non linéaire', reviewed: true } , 'zh-Hans': { t: '非线性', reviewed: 'bt' }},

    // ── Instrument tab: Multi-Stage Envelope ────────────────────────────────
    'label.secEnvelope':  { en: { t: 'Multi-Stage Envelope' }, fr: { t: 'Enveloppe multi-étages', reviewed: true } , 'zh-Hans': { t: '多段包络', reviewed: 'bt' }},
    'label.envelopeHint': { en: { t: 'Controls how different frequencies decay over time' },
                            fr: { t: 'Règle la décroissance des différentes fréquences dans le temps', reviewed: true } , 'zh-Hans': { t: '控制不同频率随时间衰减的方式', reviewed: 'bt' }},
    'label.strikeTime':   { en: { t: 'Strike Time' }, fr: { t: 'Durée frappe', reviewed: true } , 'zh-Hans': { t: '击奏时间', reviewed: 'bt' }},
    'label.brilliance':   { en: { t: 'Brilliance' },  fr: { t: 'Brillance', reviewed: true } , 'zh-Hans': { t: '亮泽', reviewed: 'bt' }},
    'label.bodyTime':     { en: { t: 'Body Time' },   fr: { t: 'Durée corps', reviewed: true } , 'zh-Hans': { t: '共鸣体时间', reviewed: 'bt' }},
    'label.humSustain':   { en: { t: 'Hum Sustain' }, fr: { t: 'Maintien bourdon', reviewed: true } , 'zh-Hans': { t: '嗡鸣延音', reviewed: 'bt' }},

    // ── Instrument tab: Filter / Performance / Output ───────────────────────
    'label.secFilter':      { en: { t: 'Filter' },    fr: { t: 'Filtre', reviewed: true } , 'zh-Hans': { t: '滤波器', reviewed: 'bt' }},
    'label.lpFilter':       { en: { t: 'LP Filter' }, fr: { t: 'Filtre PB', reviewed: true } , 'zh-Hans': { t: '低通滤波器', reviewed: 'bt' }},
    'label.cutoff':         { en: { t: 'Cutoff' },    fr: { t: 'Coupure', reviewed: true } , 'zh-Hans': { t: '截止', reviewed: 'bt' }},
    'label.secPerformance': { en: { t: 'Performance' }, fr: { t: 'Performance', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '性能', reviewed: 'bt' }},
    'label.highFidelity':   { en: { t: 'High Fidelity' }, fr: { t: 'Haute fidélité', reviewed: true } , 'zh-Hans': { t: '高保真', reviewed: 'bt' }},
    // RETIRED IN v4.3.0 — `label.hiFiNote` used to key the .hi-fi-toggle's own
    // bespoke :hover-only note (a .toggle-tooltip div at z-index 100, shown by
    // a CSS :hover rule). That was a SECOND hover surface: with the new
    // renderer in place, hovering High Fidelity would have painted both at
    // once. The div and its three CSS rules are deleted and the sentence moved
    // VERBATIM, in both languages, into tip.highFidelity's body — the same
    // "reuse the existing wording, invent nothing" rule contract §4 applies to
    // a native title=. Leaving the key here would fail assertion 15 as a dead
    // LABELS entry, so it is gone rather than orphaned.
    'label.secOutput':      { en: { t: 'Output' },   fr: { t: 'Sortie', reviewed: true } , 'zh-Hans': { t: '输出', reviewed: 'bt' }},
    'label.humanize':       { en: { t: 'Humanize' }, fr: { t: 'Humanisation', reviewed: true } , 'zh-Hans': { t: '人性化', reviewed: 'bt' }},
    'label.level':          { en: { t: 'Level' },    fr: { t: 'Niveau', reviewed: true } , 'zh-Hans': { t: '电平', reviewed: 'bt' }},

    // ── Effects tab ─────────────────────────────────────────────────────────
    // Same chain, same French as O-IntonationPad v2.9.0.
    'label.fxChorus': { en: { t: 'Chorus' }, fr: { t: 'Chorus',  reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '合唱', reviewed: 'bt' }},
    'label.fxDelay':  { en: { t: 'Delay' },  fr: { t: 'Délai',   reviewed: true } , 'zh-Hans': { t: '延迟', reviewed: 'bt' }},
    'label.fxEq':     { en: { t: 'EQ' },     fr: { t: 'EQ',      reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '均衡', reviewed: 'bt' }},
    'label.fxReverb': { en: { t: 'Reverb' }, fr: { t: 'Réverb', reviewed: true } , 'zh-Hans': { t: '混响', reviewed: 'bt' }},
    'label.rate':     { en: { t: 'Rate' },     fr: { t: 'Vitesse', reviewed: true } , 'zh-Hans': { t: '速率', reviewed: 'bt' }},
    'label.depth':    { en: { t: 'Depth' },    fr: { t: 'Prof.',   reviewed: true } , 'zh-Hans': { t: '深度', reviewed: 'bt' }},
    'label.mix':      { en: { t: 'Mix' },      fr: { t: 'Mix',  reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '混合', reviewed: 'bt' }},
    'label.time':     { en: { t: 'Time' },     fr: { t: 'Durée',   reviewed: true } , 'zh-Hans': { t: '时间', reviewed: 'bt' }},
    'label.feedback': { en: { t: 'Feedback' }, fr: { t: 'Réinj.',  reviewed: true } , 'zh-Hans': { t: '反馈', reviewed: 'bt' }},
    'label.low':      { en: { t: 'Low' },      fr: { t: 'Grave',   reviewed: true } , 'zh-Hans': { t: '低', reviewed: 'bt' }},
    'label.mid':      { en: { t: 'Mid' },      fr: { t: 'Médium',  reviewed: true } , 'zh-Hans': { t: '中', reviewed: 'bt' }},
    'label.midFreq':  { en: { t: 'Mid Freq' }, fr: { t: 'Fréq. méd.', reviewed: true } , 'zh-Hans': { t: '中频频率', reviewed: 'bt' }},
    'label.high':     { en: { t: 'High' },     fr: { t: 'Aigu',    reviewed: true } , 'zh-Hans': { t: '高', reviewed: 'bt' }},
    'label.size':     { en: { t: 'Size' },     fr: { t: 'Taille',  reviewed: true } , 'zh-Hans': { t: '尺寸', reviewed: 'bt' }},
    'label.damp':     { en: { t: 'Damp' },     fr: { t: 'Amort.', reviewed: true } , 'zh-Hans': { t: '阻尼', reviewed: 'bt' }},
    'label.preDly':   { en: { t: 'Pre-dly' },  fr: { t: 'Pré-dél.', reviewed: true } , 'zh-Hans': { t: '预延迟', reviewed: 'bt' }},
    'label.mod':      { en: { t: 'Mod' },      fr: { t: 'Mod',     reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '调制', reviewed: 'bt' }},
    // Worn by the delay-mode dropdown caption AND by the rotation table's first
    // column header in the tuning panel. One string, one key, two anchors.
    'label.mode':     { en: { t: 'Mode' },     fr: { t: 'Mode',    reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '模式', reviewed: 'bt' }},
    // The two faces of the four FX bypass buttons. Written ONLY by setLabel,
    // from an if/else and never a ternary — check-i18n assertion 13 rejects a
    // conditional inside a setLabel argument (contract §6).
    'ui.on':          { en: { t: 'On' },  fr: { t: 'Marche', reviewed: true } , 'zh-Hans': { t: '开', reviewed: 'bt' }},
    'ui.off':         { en: { t: 'Off' }, fr: { t: 'Arrêt',  reviewed: true } , 'zh-Hans': { t: '关', reviewed: 'bt' }},

    // ── Footer ──────────────────────────────────────────────────────────────
    'label.gain':         { en: { t: 'Gain' }, fr: { t: 'Gain', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '增益', reviewed: 'bt' }},
    // The key NAMES stay: Z-M and Q-P are physical QWERTY positions the page
    // maps by e.key, not words. Only the sentence around them moves.
    'label.keyboardHelp': { en: { t: 'Click or use Z-M, Q-P keys' },
                            fr: { t: 'Cliquer ou utiliser les touches Z-M, Q-P', reviewed: true } , 'zh-Hans': { t: '点击，或使用 Z-M、Q-P 键', reviewed: 'bt' }},

    // ── The settings popover (new in v4.2.0) ────────────────────────────────
    'label.language': { en: { t: 'Language' }, fr: { t: 'Langue', reviewed: true } , 'zh-Hans': { t: '语言', reviewed: 'bt' }},

    // v4.4.0. All four renderings below are settled glossary ROOTS, copied
    // rather than authored: scripts/i18n-fr-glossary.js carries them as the
    // roots for 'hover help', 'on', 'off' and 'toggle hover help'. They take
    // the same review mark this file's other roots carry, and for the same
    // reason — they are not new machine output.
    'label.hoverHelp': { en: { t: 'Hover help' }, fr: { t: 'Infobulles', reviewed: true } , 'zh-Hans': { t: '悬停帮助', reviewed: 'bt' }},

    // ── Tuning panel (js/tuning-panel.js) ───────────────────────────────────
    // PARAMETERISED entries, written through data-i18n-vars. Contract §6: the
    // inflection is authored AROUND, not engineered. English pluralizes zero as
    // "0 notes" and French as "0 note", so the noun moved in front of the
    // number and the count now stands alone — correct at 0, 1 and n in both
    // languages with no plural engine anywhere.
    'label.intervalsHeader': { en: { t: 'Intervals: {n}' }, fr: { t: 'Intervalles : {n}', reviewed: true } , 'zh-Hans': { t: '音程：{n}', reviewed: 'bt' }},
    'label.noteCount':       { en: { t: 'Notes: {n}' },     fr: { t: 'Notes : {n}',       reviewed: true } , 'zh-Hans': { t: '音符：{n}', reviewed: 'bt' }},
    'label.tonic':           { en: { t: 'Tonic' },          fr: { t: 'Tonique', reviewed: true } , 'zh-Hans': { t: '主音', reviewed: 'bt' }},
    'label.scaleIntervals':  { en: { t: 'Scale Intervals' }, fr: { t: 'Intervalles de la gamme', reviewed: true } , 'zh-Hans': { t: '音阶音程', reviewed: 'bt' }},
    'label.vizCircle':       { en: { t: 'Circle' },    fr: { t: 'Cercle',   reviewed: true } , 'zh-Hans': { t: '圆周', reviewed: 'bt' }},
    'label.vizPolar':        { en: { t: 'Polar' },     fr: { t: 'Polaire',  reviewed: true } , 'zh-Hans': { t: '极坐标', reviewed: 'bt' }},
    'label.vizMatrix':       { en: { t: 'Matrix' },    fr: { t: 'Matrice',  reviewed: true } , 'zh-Hans': { t: '矩阵', reviewed: 'bt' }},
    'label.vizTrueKeys':     { en: { t: 'True Keys' }, fr: { t: 'Touches',  reviewed: true } , 'zh-Hans': { t: '真实键位', reviewed: 'bt' }},
    'label.vizRotation':     { en: { t: 'Rotation' },  fr: { t: 'Rotation', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '旋转', reviewed: 'bt' }},
    'label.tkHint':          { en: { t: 'Hold 2+ notes to see intervals' },
                               fr: { t: 'Tenir 2 notes ou plus pour voir les intervalles', reviewed: true } , 'zh-Hans': { t: '按住 2 个以上音符可查看音程', reviewed: 'bt' }},
    'label.totalSpan':       { en: { t: 'Total span' }, fr: { t: 'Écart total', reviewed: true } , 'zh-Hans': { t: '总跨度', reviewed: 'bt' }},
    'label.tuningLibrary':   { en: { t: 'Tuning Library' }, fr: { t: 'Bibliothèque', reviewed: true } , 'zh-Hans': { t: '调音库', reviewed: 'bt' }},
    // The library filter is a PLAIN select over the strings all / Historical /
    // ... — it is not an AudioParameterChoice, no host ever shows these six
    // strings, and translating them cannot make the page and an automation lane
    // disagree. That is the discriminator; the choice-parameter option strings
    // are exempt below for exactly the opposite reason. The option VALUES are
    // untouched, so filtering still matches the categories the C++ side reports.
    'label.catAllCategories':  { en: { t: 'All Categories' },  fr: { t: 'Toutes catégories', reviewed: true } , 'zh-Hans': { t: '全部类别', reviewed: 'bt' }},
    'label.catHistorical':     { en: { t: 'Historical' },      fr: { t: 'Historiques',   reviewed: true } , 'zh-Hans': { t: '历史音律', reviewed: 'bt' }},
    'label.catJustIntonation': { en: { t: 'Just Intonation' }, fr: { t: 'Intonation juste', reviewed: true } , 'zh-Hans': { t: '纯律', reviewed: 'bt' }},
    'label.catEqualDivisions': { en: { t: 'Equal Divisions' }, fr: { t: 'Divisions égales', reviewed: true } , 'zh-Hans': { t: '等分', reviewed: 'bt' }},
    'label.catNonOctave':      { en: { t: 'Non-Octave' },      fr: { t: 'Non octaviantes', reviewed: true } , 'zh-Hans': { t: '非八度', reviewed: 'bt' }},
    'label.catWorld':          { en: { t: 'World' },           fr: { t: 'Du monde',      reviewed: true } , 'zh-Hans': { t: '世界音律', reviewed: 'bt' }},
    // "A4" is a pitch identifier and stays; only the abbreviation "REF" moves.
    'label.a4Ref':   { en: { t: 'A4 REF' },  fr: { t: 'RÉF. A4',   reviewed: true } , 'zh-Hans': { t: 'A4 基准', reviewed: 'bt' }},
    'label.stretch': { en: { t: 'Stretch' }, fr: { t: 'Étirement', reviewed: true } , 'zh-Hans': { t: '延展', reviewed: 'bt' }},
    // The four file buttons keep their EXTENSIONS, which are file-format
    // identifiers, and translate only the verb.
    'label.loadScl':    { en: { t: 'Load .SCL' },   fr: { t: 'Ouvrir .SCL', reviewed: true } , 'zh-Hans': { t: '载入 .scl', reviewed: 'bt' }},
    'label.loadKbm':    { en: { t: 'Load .KBM' },   fr: { t: 'Ouvrir .KBM', reviewed: true } , 'zh-Hans': { t: '载入 .kbm', reviewed: 'bt' }},
    'label.saveScl':    { en: { t: 'Save .SCL' },   fr: { t: 'Enreg. .SCL', reviewed: true } , 'zh-Hans': { t: '保存 .scl', reviewed: 'bt' }},
    'label.saveKbm':    { en: { t: 'Save .KBM' },   fr: { t: 'Enreg. .KBM', reviewed: true } , 'zh-Hans': { t: '保存 .kbm', reviewed: 'bt' }},
    'label.exportHtml': { en: { t: 'Export HTML' }, fr: { t: 'Exporter HTML', reviewed: true } , 'zh-Hans': { t: '导出 HTML', reviewed: 'bt' }},
    'label.generateScale': { en: { t: 'Generate Scale' }, fr: { t: 'Générer une gamme', reviewed: true } , 'zh-Hans': { t: '生成音阶', reviewed: 'bt' }},
    'label.genEdo':      { en: { t: 'EDO (Equal Division)' }, fr: { t: 'EDO (division égale)', reviewed: true } , 'zh-Hans': { t: '等分八度 (EDO)', reviewed: 'bt' }},
    'label.genHarmonic': { en: { t: 'Harmonic Series' },      fr: { t: 'Série harmonique',     reviewed: true } , 'zh-Hans': { t: '泛音列', reviewed: 'bt' }},
    'label.genRank2':    { en: { t: 'Rank-2 Temperament' },   fr: { t: 'Tempérament de rang 2', reviewed: true } , 'zh-Hans': { t: '二阶音律', reviewed: 'bt' }},
    'label.genDivisions': { en: { t: 'Divisions' },     fr: { t: 'Divisions', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '分割', reviewed: 'bt' }},
    'label.genPeriod':   { en: { t: 'Period (c)' },     fr: { t: 'Période (c)', reviewed: true } , 'zh-Hans': { t: '周期 (C)', reviewed: 'bt' }},
    'label.genStart':    { en: { t: 'Start Harmonic' }, fr: { t: 'Harmonique de départ', reviewed: true } , 'zh-Hans': { t: '起始泛音', reviewed: 'bt' }},
    'label.genEnd':      { en: { t: 'End Harmonic' },   fr: { t: 'Harmonique de fin',    reviewed: true } , 'zh-Hans': { t: '终止泛音', reviewed: 'bt' }},
    'label.genGenerator': { en: { t: 'Generator (c)' }, fr: { t: 'Générateur (c)', reviewed: true } , 'zh-Hans': { t: '生成元 (C)', reviewed: 'bt' }},
    'label.genCount':    { en: { t: 'Notes' },          fr: { t: 'Notes', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '音符', reviewed: 'bt' }},
    'label.generate':    { en: { t: 'Generate' },       fr: { t: 'Générer', reviewed: true } , 'zh-Hans': { t: '生成', reviewed: 'bt' }},

    // ── Accessible names ────────────────────────────────────────────────────
    // alt.snail was a native alt=; aria.doubleClickEdit was the ONE native
    // title= this plugin had, written from JS onto all sixteen effects-knob
    // readouts (`valueDisplay.title = 'Double-click to edit'`). Contract §4
    // DELETES a native title= rather than localizing it, and where the title was
    // an element's only help its text becomes the accessible name. NO NEW PROSE
    // WAS INVENTED: both strings are the plugin's own v4.1.5 wording.
    'alt.snail':            { en: { t: 'Snail' }, fr: { t: 'Escargot', reviewed: true } , 'zh-Hans': { t: '蜗牛', reviewed: 'bt' }},
    'aria.settings':        { en: { t: 'Settings' }, fr: { t: 'Réglages', reviewed: true } , 'zh-Hans': { t: '设置', reviewed: 'bt' }},
    'aria.langSelect':      { en: { t: 'Interface language' }, fr: { t: 'Langue de l’interface', reviewed: true } , 'zh-Hans': { t: '界面语言', reviewed: 'bt' }},
    'aria.helpToggle':      { en: { t: 'Toggle hover help' }, fr: { t: 'Activer ou désactiver les infobulles', reviewed: true } , 'zh-Hans': { t: '开关悬停帮助', reviewed: 'bt' }},
    'aria.doubleClickEdit': { en: { t: 'Double-click to edit' }, fr: { t: 'Double-cliquer pour modifier', reviewed: true } , 'zh-Hans': { t: '双击编辑', reviewed: 'bt' }},
});

// ============================================================================
// I18N_EXEMPT — reasoned exclusions, never silence
// ============================================================================
//
// Every visible string the coverage scan finds must be a [data-i18n] element, a
// setLabel() call, or an entry HERE WITH A REASON. A bare skip list would let a
// missed label hide as a deliberate one.
//
// An entry is [text, reason] or [text, reason, SCOPE]. An exemption is matched
// by TEXT, so an unscoped one silences EVERY node with that string. A scope is
// REQUIRED where the same string is also keyed on this page — the one state in
// which the gate cannot tell a deliberate skip from a forgotten label
// (assertion 14). None of the strings below is keyed on this page; "Default"
// carries a scope anyway because it is the one string a future caption could
// plausibly collide with.
//
// ── NOT LISTED HERE, AND WHY ───────────────────────────────────────────────
//
// Runtime DATA has no fixed literal to exempt, so listing it would be an inert
// entry that reads like a rule. Named instead:
//   - the preset-dropdown CATEGORY headers and preset ITEM names
//     (`header.textContent = category`, `item.textContent = preset`) come from
//     getPresetListWithCategories() on the C++ side. The name IS the JSON
//     filename and the category IS its folder, so both are D-02.
//   - the tuning library item names and the #scale-name-display value come from
//     getEmbeddedTuningList() / getTuningName(). Same rule.
//   - the scale names the generator BUILDS (`19-EDO`, `Harmonics 8-16`,
//     `Rank-2 (696.6c, 12 notes)`) are passed to applyGeneratedScale() and are
//     written into .scl files and the exported HTML. Localizing them would put
//     French inside a Scala file.
//
// LETTER PITCH NOTATION IS DELIBERATELY NOT LOCALIZED, across the whole page:
// the footer keyboard's C/D/E/F/G/A/B and C3/C4, the tuning panel's twelve
// noteNames, and the interval-quality abbreviations m2/M2/…/P8 that sit beside
// them in True Keys. French solfège would be Do/Ré/Mi and 2m/2M/…/8J, and the
// C++ TuningEngine, the .scl and .kbm file formats and the exported HTML all
// speak the letter system. Translating the page alone would desync it from the
// files it reads and writes; translating both is a data-format change, not a
// caption change. Only "TT" survives the readout classifier as prose, so it is
// the only one of the twelve that needs an entry.
// ============================================================================

export const I18N_EXEMPT = [
    ['Ouaricon Bells',
     'the product name in the h1 — a product name is never translated, and this is the display form of the plugin’s registered PRODUCT_NAME in CMakeLists.txt'],
    ['Ouaricon Audio',
     'the company name in the footer — a company name is never translated'],

    // #preset-name-display shows the loaded preset. The name IS the JSON
    // filename (OuariconPresetManager.h), so translating it breaks recall.
    // "Default" is both the authored markup fallback and the `name || 'Default'`
    // fallback in updatePresetDisplay().
    ['Default', 'the preset-name display’s fallback — exempt under D-02, because a preset name IS the JSON filename',
                '#preset-name-display'],

    // ── AudioParameterChoice option strings (D-01 arm 1) ────────────────────
    // Byte-identical to the parameter's own choice list, which the host shows in
    // its automation lane and which some hosts cache. Translating the option
    // text would make the page and the automation lane disagree about the same
    // parameter. The library filter and the generator type ARE localized above,
    // and the difference is exactly this: those two are plain selects no host
    // ever sees.
    ['Click',  'strikeNoiseChar choice-parameter value, byte-identical — host automation contract (D-01 arm 1)'],
    ['Thud',   'strikeNoiseChar choice-parameter value, byte-identical — host automation contract (D-01 arm 1)'],
    ['Ping',   'strikeNoiseChar choice-parameter value, byte-identical — host automation contract (D-01 arm 1)'],
    ['Linear', 'velocityCurve choice-parameter value, byte-identical — host automation contract (D-01 arm 1). Its two siblings Exp/Log are NOT byte-identical to "Exponential"/"Logarithmic" and are keyed above'],
    ['Normal',   'delayMode choice-parameter value, byte-identical — host automation contract (D-01 arm 1)'],
    ['PingPong', 'delayMode choice-parameter value, byte-identical — host automation contract (D-01 arm 1)'],

    // ── material: exempt on TWO arms at once ────────────────────────────────
    // Arm 1: byte-identical to the material AudioParameterChoice options.
    // Arm 3: the receiving element is `.param-value[data-value="material"]`, a
    // READOUT node that holds a percentage for every other slider on the page.
    // Keying one would make the element enter and leave the sweep as the knob
    // turns — the O-Marimba case, here with arm 1 agreeing.
    ['Bronze',    'material choice-parameter value written into a .param-value READOUT node — D-01 arms 1 and 3'],
    ['Brass',     'material choice-parameter value written into a .param-value READOUT node — D-01 arms 1 and 3'],
    ['Steel',     'material choice-parameter value written into a .param-value READOUT node — D-01 arms 1 and 3'],
    ['Aluminum',  'material choice-parameter value written into a .param-value READOUT node — D-01 arms 1 and 3'],
    ['Cast Iron', 'material choice-parameter value written into a .param-value READOUT node — D-01 arms 1 and 3'],

    // ── partialModel (v4.7.1): the material case again, both arms ───────────
    ['Classic', 'partialModel choice-parameter value written into a .param-value READOUT node — D-01 arms 1 and 3'],
    ['Tubular', 'partialModel choice-parameter value written into a .param-value READOUT node — D-01 arms 1 and 3'],
    ['Plate',   'partialModel choice-parameter value written into a .param-value READOUT node — D-01 arms 1 and 3'],
    ['Bowl',    'partialModel choice-parameter value written into a .param-value READOUT node — D-01 arms 1 and 3'],
    ['Glass',   'partialModel choice-parameter value written into a .param-value READOUT node — D-01 arms 1 and 3'],

    // ── Identifiers, not words ──────────────────────────────────────────────
    ['12-TET Standard',
     'a tuning IDENTIFIER, not a caption — it is the name the tuning engine reports for the loaded scale and is matched against Scala file names'],
    ['TT',
     'the tritone’s interval-quality abbreviation in the True Keys view, beside letter pitch names the C++ engine and the .scl/.kbm formats also use — see the note above I18N_EXEMPT. The other eleven (m2, M2, m3, M3, P4, P5, m6, M6, m7, M7, P8) classify as READOUT and need no entry'],
    ['English',  'endonym — a language name is never translated'],
    ['Français', 'endonym — a language name is never translated'],
];

// ── TIP_BINDINGS ────────────────────────────────────────────────────────────
//
// [selector, key, wrapper]. applyI18n() runs document.querySelector(selector),
// then el.closest(wrapper) — falling back to `el` itself when the walk finds
// nothing. That FALLBACK is why tests/ui_tip_render_check.js asserts the wrapper
// walk SEPARATELY and treats a miss as a hard FAIL: a broken wrapper still opens
// a tip, on the wrong-sized cell, and every "the tip appeared with the right
// text inside the viewport" assertion stays green (M2 finding 3, from O-Reed).
//
// "BIND TO THE IDS THE UI ALREADY USES" IS FALSE ON THIS PAGE, ON BOTH HALVES,
// and the two halves fail for different reasons — which is the score on every
// plugin in this stage but one.
//
//   SELECTOR half. 37 of the 65 anchors carry NO id at all: the instrument
//   tab's sliders and its two choice groups are addressed as
//   `[data-param="<id>"]`, the same attribute the page's own binding loop uses
//   (index.html:2097). The other 28 do have ids — the 16 FX knobs are
//   `#<paramId>Knob` from makeFxKnob(), the four bypass buttons are
//   `#<fx>BypassBtn`, and the toggles and chrome are hand-authored ids.
//
//   TARGET half. 55 of the 65 need the closest() walk. `.slider` is a 6px-tall
//   track and `#<id>Knob` is a 44px SVG box; what the user aims at is the
//   `.param-control` column (caption + control + readout) or the
//   `.knob-container` (knob + caption + readout). A tip bound to the bare track
//   is a tip nobody can hold open.
//
// THE CHROME BINDS BARE, and it has to. `.settings-cluster` contains BOTH
// #gear-btn and #settings-popover, so a wrapper walk from #lang-select would
// reach the cluster and hovering the selector would open the GEAR's tip
// (O-Comp's carried trap). #gear-btn is its own anchor; #lang-select walks only
// as far as the `.settings-row` <label>, which does not contain the gear.
//
// TWO ANCHORS ARE IN THE LAZILY-IMPORTED TUNING PANEL, and the cost is stated
// rather than hidden. `#ref-pitch-knob` and `#octave-stretch` are built by
// js/tuning-panel.js, which index.html imports at :3051 inside an async IIFE —
// so they are ABSENT from the DOM when initI18n() sweeps, and applyI18n()
// console.warns "tip target not found" for each on that first pass.
//
//   They still bind, and this is where O-Bells diverges from O-Reed, whose
//   referencePitch was reported page-unreachable in batch M2 for exactly this
//   shape. This page ALREADY carries window.__reapplyI18n() (index.html:1992)
//   and the panel's own init calls it after mounting (index.html:3066), so the
//   second sweep resolves both selectors and writes both attribute pairs. The
//   warning is the whole cost, and it is a console.warn: boot-all-uis filters
//   on m.type() === 'error' (scripts/boot-all-uis.js:141) and never sees it.
//   tests/ui_tip_render_check.js asserts the warning set is EXACTLY these two
//   selectors rather than relaxing the assertion, so a third one appearing is
//   still a failure.
//
// TWO PARAMETERS GET NO BINDING, AND NO BODY. `tuning_pitchBendRange` and
// `tuning_temperamentPreset` are host-reachable and page-unreachable:
//   - zero occurrences of either parameter ID anywhere in the served root;
//   - `tuning_pitchBendRange` has a WebSliderRelay (PluginEditor.cpp:107) that
//     nothing on the page ever asks for, and no native function at all;
//   - `tuning_temperamentPreset` has BOTH halves of a native-function bridge
//     (PluginEditor.cpp:517 setTemperamentPreset, :533 getTemperamentPreset)
//     and neither name appears in index.html or js/tuning-panel.js. A dead
//     bridge, not a missing file.
// Both are automatable and both reach the TuningEngine through
// parameterChanged() (PluginProcessor.cpp:1634, :1638). No control was added to
// satisfy the count — that is a feature change with a geometry cost.
//
// The four preset-bar controls get no tips either. They took accessible names
// from their deleted title= attributes in Stage K and are self-describing;
// M1 decision item 2 put them out of scope for this stage.
export const TIP_BINDINGS = [
    // ── Instrument tab: Synthesis ───────────────────────────────────────────
    ['.slider[data-param="damping"]',            'tip.damping',            '.param-control'],
    ['.slider[data-param="overtoneBrightness"]', 'tip.overtoneBrightness', '.param-control'],
    ['.slider[data-param="acousticBrightness"]', 'tip.acousticBrightness', '.param-control'],
    ['.slider[data-param="material"]',           'tip.material',           '.param-control'],
    ['.slider[data-param="inharmonicity"]',      'tip.inharmonicity',      '.param-control'],
    ['.slider[data-param="airAbsorption"]',      'tip.airAbsorption',      '.param-control'],
    ['.slider[data-param="airAbsorptionTime"]',  'tip.airAbsorptionTime',  '.param-control'],
    ['.slider[data-param="bloomSpeed"]',         'tip.bloomSpeed',         '.param-control'],
    ['.slider[data-param="bloomAmount"]',        'tip.bloomAmount',        '.param-control'],
    ['.slider[data-param="shimmer"]',            'tip.shimmer',            '.param-control'],
    // Bound BARE: the toggle is a chip inside a .param-control that holds
    // nothing else, so the walk would widen the anchor over empty space.
    ['#bloom-fine-toggle',                       'tip.bloomFineEnabled',   null],
    ['.slider[data-param="bloomSpeedLow"]',      'tip.bloomSpeedLow',      '.param-control'],
    ['.slider[data-param="bloomSpeedMid"]',      'tip.bloomSpeedMid',      '.param-control'],
    ['.slider[data-param="bloomSpeedHigh"]',     'tip.bloomSpeedHigh',     '.param-control'],
    ['.slider[data-param="bloomAmountLow"]',     'tip.bloomAmountLow',     '.param-control'],
    ['.slider[data-param="bloomAmountMid"]',     'tip.bloomAmountMid',     '.param-control'],
    ['.slider[data-param="bloomAmountHigh"]',    'tip.bloomAmountHigh',    '.param-control'],

    // ── Instrument tab: Partials (v4.7.1) ───────────────────────────────────
    ['.slider[data-param="partialModel"]',       'tip.partialModel',       '.param-control'],
    ['.slider[data-param="humLevel"]',           'tip.humLevel',           '.param-control'],
    ['.slider[data-param="primeLevel"]',         'tip.primeLevel',         '.param-control'],
    ['.slider[data-param="humFollow"]',          'tip.humFollow',          '.param-control'],
    // ── Instrument tab: Ensemble ────────────────────────────────────────────
    ['.slider[data-param="unisonCount"]',        'tip.unisonCount',        '.param-control'],
    ['.slider[data-param="unisonDetune"]',       'tip.unisonDetune',       '.param-control'],
    ['.slider[data-param="octaveBlendSub"]',     'tip.octaveBlendSub',     '.param-control'],
    ['.slider[data-param="octaveBlendOct"]',     'tip.octaveBlendOct',     '.param-control'],
    ['.slider[data-param="stereoSpread"]',       'tip.stereoSpread',       '.param-control'],

    // ── Instrument tab: Onsets ──────────────────────────────────────────────
    ['.slider[data-param="strikePosition"]',     'tip.strikePosition',     '.param-control'],
    ['.slider[data-param="malletHardness"]',     'tip.malletHardness',     '.param-control'],
    ['.slider[data-param="attackLevel"]',        'tip.attackLevel',        '.param-control'],
    // The two choice groups are .choice-group, not .slider — same wrapper.
    ['.choice-group[data-param="strikeNoiseChar"]', 'tip.strikeNoiseChar', '.param-control'],
    ['.choice-group[data-param="velocityCurve"]',   'tip.velocityCurve',   '.param-control'],

    // ── Instrument tab: Advanced ────────────────────────────────────────────
    ['.slider[data-param="partialTuning"]',      'tip.partialTuning',      '.param-control'],
    ['.slider[data-param="pitchEnvelope"]',      'tip.pitchEnvelope',      '.param-control'],
    ['.slider[data-param="pitchEnvTime"]',       'tip.pitchEnvTime',       '.param-control'],
    ['.slider[data-param="nonlinearEffects"]',   'tip.nonlinearEffects',   '.param-control'],

    // ── Instrument tab: Multi-Stage Envelope ────────────────────────────────
    ['.slider[data-param="strikeTime"]',         'tip.strikeTime',         '.param-control'],
    ['.slider[data-param="brilliance"]',         'tip.brilliance',         '.param-control'],
    ['.slider[data-param="bodyTime"]',           'tip.bodyTime',           '.param-control'],
    ['.slider[data-param="humSustain"]',         'tip.humSustain',         '.param-control'],

    // ── Instrument tab: Filter / Performance / Output ───────────────────────
    ['#lp-filter-toggle',                        'tip.lpFilterEnabled',    null],
    ['.slider[data-param="lpFilterCutoff"]',     'tip.lpFilterCutoff',     '.param-control'],
    ['#hi-fi-toggle',                            'tip.highFidelity',       null],
    ['.slider[data-param="humanize"]',           'tip.humanize',           '.param-control'],
    // The footer gain is NOT in a .param-control — it is the .footer-gain
    // flex row beside the keyboard. A .param-control walk would find the
    // nearest one two sections up the tree.
    ['.slider[data-param="outputGain"]',         'tip.outputGain',         '.footer-gain'],

    // ── Tuning tab (lazily mounted; see the note above) ─────────────────────
    ['#ref-pitch-knob',   'tip.tuning_masterTune',    '.tuning-ref-section'],
    ['#octave-stretch',   'tip.tuning_octaveStretch', '.octave-stretch-row'],

    // ── Effects tab ─────────────────────────────────────────────────────────
    // The bypass buttons bind BARE. .fx-header holds the section title AND the
    // button, so a walk there would put the bypass tip over the title too.
    ['#chorusBypassBtn',  'tip.chorusBypass',   null],
    ['#chorusRateKnob',   'tip.chorusRate',     '.knob-container'],
    ['#chorusDepthKnob',  'tip.chorusDepth',    '.knob-container'],
    ['#chorusMixKnob',    'tip.chorusMix',      '.knob-container'],

    ['#delayBypassBtn',   'tip.delayBypass',    null],
    ['#delayTimeKnob',    'tip.delayTime',      '.knob-container'],
    ['#delayFeedbackKnob','tip.delayFeedback',  '.knob-container'],
    // The delay mode dropdown is the one FX control that is not a knob; its
    // caption and <select> sit in a .fx-dropdown-container built at
    // index.html:2942.
    ['#delayModeSelect',  'tip.delayMode',      '.fx-dropdown-container'],
    ['#delayMixKnob',     'tip.delayMix',       '.knob-container'],

    ['#eqBypassBtn',      'tip.eqBypass',       null],
    ['#eqLowGainKnob',    'tip.eqLowGain',      '.knob-container'],
    ['#eqMidGainKnob',    'tip.eqMidGain',      '.knob-container'],
    ['#eqMidFreqKnob',    'tip.eqMidFreq',      '.knob-container'],
    ['#eqHighGainKnob',   'tip.eqHighGain',     '.knob-container'],

    ['#reverbBypassBtn',  'tip.reverbBypass',   null],
    ['#reverbSizeKnob',   'tip.reverbSize',     '.knob-container'],
    ['#reverbDampKnob',   'tip.reverbDamp',     '.knob-container'],
    ['#reverbPredelayKnob', 'tip.reverbPredelay', '.knob-container'],
    ['#reverbModKnob',    'tip.reverbMod',      '.knob-container'],
    ['#reverbShimmerKnob','tip.reverbShimmer',  '.knob-container'],
    ['#reverbMixKnob',    'tip.reverbMix',      '.knob-container'],

    // ── Chrome ──────────────────────────────────────────────────────────────
    ['#gear-btn',    'tip.gearBtn',    null],
    ['#lang-select', 'tip.langSelect', '.settings-row'],
    ['#tips-toggle', 'tip.tipsToggle'],
];

export function tr(key, lang, vars) {
    const entry = I18N[key];
    if (!entry) { console.warn(`i18n: missing key ${key}`); return { t: key, b: '' }; }
    const s = entry[lang] || entry.en;

    // A var VALUE that is itself an I18N key resolves to that key's localized
    // title; anything else is used literally. This plugin needs neither arm
    // today, but the canon is one shape across all 43 plugins and this function
    // is not trimmed per plugin.
    const resolve = (v) => {
        const nested = I18N[v];
        return nested ? String((nested[lang] || nested.en).t) : String(v);
    };

    const sub = (v) => vars
        ? String(v).replace(/\{(\w+)\}/g, (m, n) => (n in vars ? resolve(vars[n]) : m))
        : String(v);

    return { t: sub(s.t), b: sub(s.b) };
}
