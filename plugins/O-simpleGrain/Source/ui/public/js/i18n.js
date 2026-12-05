/*
   This file is part of O-simpleGrain, an Ouaricon Audio plugin.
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
   along with this program.  If not, see https://www.gnu.org/licenses/ .
*/
// ============================================================================
// i18n.js — O-simpleGrain interface copy, English, French and Simplified
// Chinese (v1.5.0)
//
// ── v1.5.0: SIMPLIFIED CHINESE (wave 4g, 2026-09-07) ──────────────────────
// 153 rows. Every zh row is machine-drafted and then read back through an
// independent blind reverse pass by a different model that never saw the
// English; the disclosed quality level is carried per entry in reviewed:.
// No native Simplified Chinese reader has seen it, so 'native' stays open and
// blocks nothing.
//
// THE LANGUAGE BODY NO LONGER ENUMERATES WHAT IS ON OFFER. lang-select's body
// named a fixed pair, which was true for exactly as long as the selector held
// two entries and became false the moment this version added a third. The
// selector lists them in their own endonyms — the one place the list cannot go
// stale — so the clause is deleted rather than extended, in en and in fr both.
// The exception list STAYS and its numeric claim was re-verified at this
// version: index.html carries 3 select elements, and subtracting the language
// selector itself leaves 2. That half is the one a reader cannot discover by
// looking. The superseded phrasings are in the CHANGELOG and deliberately not
// repeated here, so a repo grep for either stays at zero.
//
// THREE ENTRIES CARRY A termNote — a reasoned, entry-scoped glossary
// exemption, never a silent fork. Scatter is qualified as the TIMING one
// because the three Spray knobs beside it already carry the bare glossary root
// as their tail morpheme and the bare root is also the group heading above
// them; the Granular Fire lesson names the flame in its own crackling-fire
// recording rather than the verb the root reads; and the Load button's root is
// a dangling modifier that needs the head noun this page loads. The Grains
// readout key is qualified as a COUNT for the same collision reason and
// trimmed to three characters because the four-character form measured wider
// than the English key and pushed the strip beside it.
//
// ── v1.4.2: ENGLISH / TEST-DATA DEFECTS (Stage O, 2026-08-31) ─────────────
// Stage N read the French against the code and found these; Stage O fixes them.
//  * item 54 — aria.helpToggle en "Toggle tooltips" -> "Toggle hover help": the
//    switch's own tip title is "Hover help" and the French already used the
//    then-settled suite term (one name per control; fr unchanged,
//    reviewed: true kept). That term became "Infobulles" at v1.4.3 — see the
//    CHANGELOG, which is where the superseded wording is recorded.
//  * item 57 — label.captionPitchedBuzz was the caption that wrapped, not
//    captionAsyncCloud. MEASURED NOWRAP on the live #tourCaption at 900x760:
//    fr 997.22 px natural in the 846 px box (the 838.58 the Stage N report
//    carried was the wrapped Range box — the widest LINE, correction 43), en
//    693.00. Wrapped, the header grew 80.38 -> 93.56 and the .workspace rack
//    moved y 109.38 -> 122.56 (13.19 px, one caption line) in French only; no
//    gate drove that state, so check-ui-labels reported 0 moved. The state is
//    now in tests/i18n-states.json (with it, the OLD caption fails assertion 7
//    with 159 moved — the proof the state is driven). Reworded shorter, same
//    claim, both languages: fr "grains minuscules, déclenchés vite et en
//    phase. Leur cadence devient une hauteur audible (un peigne) : le
//    granulaire peut faire du timbre, pas que de la texture" — the tip BODY
//    (lessonPitchedBuzz) keeps the full wording, a tip has no line budget.
//    Widths after: see CHANGELOG 1.4.2. fr reviewed: false (meaning reworded).
//  * item 58 — the focus latch lives in js/app.js setupTooltips, not here.
//
// ── v1.4.1: FRENCH QA PASS (Stage N, 2026-08-31) ──────────────────────────
// Every fr entry read against its en and against scripts/i18n-fr-glossary.js.
// Changed: 59 entries of 115 (13 terminology, 36 typography, 0 grammar/
// agreement, 10 meaning). sameAsEn: kept 7, translated 0. termNote exemptions:
// 0. Lint 92 findings -> 0 (--strict exit 0): 50 T1, 18 T4, 17 T5, 2 T7,
// 4 G1, 1 F1. Left as drafted: the rest. reviewed: false throughout — no
// native speaker yet.
//
// The decisions the next reader needs:
//
//  * SCATTER IS "Dispersion", NOT "Étalement". The glossary keys scatter to
//    dispersion and spread to étalement, and this page had them the other way
//    round. MEASURED at the shipping frame on the real .knob-label node:
//    Dispersion 60.91 px against the shipped Étalement 61.64 px and the English
//    SCATTER 45.38 px — the root term is 0.73 px NARROWER than what shipped, so
//    the group's reserved second line is untouched. The tip title lost its
//    "temporel" qualifier with it: the English title is the bare caption
//    "Scatter" and the body already opens on the timing.
//    Consequences, all measured: the group heading "Spray & Scatter" can no
//    longer be "Dispersion & étalement" (all four controls in it are a
//    dispersion now) and is "Dispersions", 91.42 px in a 270 px h2; the
//    spectrum hint reads "à dispersion 0" (260.58 px, two lines in a 261 px
//    viz-cell exactly as the English and the previous French were).
//
//  * THE ASYNC LESSON CAPTION HAD 1.34 px OF SLACK AND THE APOSTROPHES TOOK IT.
//    label.captionAsyncCloud is a ONE-LINE string in an 846 px .tour-caption
//    whose second line is not reserved, so a wrap moves the whole rack down by
//    one 13.19 px line — check-ui-labels assertion 7 reports it as 159 non-label
//    elements moved. Shipped French: 840.72 px natural (5.28 px of slack). The
//    typographic apostrophe alone took it to 844.66 (1.34 px). Adding "une forte
//    dispersion" for "un fort étalement" took it to 857.50 and it wrapped.
//    The caption now reads "une forte dispersion déclenche les grains au hasard"
//    — 805.08 px, 40.92 px of slack, and the same claim the English makes
//    ("high Scatter randomises grain timing"). The tooltip BODY keeps the longer
//    "rend aléatoire le déclenchement des grains": a tip has no line budget.
//    (pattern: correction 39 — a narrower string can still cost a line, so
//    measure the NATURAL width with nowrap, never the wrapped Range box.)
//
//  * A FRENCH BODY MUST NAME THE FRENCH FACE. Ten bodies named controls by their
//    ENGLISH captions — Scan, Freeze, Pitch Spray, Scatter, Overlap, Taper —
//    none of which appears anywhere on the French page, because all six captions
//    localize (Balayage, Gel, Dispersion hauteur, Dispersion, Recouvrement,
//    Fondu). They now name the French face. The INVERSE rule still holds and is
//    unchanged: Rectangular / Hann / Gauss / Tukey stay English in both
//    languages because they are AudioParameterChoice option strings the user
//    reads on the combo (I18N_EXEMPT by design, brief correction 34).
//
//  * ONE FRENCH NAME PER CONTROL. Three controls had two: pitchSpray and
//    positionSpray carried "Dispersion de hauteur" / "de position" as tip titles
//    over "Dispersion hauteur" / "position" captions, where the English uses one
//    string for both; and the Rect Click tour button read "Clic rect." under a
//    "Clic rectangulaire" tip. The glossary accepts both members of each pair,
//    so this is a page-consistency choice, not a lint fix. The tour grid is a
//    fixed 4 × 2 of 110.5 px cells and "Clic rectangulaire" measures 76.8 px in
//    a 109 px content box, so the abbreviation was not buying width — and the
//    full form makes the accessible name equal the visible one (WCAG 2.5.3).
//    aria.helpToggle moved from "les infobulles" to the term the suite had
//    settled on at the time, which was also this page's own tip title for the
//    same switch. NOTE FOR THE RECORD: v1.4.3 reversed that settlement and the
//    suite root is "les infobulles" again — this page's original wording, which
//    the Stage N pass had replaced. See the CHANGELOG. (The ENGLISH still says
//    "Toggle tooltips" over a "Hover help" tip title — reported, not fixed:
//    Stage N does not touch en.)
//
//  * "tenue" -> "soutenue" in the Frozen Pad caption and body. Not the ADSR
//    Sustain sense the lint's forbidden list is aimed at (that one is
//    "Maintien", and this page uses it correctly for ampSustain) — here it was
//    the participle in "une nappe tenue". The synonym removes the collision
//    without spending a termNote on it.
//
//  * THE ON-SCREEN KEYBOARD HINT LOST ITS HAIR SPACES. The English writes the
//    key letters glued with U+200A hair spaces; the French draft had replaced
//    every one with a plain space, 35.7 px wider in French only (392.00 vs
//    356.28 px). Restored, and the sentence converged on the
//    O-simple* family's settled "le clavier de l'ordinateur".
//
//  * sameAsEn: 7 captions keep it — Fragments, Grains, CPU, Source, Grain,
//    Position, ADSR. Every one is the French word too. Two tooltip TITLES also
//    equal their English over a translated body (position, lessonFragments) and
//    correctly carry NO flag: the flag is entry-scoped and would disarm
//    check-i18n assertion 4 for the whole entry (brief correction 26).
//
// UI ROOT IS Source/ui/public. There is no second UI root in this plugin and no
// Resources/ui staging directory. This file is a SOURCES entry in
// juce_add_binary_data(O-simpleGrain_UIResources) and is served by
// PluginEditor::getResource at /js/i18n.js. Embedded but not served, or served
// but not embedded, is a 404 that presents as a blank page — the import in
// app.js fails to resolve and module evaluation never starts. check-i18n
// assertion 8 checks both halves.
//
// NOTE the NAMESPACE: this plugin has TWO juce_add_binary_data targets, and the
// UI one uses NAMESPACE UIBinaryData / HEADER_NAME UIBinaryData.h so it cannot
// collide with the O-simpleGrain_Samples target that owns BinaryData:: for the
// four embedded .wav sources. The symbol this file becomes is therefore
// UIBinaryData::i18n_js, not BinaryData::i18n_js.
//
// An ES module that EXPORTS ONLY. It must never self-execute: a bare top-level
// statement here throws out of module evaluation and takes every later
// initializer on the page with it (pattern_module_toplevel_init_tdz).
// scripts/check-i18n.js assertion 7 enforces it.
//
// FILENAME: no hyphen. juce_add_binary_data STRIPS hyphens rather than
// converting them to underscores, so a second file named i18n-fr.js would have
// to be reached as the symbol i18nfr_js (critical_binary_data_strips_hyphens).
// One combined file for both languages sidesteps the question entirely.
//
// COPY IS textContent ON EVERY PATH — never innerHTML. v1.2.1's tooltip
// renderer built its tip with tip.innerHTML = ...; v1.3.0 builds it with
// createElement + textContent, because the tip text is now table-sourced and
// localized rather than a fixed literal. check-i18n assertion 9 rejects any
// innerHTML reference here and any string literal containing an opening angle
// bracket.
//
// THE ENGLISH WAS MOVED, NOT REWRITTEN. Every en entry below was extracted
// mechanically from v1.2.1's TIPS and LESSONS tables in js/app.js, from the
// toast / source-status literals in the same file, and from index.html, then
// compared back to the source with entities decoded — never re-typed. HTML
// entities are decoded to the characters they named (&#183; to ·, &#8594; to →,
// &nbsp; to a \u00a0 escape and &#8202; to a \u200a escape, NOT to plain
// spaces) because setAttribute and textContent do not decode entities.
//
// ONE DELIBERATE ENGLISH CHANGE, recorded in the CHANGELOG: the tip bodies have
// lost their strong/em/code emphasis tags. The WORDS are unchanged. Assertion 9
// forbids an angle bracket in a string literal here, and it is right to: the
// renderer now writes textContent, so a tag would render as literal characters
// rather than as emphasis.
//
// KEYS ARE THE PARAMETER ID where the anchor is a parameter cell, and a
// label.* / aria.* / toast.* / ui.* slug otherwise. The parameter cells are
// addressed by the data-param attribute MOVED IN v1.3.0 from the inner .knob
// div (where nothing read it) up to the cell; through v1.2.1 the cells carried
// the tip KEY in their own data-tip attribute, and a .knob-cell selector would
// have matched the FIRST of fifteen — the failure canon section 1 names and the
// one O-Octagon's .vunit-group tip hit for real in Stage C.
//
// LABELS NEVER REUSE A TOOLTIP KEY for a caption. trLabel() falls back to I18N
// and a few of this page's captions do happen to equal their tip title today
// ("Scatter", "Position") — but most do not ("Size" vs "Grain Size", "Level" vs
// "Output Level", "Shape" vs "Window Shape"), and a rule that holds for two of
// twenty-two is a rule nobody can apply. A caption and a tip title also diverge
// the moment either is edited, which would make a tooltip copy edit a silent
// geometry change to a control. The ONE place the fallback is used on purpose
// is data-i18n-aria on the knobs, combos, toggles and the Load button: an
// accessible name IS the control's name, so it reads the tooltip title by
// design.
//
// THE TWO DROP-DOWN MENUS STAY ENGLISH. combo-sourceSample and
// combo-windowShape are filled at runtime from the C++ AudioParameterChoice
// strings ("Fire"/"Voice"/"Water"/"Piano", "Rectangular"/…/"Hann"). Those are
// the host automation contract and stay English under D-01; translating the
// page without translating the automation lane would make the page and the host
// disagree about what the plugin is set to. They are not authored in the markup
// and so are not in this table at all. v2.0.0 adds three more menus under the
// same rule — combo-grainMode (Cloud / Pulsar), combo-pulsaretSource (Sine /
// Sample) and combo-pulseMask (Off, 2…8) — and lang-select's body now names
// all five parameter menus.
//
// ALL FRENCH IS MACHINE-DRAFTED AND FLAGGED reviewed: false. No native speaker
// has read it. node scripts/check-i18n.js prints the worklist.
// ============================================================================

export const LANGUAGES = ['en', 'fr', 'zh-Hans'];

export const I18N = Object.freeze({

    // ── The settings popover (v1.3.0)
    // The gear is new. The page already had a hover-help toggle — a "?" chip in the
    // preset bar, backed by localStorage — and it MOVED in here rather than sitting
    // beside a gear: a plugin should not grow a second settings surface. ────
    'gear-btn': {
        en: { t: "Settings",
              b: "Choose the language of the interface, and whether the hover help appears at all. The language is remembered with the session; the hover-help switch is remembered on this computer." },
        fr: { t: "Réglages",
              b: "Choisir la langue de l’interface et l’affichage des infobulles. La langue est conservée avec la session\u00a0; l’état des infobulles est conservé sur cet ordinateur.",
              reviewed: true },
        'zh-Hans': { t: "设置",
                     b: "选择界面语言，以及是否显示这些悬停帮助。语言随会话一起保存；悬停帮助开关保存在本机上。",
                     reviewed: 'bt' },
    },
    'lang-select': {
        en: { t: "Language",
              b: "The language of the labels on this page and of this hover help. Value readouts, the Source, Shape, Mode, Pulsaret and Mask menus, and the names of your presets and samples stay as they are." },
        fr: { t: "Langue",
              b: "La langue des libellés de cette page et de ces infobulles. Les valeurs affichées, les menus Source, Forme, Mode, Pulsaret et Masque ainsi que les noms de vos préréglages et échantillons restent tels quels.",
              reviewed: false },
        'zh-Hans': { t: "语言",
                     b: "本页标签与这些悬停帮助所用的语言。数值读数、源、形状、模式、脉冲子和屏蔽这几个菜单，以及您的预设和样本名称保持原样。",
                     reviewed: 'mt' },
    },
    'help-toggle': {
        en: { t: "Hover help",
              b: "Turns these hover explanations off or back on. The switch is remembered on this computer rather than in the session, so it follows you from one project to the next." },
        fr: { t: "Infobulles",
              b: "Active ou désactive ces infobulles. Le réglage est conservé sur cet ordinateur et non dans la session\u00a0: il vous suit d’un projet à l’autre.",
              reviewed: true },
        'zh-Hans': { t: "悬停帮助",
                     b: "关闭或重新开启这些悬停说明。该开关保存在本机上而非会话中，因此会随您从一个项目带到下一个项目。",
                     reviewed: 'bt' },
    },

    // ── Source ──────────────────────────────────────────────────────────────
    sourceSample: {
        en: { t: "Source Sample",
              b: "The short sound the synth chops into grains. Granular synthesis never makes tone from scratch — it sprinkles tiny slices of this recording. Pick fire, voice, water, or piano; or drop your own below." },
        fr: { t: "Échantillon source",
              b: "Le son court que le synthé découpe en grains. La synthèse granulaire ne fabrique jamais un timbre de zéro — elle saupoudre de minuscules tranches de cet enregistrement. Choisissez feu, voix, eau ou piano\u00a0; ou déposez le vôtre ci-dessous.",
              reviewed: true },
        'zh-Hans': { t: "源样本",
                     b: "合成器切成颗粒的那段短声音。颗粒合成从不凭空造出音色，它只是把这段录音的微小切片撒出来。选择 Fire、Voice、Water 或 Piano；也可以在下方拖入您自己的素材。",
                     reviewed: 'bt' },
    },
    loadSource: {
        en: { t: "Load your own",
              b: "Open a file picker to granulate any short .wav / .aif (capped at 10\u00a0s). The same grain controls then operate on your sound — the engine doesn't care what the source is." },
        fr: { t: "Charger le vôtre",
              b: "Ouvre un sélecteur de fichier pour granuler n’importe quel .wav / .aif court (limité à 10\u00a0s). Les mêmes commandes de grain agissent alors sur votre son — le moteur se moque de la source.",
              reviewed: true },
        'zh-Hans': { t: "载入自己的素材",
                     b: "打开文件选择器，对任意一段简短的 .wav / .aif 做颗粒化（上限 10 秒）。之后同一组颗粒控件就作用在您的声音上，引擎并不在意源是什么。",
                     termNote: "the glossary root for this English is a dangling modifier with no head noun; the head noun the page needs is the loaded material",
                     reviewed: 'bt' },
    },
    dropZone: {
        en: { t: "Drop a source",
              b: "Drag a .wav / .aif here to granulate your own sound. Files over 10\u00a0s are trimmed (you'll see a notice). Try a spoken word or a field recording — granular makes textures out of anything." },
        fr: { t: "Déposer une source",
              b: "Glissez un .wav / .aif ici pour granuler votre propre son. Les fichiers de plus de 10\u00a0s sont rognés (un avis s’affiche). Essayez un mot parlé ou un enregistrement de terrain — le granulaire fait des textures avec tout.",
              reviewed: true },
        'zh-Hans': { t: "拖入一个源",
                     b: "把 .wav / .aif 拖到这里，对您自己的声音做颗粒化。超过 10 秒的文件会被截断（会有提示）。试试一个口语词或一段实地录音，颗粒合成能把任何东西变成纹理。",
                     reviewed: 'bt' },
    },

    // ── Grain ───────────────────────────────────────────────────────────────
    grainSize: {
        en: { t: "Grain Size",
              b: "How long each slice is, 2–500\u00a0ms. This is the buzz\u00a0↔\u00a0fragments axis: very short grains (a few\u00a0ms) lose the source and turn to tone; long grains (>60\u00a0ms) keep recognisable chunks. With Density it sets how deeply grains overlap (overlap = size\u00a0×\u00a0density)." },
        fr: { t: "Taille de grain",
              b: "Durée de chaque tranche, 2–500\u00a0ms. C’est l’axe bourdonnement\u00a0↔\u00a0fragments\u00a0: les grains très courts (quelques\u00a0ms) perdent la source et deviennent un timbre\u00a0; les grains longs (>60\u00a0ms) gardent des morceaux reconnaissables. Avec la densité, cela fixe la profondeur du recouvrement des grains (recouvrement = taille\u00a0×\u00a0densité).",
              reviewed: true },
        'zh-Hans': { t: "颗粒尺寸",
                     b: "每个切片的时长，2–500 ms。这是嗡鸣 ↔ 碎片这条轴：极短的颗粒（几毫秒）会失去源而变成音色；长颗粒（超过 60 ms）保留可辨认的片段。它和密度一起决定颗粒重叠的深度（重叠 = 尺寸 × 密度）。",
                     reviewed: 'bt' },
    },
    density: {
        en: { t: "Density",
              b: "Grains fired per second, 1–200. Sparse = you hear separated grains; dense = they fuse into a continuous cloud. Overlap-add only sounds smooth when many grains overlap, so Density and Size work together (watch the Overlap readout)." },
        fr: { t: "Densité",
              b: "Grains déclenchés par seconde, 1–200. Clairsemé = vous entendez des grains séparés\u00a0; dense = ils fusionnent en un nuage continu. La sommation par recouvrement ne sonne lisse que si beaucoup de grains se recouvrent\u00a0: densité et taille travaillent ensemble (surveillez l’affichage Recouvrement).",
              reviewed: true },
        'zh-Hans': { t: "密度",
                     b: "每秒触发的颗粒数，1–200。稀疏时您听到彼此分开的颗粒；密集时它们融成连续的云团。只有当大量颗粒相互重叠时，重叠相加才会听起来平滑，所以密度和尺寸要一起调（留意重叠读数）。",
                     reviewed: 'bt' },
    },
    position: {
        en: { t: "Position",
              b: "Where in the source the read head rests, 0–100\u00a0%. It's the point grains are sliced from — sweep it to scrub through the recording. Pairs with Scan (which moves the head) and Freeze (which pins it)." },
        fr: { t: "Position",
              b: "L’endroit de la source où repose la tête de lecture, 0–100\u00a0%. C’est le point où les grains sont découpés — balayez-le pour parcourir l’enregistrement. Va de pair avec Balayage (qui déplace la tête) et Gel (qui la fige).",
              reviewed: true },
        'zh-Hans': { t: "位置",
                     b: "读取头停在源中的哪个位置，0–100%。颗粒就是从这一点切下来的，扫过它可以在录音里搜索。它与扫描（移动读取头）和冻结（钉住读取头）配合使用。",
                     reviewed: 'bt' },
    },
    scan: {
        en: { t: "Scan / Time-Stretch",
              b: "How fast the read head travels, −200…+200\u00a0%. 0\u00a0% holds on one instant; below 100\u00a0% stretches the source in time without changing pitch; negative scans backwards. This is granular time-stretch." },
        fr: { t: "Balayage / étirement temporel",
              b: "Vitesse de déplacement de la tête de lecture, −200…+200\u00a0%. À 0\u00a0% elle reste sur un instant\u00a0; sous 100\u00a0% la source est étirée dans le temps sans changer de hauteur\u00a0; en négatif le balayage se fait à l’envers. C’est l’étirement temporel granulaire.",
              reviewed: true },
        'zh-Hans': { t: "扫描 / 时间延展",
                     b: "读取头行进的速度，−200…+200%。0% 时它停在一个瞬间；低于 100% 会在不改变音高的前提下把源在时间上拉长；负值则倒着扫描。这就是颗粒式的时间延展。",
                     reviewed: 'bt' },
    },
    freeze: {
        en: { t: "Freeze",
              b: "Pins the read head on the current instant and sustains it forever — the grain stream keeps flowing but never advances through the source. Add Pitch Spray for a shimmering frozen pad. The pin crossfades in, so no click." },
        fr: { t: "Gel",
              b: "Fige la tête de lecture sur l’instant courant et le tient indéfiniment — le flux de grains continue mais n’avance plus dans la source. Ajoutez de la Dispersion hauteur pour une nappe gelée scintillante. Le gel s’enclenche en fondu, donc sans clic.",
              reviewed: true },
        'zh-Hans': { t: "冻结",
                     b: "把读取头钉在当前瞬间并无限延续下去，颗粒流继续涌出，却不再在源中前进。加上音高散布可得到闪烁的冻结铺垫。钉住的过程是淡入的，所以不会有咔哒声。",
                     reviewed: 'bt' },
    },

    // ── Window ──────────────────────────────────────────────────────────────
    windowShape: {
        en: { t: "Window Shape",
              b: "The fade envelope on each grain. Hann/Gauss fade in and out smoothly so overlapping grains crossfade cleanly. Rectangular is flat with only a 1\u00a0ms guard at each edge — hard-edged and buzzy, the rough end of the lesson. Tukey sits in between: a flat top with a Hann-shaped fade whose length is set by Taper." },
        fr: { t: "Forme de fenêtre",
              b: "L’enveloppe de fondu appliquée à chaque grain. Hann/Gauss entrent et sortent en douceur, si bien que les grains superposés se fondent proprement. Rectangular est plate avec seulement 1\u00a0ms de garde à chaque bord — dure et bourdonnante, l’extrémité rugueuse de la leçon. Tukey se situe entre les deux\u00a0: un sommet plat avec un fondu en forme de Hann dont la longueur est réglée par Fondu.",
              reviewed: true },
        'zh-Hans': { t: "窗口形状",
                     b: "施加在每个颗粒上的淡化包络。Hann/Gauss 平滑地淡入淡出，让重叠的颗粒干净地交叉淡化。Rectangular 是平顶的，两端各只有 1 ms 的保护，边缘生硬、带嗡鸣，是这堂课粗糙的一端。Tukey 介于两者之间：平坦的顶部加上 Hann 形状的淡化，长度由渐变决定。",
                     reviewed: 'bt' },
    },
    windowTaper: {
        en: { t: "Taper",
              b: "Tukey only: how much of each grain is spent fading, 0–100\u00a0%, split between the two edges. 0\u00a0% is the flat rectangular window (guard-faded); 100\u00a0% is a full Hann. In between you keep a flat, loud middle and buy just enough fade to stop the edges clicking." },
        fr: { t: "Fondu",
              b: "Tukey uniquement\u00a0: la part de chaque grain passée en fondu, 0–100\u00a0%, répartie entre les deux bords. 0\u00a0% est la fenêtre rectangulaire plate (avec garde)\u00a0; 100\u00a0% est un Hann complet. Entre les deux, on garde un milieu plat et fort et on achète juste assez de fondu pour que les bords cessent de claquer.",
              reviewed: true },
        'zh-Hans': { t: "渐变",
                     b: "仅对 Tukey 有效：每个颗粒中用于淡化的比例，0–100%，分摊到两端。0% 是平坦的矩形窗（带保护淡化）；100% 是完整的 Hann。介于两者之间时，中段保持平坦而响亮，只买下刚好够用的淡化来阻止边缘发出咔哒声。",
                     reviewed: 'bt' },
    },
    // v1.8.0 — Tempera 2.3 style grain-shape tilt (research 2026 update §5 item 6).
    grainTilt: {
        en: { t: "Grain Tilt",
              b: "Moves the peak of each grain’s window, −100…+100\u00a0%. Left is plucked: a fast attack and a long fade, so every grain strikes like a note. Right is a reverse swell: a long rise cut off at the end, like tape played backwards. 0 is the symmetric window. Watch the Envelope. The steep side never gets shorter than 3\u00a0ms, so the extremes stay click-free, and grains of 6\u00a0ms or less cannot tilt. Rectangular keeps its 1\u00a0ms edges and has no slope to tilt, so it barely changes." },
        fr: { t: "Inclinaison du grain",
              b: "Déplace le sommet de la fenêtre de chaque grain, −100…+100\u00a0%. À gauche, pincé\u00a0: une attaque rapide et un long fondu, chaque grain frappe comme une note. À droite, une montée inversée\u00a0: une longue montée coupée à la fin, comme une bande lue à l’envers. 0 est la fenêtre symétrique. Regardez l’enveloppe. Le côté raide ne descend jamais sous 3\u00a0ms, si bien que les extrêmes ne claquent pas, et les grains de 6\u00a0ms ou moins ne peuvent pas s’incliner. Rectangular garde ses bords de 1\u00a0ms et n’a pas de pente à incliner\u00a0: il change donc à peine.",
              reviewed: false },
        'zh-Hans': { t: "颗粒倾斜",
                     b: "移动每个颗粒窗口的峰值位置，−100…+100%。向左是拨奏：起音快、淡出长，每个颗粒都像一个音符那样被拨响。向右是反向渐强：长长的上升在末尾被切断，像倒放的磁带。0 是对称的窗口。请看包络。陡的一侧从不短于 3 ms，所以两端都不会发出咔哒声；6 ms 及以下的颗粒无法倾斜。Rectangular 保持 1 ms 的边缘，没有可倾斜的斜坡，所以几乎不变。",
                     reviewed: 'mt' },
    },

    // ── Spray and scatter ───────────────────────────────────────────────────
    pitchSpray: {
        en: { t: "Pitch Spray",
              b: "Random per-grain transposition, 0–12\u00a0st. Each grain is nudged up/down by a random amount, so a frozen or static texture starts to shimmer and thicken instead of sitting on one dead pitch." },
        fr: { t: "Dispersion hauteur",
              b: "Transposition aléatoire grain par grain, 0–12\u00a0demi-tons. Chaque grain est décalé au hasard vers le haut ou le bas, si bien qu’une texture gelée ou statique se met à scintiller et à s’épaissir au lieu de rester sur une hauteur morte.",
              reviewed: true },
        'zh-Hans': { t: "音高散布",
                     b: "逐颗粒的随机移调，0–12 半音。每个颗粒都被随机地上下推移，于是冻结或静止的纹理开始闪烁并变厚，而不是停在一个死气沉沉的音高上。",
                     reviewed: 'bt' },
    },
    positionSpray: {
        en: { t: "Position Spray",
              b: "Random per-grain read position, 0–100\u00a0%. Scatters where each grain is sliced from around the Position point — turns a tight read into a wash drawn from a whole region of the source (shown as the green band on the waveform)." },
        fr: { t: "Dispersion position",
              b: "Position de lecture aléatoire grain par grain, 0–100\u00a0%. Disperse l’endroit d’où chaque grain est découpé autour du point Position — transforme une lecture serrée en un lavis puisé dans toute une région de la source (visible en bande verte sur la forme d’onde).",
              reviewed: true },
        'zh-Hans': { t: "位置散布",
                     b: "逐颗粒的随机读取位置，0–100%。它把每个颗粒的切取点在位置点周围散开，把一次紧凑的读取变成从源的一整片区域中汲取的晕染（在波形上显示为绿色带）。",
                     reviewed: 'bt' },
    },
    scatter: {
        en: { t: "Scatter",
              b: "Randomises the timing of grains, 0–100\u00a0%. This is the synchronous\u00a0↔\u00a0asynchronous axis: at 0\u00a0% grains fire on a perfect clock (a pitched comb, discrete sidebands); high scatter dissolves the comb into broadband noise. Watch the Spectrum." },
        fr: { t: "Dispersion",
              b: "Rend aléatoire le moment de déclenchement des grains, 0–100\u00a0%. C’est l’axe synchrone\u00a0↔\u00a0asynchrone\u00a0: à 0\u00a0% les grains suivent une horloge parfaite (un peigne harmonique, des bandes latérales discrètes)\u00a0; une forte dispersion dissout le peigne en bruit large bande. Regardez le spectre.",
              reviewed: true },
        'zh-Hans': { t: "时间散布",
                     b: "让颗粒的触发时刻随机化，0–100%。这是同步 ↔ 异步这条轴：0% 时颗粒按完美的时钟触发（一个有音高的梳状谱，边带是离散的）；散布加大则把梳状谱溶解成宽带噪声。请看频谱。",
                     termNote: "this control randomises grain TIMING; the page's three Spray knobs already carry the bare glossary root as their tail morpheme, so the unqualified root would read as a fourth spray and would also be identical to the group heading above it",
                     reviewed: 'bt' },
    },
    grainPitch: {
        en: { t: "Grain Pitch",
              b: "Global transposition of every grain, −24…+24\u00a0st. Stacks on top of MIDI key-tracking and Pitch Spray — shift the whole cloud up an octave without touching the keyboard." },
        fr: { t: "Hauteur du grain",
              b: "Transposition globale de tous les grains, −24…+24\u00a0demi-tons. S’ajoute au suivi de clavier MIDI et à la dispersion de hauteur — montez tout le nuage d’une octave sans toucher au clavier.",
              reviewed: true },
        'zh-Hans': { t: "颗粒音高",
                     b: "对所有颗粒的整体移调，−24…+24 半音。它叠加在 MIDI 键位跟踪和音高散布之上，不碰键盘就能把整片云团升高一个八度。",
                     reviewed: 'bt' },
    },
    panSpray: {
        en: { t: "Pan Spray",
              b: "Per-grain stereo spread, 0–100\u00a0%. At 0 every grain is centred; raise it and grains scatter left/right (equal-power), widening a mono source into an immersive stereo cloud." },
        fr: { t: "Dispersion stéréo",
              b: "Étalement stéréo grain par grain, 0–100\u00a0%. À 0 chaque grain est centré\u00a0; augmentez et les grains se dispersent à gauche et à droite (à puissance constante), élargissant une source mono en un nuage stéréo enveloppant.",
              reviewed: true },
        'zh-Hans': { t: "声像散布",
                     b: "逐颗粒的立体声展开，0–100%。为 0 时每个颗粒都居中；调高后颗粒会向左右散开（等功率），把单声道的源拓宽成一片沉浸式的立体声云团。",
                     reviewed: 'bt' },
    },
    velToDensity: {
        en: { t: "Velocity → Density",
              b: "How much your playing velocity drives Density, 0–100\u00a0%. At 0 density is fixed; raise it and harder keys spawn thicker clouds (loudness already follows velocity through the amp envelope — this adds thickness on top)." },
        fr: { t: "Vélocité → densité",
              b: "À quel point votre vélocité de jeu pilote la densité, 0–100\u00a0%. À 0 la densité est fixe\u00a0; augmentez et les touches jouées fort engendrent des nuages plus épais (le volume suit déjà la vélocité par l’enveloppe d’amplitude — ceci ajoute l’épaisseur par-dessus).",
              reviewed: true },
        'zh-Hans': { t: "力度 → 密度",
                     b: "您的演奏力度对密度的驱动程度，0–100%。为 0 时密度固定；调高后按得越重就生成越厚的云团（响度已经通过振幅包络跟随力度，这里是在此之上再加厚度）。",
                     reviewed: 'bt' },
    },
    // v1.8.0 — Tempera 2.3 style skip probability (research 2026 update §5 item 6).
    grainSkip: {
        en: { t: "Grain Skip",
              b: "The chance that each grain is left out, 0–100\u00a0%. The grain clock keeps ticking, so a skipped grain leaves a gap instead of slowing the stream: a little skip makes a steady cloud stutter and breathe, a lot turns it into a sparse, random rhythm. At 100\u00a0% nothing plays." },
        fr: { t: "Omission de grains",
              b: "La probabilité que chaque grain soit omis, 0–100\u00a0%. L’horloge des grains continue de battre, si bien qu’un grain omis laisse un trou au lieu de ralentir le flux\u00a0: un peu d’omission fait bégayer et respirer un nuage régulier, beaucoup en fait un rythme clairsemé et aléatoire. À 100\u00a0%, plus rien ne joue.",
              reviewed: false },
        'zh-Hans': { t: "颗粒跳过",
                     b: "每个颗粒被跳过的概率，0–100%。颗粒时钟照常走，所以被跳过的颗粒留下空隙，而不是让颗粒流变慢：少量跳过会让平稳的云团断续、起伏，大量跳过则把它变成稀疏而随机的节奏。100% 时什么都不发声。",
                     reviewed: 'mt' },
    },

    // ── Amplitude envelope ──────────────────────────────────────────────────
    adsrEnabled: {
        en: { t: "ADSR On / Off",
              b: "Switches the per-voice amplitude envelope on or off. Off bypasses Attack/Decay/Sustain/Release — each note plays at a flat level while held and, on release, simply stops launching new grains so the cloud fades out over one grain length through the Window envelopes (no click). Turn it on for shaped swells and pads; off for a raw, immediate gate." },
        fr: { t: "ADSR activé / désactivé",
              b: "Active ou désactive l’enveloppe d’amplitude de chaque voix. Désactivée, elle contourne attaque/déclin/maintien/relâchement — chaque note joue à niveau constant tant qu’elle est tenue puis, au relâchement, cesse simplement de lancer de nouveaux grains, si bien que le nuage s’éteint sur la durée d’un grain à travers les enveloppes de fenêtre (sans clic). Activez-la pour des montées et des nappes façonnées\u00a0; désactivez-la pour une porte brute et immédiate.",
              reviewed: true },
        'zh-Hans': { t: "ADSR 开 / 关",
                     b: "开启或关闭每个发声的振幅包络。关闭时会绕过起音、衰减、延音和释音，每个音符在按住期间以恒定电平发声，松开时只是停止发射新的颗粒，于是云团在一个颗粒的时长内经由窗口包络淡出（不会有咔哒声）。要塑形的渐强和铺垫就开启它；要生硬、即时的门就关闭它。",
                     reviewed: 'bt' },
    },
    ampAttack: {
        en: { t: "Amp Attack",
              b: "How quickly a note fades in, 0–5\u00a0s. This is the per-voice envelope over the whole grain stream — short for percussive, long for a pad swell. (Each grain has its own tiny Window envelope; this is the bigger one.)" },
        fr: { t: "Attaque d’amplitude",
              b: "Rapidité d’entrée en fondu d’une note, 0–5\u00a0s. C’est l’enveloppe de la voix entière sur tout le flux de grains — courte pour du percussif, longue pour une montée de nappe. (Chaque grain a sa propre petite enveloppe de fenêtre\u00a0; celle-ci est la grande.)",
              reviewed: true },
        'zh-Hans': { t: "振幅起音",
                     b: "一个音符淡入的快慢，0–5 秒。这是覆盖整条颗粒流的、属于每个发声的包络，短则有打击感，长则是铺垫式的渐强。（每个颗粒都有自己微小的窗口包络；这一条是更大的那个。）",
                     reviewed: 'bt' },
    },
    ampDecay: {
        en: { t: "Amp Decay",
              b: "How the note falls from its attack peak toward the sustain level, 0–5\u00a0s. Together with Sustain it shapes the body of a held note." },
        fr: { t: "Déclin d’amplitude",
              b: "Manière dont la note redescend de son pic d’attaque vers le niveau de maintien, 0–5\u00a0s. Avec le maintien, elle façonne le corps d’une note tenue.",
              reviewed: true },
        'zh-Hans': { t: "振幅衰减",
                     b: "音符从起音峰值回落到延音电平的方式，0–5 秒。它与延音一起塑造持续音符的主体。",
                     reviewed: 'bt' },
    },
    ampSustain: {
        en: { t: "Amp Sustain",
              b: "The level a held note settles at after the attack/decay, 0–100\u00a0%. 100\u00a0% holds full volume while a key is down; lower it for notes that bloom then back off." },
        fr: { t: "Maintien d’amplitude",
              b: "Le niveau auquel une note tenue se stabilise après l’attaque et le déclin, 0–100\u00a0%. À 100\u00a0% le volume reste plein tant que la touche est enfoncée\u00a0; abaissez-le pour des notes qui s’épanouissent puis se retirent.",
              reviewed: true },
        'zh-Hans': { t: "振幅延音",
                     b: "经过起音和衰减之后，持续音符稳定下来的电平，0–100%。100% 会在按键按下期间保持满音量；调低则得到先绽放再退去的音符。",
                     reviewed: 'bt' },
    },
    ampRelease: {
        en: { t: "Amp Release",
              b: "How long the note fades out after you let go, 0–5\u00a0s. Long release lets clouds ring on and overlap into the next note — granular pads love a generous release." },
        fr: { t: "Relâchement d’amplitude",
              b: "Durée d’extinction de la note après le relâchement de la touche, 0–5\u00a0s. Un long relâchement laisse les nuages résonner et se superposer à la note suivante — les nappes granulaires adorent un relâchement généreux.",
              reviewed: true },
        'zh-Hans': { t: "振幅释音",
                     b: "松开按键后音符淡出的时长，0–5 秒。长释音让云团继续鸣响并叠进下一个音符，颗粒铺垫很喜欢慷慨的释音。",
                     reviewed: 'bt' },
    },

    // ── Output ──────────────────────────────────────────────────────────────
    outputLevel: {
        en: { t: "Output Level",
              b: "Master volume trim, −∞…0\u00a0dB. Dense overlapping clouds can pile up energy, so trim here if a thick patch peaks. (Headroom normalisation upstream already tames the worst of it.)" },
        fr: { t: "Niveau de sortie",
              b: "Réglage du volume général, −∞…0\u00a0dB. Des nuages denses et superposés peuvent accumuler de l’énergie\u00a0: baissez ici si un patch épais sature. (La normalisation de marge en amont en dompte déjà le pire.)",
              reviewed: true },
        'zh-Hans': { t: "输出电平",
                     b: "总音量微调，−∞…0 dB。密集重叠的云团会堆积能量，所以厚重的音色出现过载时就在这里衰减。（上游的余量归一化已经压住了最糟的部分。）",
                     reviewed: 'bt' },
    },

    // ── Visualizations ──────────────────────────────────────────────────────
    vizCloud: {
        en: { t: "Grain Cloud",
              b: "Every grain that spawns drops a sepia dot — horizontal = where in the source it was read, vertical = its pitch, dot size = grain length. Raise Density and the cloud thickens; raise the sprays and it spreads out." },
        fr: { t: "Nuage de grains",
              b: "Chaque grain engendré dépose un point sépia — horizontalement l’endroit de la source où il a été lu, verticalement sa hauteur, la taille du point sa durée. Augmentez la densité et le nuage s’épaissit\u00a0; augmentez les dispersions et il s’étale.",
              reviewed: true },
        'zh-Hans': { t: "颗粒云团",
                     b: "每个生成的颗粒都落下一个棕褐色的点，横向是它在源中被读取的位置，纵向是它的音高，点的大小是颗粒时长。调高密度云团就变厚；调高各类散布它就铺开。",
                     reviewed: 'bt' },
    },
    vizWave: {
        en: { t: "Source Waveform",
              b: "The loaded source drawn as a waveform. The brown line is the live read head (Position + Scan), the green band is the Position-Spray range grains are drawn from, and a snowflake pins the head when Freeze is on." },
        fr: { t: "Forme d’onde de la source",
              b: "La source chargée tracée en forme d’onde. La ligne brune est la tête de lecture en direct (Position + Balayage), la bande verte est la plage de dispersion de position dans laquelle les grains sont puisés, et un flocon fige la tête quand Gel est actif.",
              reviewed: true },
        'zh-Hans': { t: "源波形",
                     b: "载入的源以波形绘出。棕色线是实时读取头（位置 + 扫描），绿色带是颗粒取自的位置散布范围，冻结开启时会有一片雪花把读取头钉住。",
                     reviewed: 'bt' },
    },
    vizScope: {
        en: { t: "Output Scope",
              b: "The actual audio coming out, plotted as a waveform. Useful for spotting the hard edges of a rectangular window (the clicks) versus the smooth crossfades of Hann." },
        fr: { t: "Oscilloscope de sortie",
              b: "L’audio réellement produit, tracé en forme d’onde. Utile pour repérer les bords durs d’une fenêtre rectangulaire (les clics) face aux fondus doux de Hann.",
              reviewed: true },
        'zh-Hans': { t: "输出示波",
                     b: "实际输出的音频，以波形绘出。用它可以看清矩形窗生硬的边缘（那些咔哒声）与 Hann 平滑交叉淡化之间的差别。",
                     reviewed: 'bt' },
    },
    vizSpectrum: {
        en: { t: "Spectrum",
              b: "The frequency content of the output. At Scatter\u00a00 you'll see discrete spikes (the synchronous grain comb — a pitched sound); push Scatter up and the spikes smear into a continuous noise floor. The sync\u00a0→\u00a0async lesson, made visible." },
        fr: { t: "Spectre",
              b: "Le contenu fréquentiel de la sortie. À Dispersion\u00a00 vous verrez des pics discrets (le peigne de grains synchrone — un son harmonique)\u00a0; montez la Dispersion et les pics s’étalent en un plancher de bruit continu. La leçon synchrone\u00a0→\u00a0asynchrone, rendue visible.",
              reviewed: true },
        'zh-Hans': { t: "频谱",
                     b: "输出的频率内容。散布为 0 时您会看到离散的尖峰（同步的颗粒梳状谱，一个有音高的声音）；把散布调高，尖峰就抹成连续的噪声底。同步 → 异步这堂课，就此被看见。",
                     reviewed: 'bt' },
    },
    readout: {
        en: { t: "Grain Readout",
              b: "Live cost meter. Grains = active grains out of the 192 global cap. Overlap = grain size × density (how many grains sound at once — over ~2× they fuse). The CPU bar tracks the grain load: density × size × polyphony is what makes granular expensive." },
        fr: { t: "Affichage des grains",
              b: "Compteur de coût en direct. Grains = grains actifs sur la limite globale de 192. Recouvrement = taille de grain × densité (combien de grains sonnent en même temps — au-delà d’environ 2× ils fusionnent). La barre CPU suit la charge de grains\u00a0: densité × taille × polyphonie, voilà ce qui rend le granulaire coûteux.",
              reviewed: true },
        'zh-Hans': { t: "颗粒读数",
                     b: "实时的开销表。颗粒数 = 活动颗粒占全局上限 192 的多少。重叠 = 颗粒尺寸 × 密度（同时发声的颗粒有多少，超过约 2 倍就会融合）。CPU 条跟踪颗粒负载：密度 × 尺寸 × 复音数，这才是颗粒合成昂贵的原因。",
                     reviewed: 'bt' },
    },

    // ── Pulsar mode (v2.0.0) ───────────────────────────────────────────────
    // The Mode / Pulsaret / Mask MENUS stay English like Source and Shape (the
    // automation-lane rule in the header); the bodies below name their options
    // by those English strings — Cloud, Pulsar, Sine, Sample, Off — and name
    // every OTHER control by its face in the page's own language.
    grainMode: {
        en: { t: "Grain Mode",
              b: "Cloud is the granular engine: grains sliced from the source at the Density rate. Pulsar turns each key into a pulse train at the note’s pitch, and every pulse fires one short pulsaret; Formant sets how much of each pulse period it fills. In Pulsar, Size, Density, Scatter and Vel→Density are ignored and Tilt is inert, so they dim." },
        fr: { t: "Mode de grain",
              b: "Cloud est le moteur granulaire\u00a0: des grains découpés dans la source au rythme de la densité. Pulsar fait de chaque touche un train d’impulsions à la hauteur de la note, et chaque impulsion déclenche un court pulsaret\u00a0; Formant règle la part de chaque période qu’il occupe. En Pulsar, Taille, Densité, Dispersion et Vél.→Densité sont ignorés et Inclinaison reste sans effet\u00a0: ils s’estompent.",
              reviewed: false },
        'zh-Hans': { t: "颗粒模式",
                     b: "Cloud 是颗粒引擎：按密度的速率从源中切出颗粒。Pulsar 把每个琴键变成一串与音符同音高的脉冲，每个脉冲触发一个短促的脉冲子；共振峰决定它占满每个脉冲周期的多少。在 Pulsar 中，尺寸、密度、时间散布和力度→密度不起作用，倾斜也无效，所以它们会变暗。",
                     reviewed: 'mt' },
    },
    formant: {
        en: { t: "Formant",
              b: "The pulsaret’s own frequency as a multiple of the pulse rate, 1–32×. At 1× each pulsaret fills its whole pulse period; at 8× it lasts an eighth of it and its energy sits around eight times the note. That peak is the formant, and it follows the key at a fixed ratio. The formant stops rising at 0.10 × the sample rate (4.41\u00a0kHz at 44.1\u00a0kHz): above that, it no longer climbs, which keeps the top of the keyboard free of aliasing." },
        fr: { t: "Formant",
              b: "La fréquence propre du pulsaret, en multiple de la cadence des impulsions, 1–32×. À 1× chaque pulsaret remplit toute sa période\u00a0; à 8× il en dure un huitième et son énergie se place vers huit fois la note. Ce pic est le formant, et il suit la touche selon un rapport fixe. Le formant cesse de monter à 0,10 × la fréquence d’échantillonnage (4,41\u00a0kHz à 44,1\u00a0kHz)\u00a0: au-delà, il ne grimpe plus, ce qui garde le haut du clavier sans repliement.",
              reviewed: false },
        'zh-Hans': { t: "共振峰",
                     b: "脉冲子自身的频率，以脉冲速率的倍数表示，1–32×。1× 时每个脉冲子占满整个脉冲周期；8× 时它只持续八分之一，能量集中在音符频率的八倍附近。这个峰就是共振峰，它以固定比例跟随琴键。共振峰最高到采样率的 0.10 倍（44.1 kHz 时为 4.41 kHz）：超过之后不再升高，这让键盘高端不产生混叠。",
                     reviewed: 'mt' },
    },
    pulsaretSource: {
        en: { t: "Pulsaret",
              b: "What each pulse contains. Sine is one cycle of a sine wave, the classic pulsar tone, and needs no sample. Sample plays one short slice of the loaded source from the read head, so Position, Scan, Freeze and Pos Spray shape it. A change takes effect from the next pulse." },
        fr: { t: "Pulsaret",
              b: "Le contenu de chaque impulsion. Sine est un cycle de sinusoïde, le timbre pulsar classique, et ne demande aucun échantillon. Sample joue une courte tranche de la source chargée à partir de la tête de lecture\u00a0: Position, Balayage, Gel et Dispersion position la façonnent. Un changement prend effet à l’impulsion suivante.",
              reviewed: false },
        'zh-Hans': { t: "脉冲子",
                     b: "每个脉冲里装的内容。Sine 是一个周期的正弦波，即经典的脉冲星音色，不需要样本。Sample 从读取头处播放已载入源的一小段，所以位置、扫描、冻结和位置散布都会塑造它。更改从下一个脉冲起生效。",
                     reviewed: 'mt' },
    },
    pulseMask: {
        en: { t: "Pulse Mask",
              b: "Mutes one pulse in every N, always the same one, so the gap repeats every N pulses and a subharmonic appears at the pulse rate ÷ N. 2 adds the octave below the note; 3 adds a note an octave and a fifth below. Off plays every pulse." },
        fr: { t: "Masque d’impulsions",
              b: "Coupe une impulsion sur N, toujours la même\u00a0: le trou revient toutes les N impulsions et une sous-harmonique apparaît à la cadence ÷ N. 2 ajoute l’octave inférieure\u00a0; 3 ajoute une note une octave et une quinte plus bas. Off joue toutes les impulsions.",
              reviewed: false },
        'zh-Hans': { t: "脉冲屏蔽",
                     b: "每 N 个脉冲中静音一个，并且总是同一个位置，于是这个空缺每 N 个脉冲重复一次，在脉冲速率 ÷ N 处出现一个次谐波。2 加上低八度；3 加上低一个八度再低五度的音。Off 时所有脉冲都发声。",
                     reviewed: 'mt' },
    },
    fmDepth: {
        en: { t: "FM Depth",
              b: "Wobbles the pulse rate with a sine at FM Ratio × the pulse rate, 0–100\u00a0%. The average rate stays put, so the note keeps its pitch while the pulse spacing turns uneven and sidebands appear. At 0\u00a0% the pulses are evenly spaced." },
        fr: { t: "Profondeur FM",
              b: "Fait onduler la cadence des impulsions avec une sinusoïde à Ratio FM × la cadence, 0–100\u00a0%. La cadence moyenne ne bouge pas\u00a0: la note garde sa hauteur pendant que l’espacement des impulsions devient inégal et que des bandes latérales apparaissent. À 0\u00a0% les impulsions sont régulièrement espacées.",
              reviewed: false },
        'zh-Hans': { t: "调频深度",
                     b: "用一个频率为调频比率 × 脉冲速率的正弦波来摆动脉冲速率，0–100%。平均速率保持不变，所以音符保持音高，而脉冲间距变得不均匀，出现边带。0% 时脉冲间距均匀。",
                     reviewed: 'mt' },
    },
    fmRatio: {
        en: { t: "FM Ratio",
              b: "The FM sine’s frequency as a multiple of the pulse rate, 0.25–8×. Whole-number ratios (1, 2, 3…) do nothing by construction: the sine then repeats in step with every pulse, so the pulses stay evenly spaced. Use a fractional ratio such as 0.5 or 1.5 to hear FM; 0.5, the default, adds a line an octave below the note." },
        fr: { t: "Ratio FM",
              b: "La fréquence de la sinusoïde de FM, en multiple de la cadence des impulsions, 0,25–8×. Les rapports entiers (1, 2, 3…) n’ont aucun effet par construction\u00a0: la sinusoïde se répète alors au pas de chaque impulsion, si bien que les impulsions restent régulièrement espacées. Prenez un rapport fractionnaire comme 0,5 ou 1,5 pour entendre la FM\u00a0; 0,5, la valeur par défaut, ajoute une raie une octave sous la note.",
              reviewed: false },
        'zh-Hans': { t: "调频比率",
                     b: "调频正弦波的频率，以脉冲速率的倍数表示，0.25–8×。整数比率（1、2、3…）按其构造不起作用：这时正弦波与每个脉冲同步重复，脉冲间距保持均匀。要听到调频效果，请用 0.5 或 1.5 这样的分数比率；默认值 0.5 会在音符下方一个八度处加上一条谱线。",
                     reviewed: 'mt' },
    },
    glisson: {
        en: { t: "Glisson",
              b: "Sweeps the pitch inside each pulsaret, −24…+24\u00a0st from its start to its end. An upward glisson pushes the formant up; a downward one pulls it down. Large upward values lower the top of the keyboard: the formant ceiling applies to the end of the sweep, so at +24\u00a0st the highest keys stop rising above about 1.1\u00a0kHz at 44.1\u00a0kHz." },
        fr: { t: "Glisson",
              b: "Fait glisser la hauteur à l’intérieur de chaque pulsaret, −24…+24\u00a0demi-tons du début à la fin. Un glisson montant pousse le formant vers le haut, un glisson descendant le tire vers le bas. Les grandes valeurs montantes abaissent le haut du clavier\u00a0: le plafond du formant s’applique à la fin du glissement, si bien qu’à +24\u00a0demi-tons les touches les plus aiguës cessent de monter au-delà d’environ 1,1\u00a0kHz à 44,1\u00a0kHz.",
              reviewed: false },
        'zh-Hans': { t: "滑奏",
                     b: "在每个脉冲子内部滑动音高，从开头到结尾 −24…+24 半音。向上的滑奏把共振峰往上推，向下的则往下拉。较大的向上值会降低键盘的上限：共振峰上限作用于滑动的终点，所以在 +24 半音时，最高的几个键在约 1.1 kHz（44.1 kHz 采样率下）以上就不再升高。",
                     reviewed: 'mt' },
    },

    // ── Concept presets (the 10-stop tour; 8 Cloud + 2 Pulsar since v2.0.0) ─
    lessonSingleGrain: {
        en: { t: "Single Grain",
              b: "One long grain fired slowly — density at the floor so grains stay separated. Hear a single slice on its own: the atom of granular synthesis." },
        fr: { t: "Grain unique",
              b: "Un seul grain long déclenché lentement — densité au plancher pour que les grains restent séparés. Écoutez une tranche seule\u00a0: l’atome de la synthèse granulaire.",
              reviewed: true },
        'zh-Hans': { t: "单颗粒",
                     b: "一个长颗粒被缓慢触发，密度压到底，让颗粒彼此分开。单独听一个切片：颗粒合成的原子。",
                     reviewed: 'bt' },
    },
    lessonPitchedBuzz: {
        en: { t: "Pitched Buzz",
              b: "Tiny grains fired fast and perfectly in sync. The grain rate itself becomes an audible pitch (a comb) — granular can make tone, not just texture." },
        fr: { t: "Bourdon harmonique",
              b: "De minuscules grains déclenchés vite et parfaitement en phase. La cadence des grains devient elle-même une hauteur audible (un peigne) — le granulaire peut faire du timbre, pas seulement de la texture.",
              reviewed: true },
        'zh-Hans': { t: "有音高嗡鸣",
                     b: "微小的颗粒被快速且完全同步地触发。颗粒的速率本身变成可听的音高（一个梳状谱），颗粒合成能做出音色，而不只是纹理。",
                     reviewed: 'bt' },
    },
    lessonFragments: {
        en: { t: "Fragments",
              b: "Medium grains, sparse. You still recognise chunks of the source — the middle ground between one grain and a smooth cloud." },
        fr: { t: "Fragments",
              b: "Grains moyens, clairsemés. Vous reconnaissez encore des morceaux de la source — le terrain intermédiaire entre un grain isolé et un nuage lisse.",
              reviewed: true },
        'zh-Hans': { t: "碎片",
                     b: "中等尺寸的颗粒，稀疏。您仍能认出源的片段，介于单个颗粒与平滑云团之间的中间地带。",
                     reviewed: 'bt' },
    },
    lessonSmoothCloud: {
        en: { t: "Smooth Cloud",
              b: "Many overlapping Hann grains fuse into one continuous, glassy texture. Overlap-add doing its job: size × density well above 1." },
        fr: { t: "Nuage lisse",
              b: "De nombreux grains Hann superposés fusionnent en une texture continue et vitreuse. La sommation par recouvrement à l’œuvre\u00a0: taille × densité bien au-dessus de 1.",
              reviewed: true },
        'zh-Hans': { t: "平滑云团",
                     b: "大量重叠的 Hann 颗粒融成一片连续而有玻璃质感的纹理。重叠相加在发挥作用：尺寸 × 密度远大于 1。",
                     reviewed: 'bt' },
    },
    lessonFrozenPad: {
        en: { t: "Frozen Pad",
              b: "Freeze pins the read head; Pitch Spray shimmers the frozen instant into a sustained, evolving pad that never moves through the source." },
        fr: { t: "Nappe gelée",
              b: "Gel fige la tête de lecture\u00a0; la dispersion de hauteur fait scintiller l’instant gelé en une nappe soutenue et évolutive qui n’avance jamais dans la source.",
              reviewed: true },
        'zh-Hans': { t: "冻结铺垫",
                     b: "冻结把读取头钉住；音高散布让这个冻结的瞬间闪烁成一片持续演化、却从不在源中前进的铺垫。",
                     reviewed: 'bt' },
    },
    lessonAsyncCloud: {
        en: { t: "Asynchronous Cloud",
              b: "High Scatter randomises the grain timing — the pitched comb dissolves and the spectrum smears into broadband noise. The async end of the axis." },
        fr: { t: "Nuage asynchrone",
              b: "Une forte dispersion rend aléatoire le déclenchement des grains — le peigne harmonique se dissout et le spectre s’étale en bruit large bande. L’extrémité asynchrone de l’axe.",
              reviewed: true },
        'zh-Hans': { t: "异步云团",
                     b: "强烈的时间散布让颗粒的触发时刻随机化，有音高的梳状谱溶解，频谱抹成宽带噪声。这是这条轴异步的一端。",
                     reviewed: 'bt' },
    },
    lessonGranularFire: {
        en: { t: "Granular Fire",
              b: "The worked example on the crackling-fire recording: a lively grain/spray set that turns a field recording into a moving granular bed." },
        fr: { t: "Feu granulaire",
              b: "L’exemple travaillé sur l’enregistrement de feu crépitant\u00a0: un réglage vif de grain et de dispersion qui transforme un enregistrement de terrain en un lit granulaire mouvant.",
              reviewed: true },
        'zh-Hans': { t: "颗粒之火",
                     b: "以噼啪作响的火焰录音做的示范：一组灵动的颗粒与散布设置，把一段实地录音变成流动的颗粒声床。",
                     termNote: "the glossary root reads Fire as the verb (to trigger); on this page it is the flame in the crackling-fire recording the preset is built on",
                     reviewed: 'bt' },
    },
    lessonRectClick: {
        en: { t: "Rect Click",
              b: "The rough end of the lesson: a rectangular window is flat with only a 1\u00a0ms guard at each edge, so every grain starts and stops abruptly. Sparse grains let each hard edge stand alone — compare with Hann to hear why windows matter." },
        fr: { t: "Clic rectangulaire",
              b: "L’extrémité rugueuse de la leçon\u00a0: une fenêtre rectangulaire est plate avec seulement 1\u00a0ms de garde à chaque bord, donc chaque grain démarre et s’arrête brutalement. Des grains clairsemés laissent chaque bord dur isolé — comparez avec Hann pour entendre pourquoi les fenêtres comptent.",
              reviewed: true },
        'zh-Hans': { t: "矩形击声",
                     b: "这堂课粗糙的一端：矩形窗是平顶的，两端各只有 1 ms 的保护，所以每个颗粒都突兀地开始和结束。稀疏的颗粒让每一个生硬的边缘独自呈现，和 Hann 比一比，就能听出窗口为什么重要。",
                     reviewed: 'bt' },
    },
    lessonPulsarVowel: {
        en: { t: "Pulsar Vowel",
              b: "Pulsar mode with sine pulsarets at Formant 5×: every pulse is a short sine burst at five times the note. The key sets the pitch and the formant rides along at that ratio, a buzzy, vowel-like tone. Turn Formant to change the vowel." },
        fr: { t: "Voyelle pulsar",
              b: "Le mode Pulsar avec des pulsarets sinusoïdaux à Formant 5×\u00a0: chaque impulsion est une courte salve de sinusoïde à cinq fois la note. La touche fixe la hauteur et le formant la suit à ce rapport, un timbre bourdonnant proche d’une voyelle. Tournez Formant pour changer de voyelle.",
              reviewed: false },
        'zh-Hans': { t: "脉冲星元音",
                     b: "Pulsar 模式，正弦脉冲子，共振峰 5×：每个脉冲都是一段频率为音符五倍的短促正弦。琴键决定音高，共振峰按这个比例跟随，形成一种带嗡鸣、像元音的音色。转动共振峰即可改变元音。",
                     reviewed: 'mt' },
    },
    lessonSubharmonicMask: {
        en: { t: "Subharmonic Mask",
              b: "Pulsar mode at Formant 3× with Mask 3: every third pulse is muted, so a subharmonic an octave and a fifth below the note joins it. Try Mask 2 for the octave below." },
        fr: { t: "Masque sous-harmonique",
              b: "Le mode Pulsar à Formant 3× avec Masque 3\u00a0: une impulsion sur trois est coupée, si bien qu’une sous-harmonique une octave et une quinte sous la note s’y ajoute. Essayez Masque 2 pour l’octave inférieure.",
              reviewed: false },
        'zh-Hans': { t: "次谐波屏蔽",
                     b: "Pulsar 模式，共振峰 3×，屏蔽 3：每三个脉冲静音一个，于是在音符下方一个八度加五度处多出一个次谐波。试试屏蔽 2，得到低八度。",
                     reviewed: 'mt' },
    },

    // ── v1.9.0: user presets + the sample library (kept separate) ───────────
    presetSelect: {
        en: { t: "User preset",
              b: "Your saved presets. A preset keeps the grain, window, spray and envelope controls, plus which sample it was made with. Loading one fetches that sample from the library, unless Sample Lock is on. Output Level is never part of a preset." },
        fr: { t: "Préréglage utilisateur",
              b: "Vos préréglages enregistrés. Un préréglage garde les commandes de grain, de fenêtre, de dispersion et d’enveloppe, ainsi que l’échantillon avec lequel il a été fait. En charger un va chercher cet échantillon dans la bibliothèque, sauf si le verrou d’échantillon est activé. Le niveau de sortie ne fait jamais partie d’un préréglage.",
              reviewed: false },
        'zh-Hans': { t: "用户预设",
                     b: "您保存的预设。预设保存颗粒、窗口、散布和包络控件，以及制作它时所用的样本。载入预设时会从样本库取回该样本，除非样本锁定已开启。输出电平从不属于预设。",
                     reviewed: 'mt' },
    },
    presetSave: {
        en: { t: "Save preset",
              b: "Save the current controls as a preset under a name you type. The preset stores a reference to the sample, not the audio, so it stays small; the sound itself is kept in the library." },
        fr: { t: "Enregistrer le préréglage",
              b: "Enregistre les commandes actuelles comme préréglage, sous le nom que vous tapez. Le préréglage garde une référence à l’échantillon, pas l’audio, et reste donc léger ; le son lui-même est conservé dans la bibliothèque.",
              reviewed: false },
        'zh-Hans': { t: "保存预设",
                     b: "以您输入的名称，把当前控件保存为预设。预设只保存对样本的引用而不保存音频本身，因此很小；声音本身保存在样本库中。",
                     reviewed: 'mt' },
    },
    presetDelete: {
        en: { t: "Delete preset",
              b: "Delete the selected preset. Click once to arm, then again within three seconds to confirm. Its sample stays in the library." },
        fr: { t: "Supprimer le préréglage",
              b: "Supprime le préréglage sélectionné. Un premier clic arme le bouton, un second clic dans les trois secondes confirme. Son échantillon reste dans la bibliothèque.",
              reviewed: false },
        'zh-Hans': { t: "删除预设",
                     b: "删除所选预设。点击一次待命，三秒内再点击一次确认。它的样本仍保留在样本库中。",
                     reviewed: 'mt' },
    },
    presetMore: {
        en: { t: "Share preset",
              b: "Export the current preset with its sample inside, to send to another computer, or import a preset file someone sent you." },
        fr: { t: "Partager le préréglage",
              b: "Exporte le préréglage actuel avec son échantillon à l’intérieur, pour l’envoyer sur un autre ordinateur, ou importe un fichier de préréglage que l’on vous a envoyé.",
              reviewed: false },
        'zh-Hans': { t: "分享预设",
                     b: "把当前预设连同其中的样本一起导出，以便发送到另一台电脑；或导入别人发给您的预设文件。",
                     reviewed: 'mt' },
    },
    presetExport: {
        en: { t: "Export preset with sample",
              b: "Write the current preset to a file you choose, with its library sample inside, so it plays the same sound on another computer. Your Presets folder is not changed. Ordinary saves keep only a reference to the sample." },
        fr: { t: "Exporter le préréglage avec l’échantillon",
              b: "Écrit le préréglage actuel dans un fichier de votre choix, avec son échantillon de la bibliothèque à l’intérieur, pour qu’il joue le même son sur un autre ordinateur. Votre dossier de préréglages n’est pas modifié. Un enregistrement ordinaire ne garde qu’une référence à l’échantillon.",
              reviewed: false },
        'zh-Hans': { t: "连同样本导出预设",
                     b: "把当前预设写入您选择的文件，并把它在样本库中的样本一并放入其中，这样它在另一台电脑上会播放同样的声音。您的预设文件夹不会改变。普通保存只保存对样本的引用。",
                     reviewed: 'mt' },
    },
    presetImport: {
        en: { t: "Import preset",
              b: "Add a preset file to your presets and load it. If the file carries its sample, the sample joins your library first (once, however often you import it). With Sample Lock on, the sample is still added to the library but the current sound is kept." },
        fr: { t: "Importer un préréglage",
              b: "Ajoute un fichier de préréglage à vos préréglages et le charge. Si le fichier contient son échantillon, celui-ci rejoint d’abord votre bibliothèque (une seule fois, même si vous l’importez plusieurs fois). Avec le verrou d’échantillon activé, l’échantillon est tout de même ajouté à la bibliothèque, mais le son actuel est conservé.",
              reviewed: false },
        'zh-Hans': { t: "导入预设",
                     b: "把一个预设文件加入您的预设并载入它。如果文件带有样本，该样本会先加入您的样本库（无论导入多少次都只加入一次）。样本锁定开启时，样本仍会加入样本库，但会保留当前声音。",
                     reviewed: 'mt' },
    },
    librarySelect: {
        en: { t: "Sample library",
              b: "Every sound you drop or load is kept here, separately from your presets, so one sample can serve many presets. Pick one to granulate it. The session also keeps its own copy, so a project still opens if a sample leaves the library." },
        fr: { t: "Bibliothèque d’échantillons",
              b: "Chaque son que vous déposez ou chargez est conservé ici, à part de vos préréglages : un même échantillon peut servir à plusieurs préréglages. Choisissez-en un pour le granuler. La session garde aussi sa propre copie, donc un projet s’ouvre encore si un échantillon quitte la bibliothèque.",
              reviewed: false },
        'zh-Hans': { t: "样本库",
                     b: "您拖入或载入的每个声音都保存在这里，与预设分开，所以一个样本可以服务多个预设。选择一个即可对它做颗粒化。会话也会保留自己的副本，因此即使样本离开样本库，项目仍能打开。",
                     reviewed: 'mt' },
    },
    libraryRemove: {
        en: { t: "Remove from library",
              b: "Remove the selected sample from the library. Click once to arm, then again within three seconds to confirm. A sound that is playing keeps playing, and sessions keep their own copy; presets that used it will report it missing." },
        fr: { t: "Retirer de la bibliothèque",
              b: "Retire l’échantillon sélectionné de la bibliothèque. Un premier clic arme le bouton, un second clic dans les trois secondes confirme. Un son en cours continue de jouer et les sessions gardent leur propre copie ; les préréglages qui l’utilisaient le signaleront comme manquant.",
              reviewed: false },
        'zh-Hans': { t: "从样本库移除",
                     b: "把所选样本从样本库中移除。点击一次待命，三秒内再点击一次确认。正在播放的声音会继续播放，会话也保留自己的副本；使用过它的预设会提示该样本缺失。",
                     reviewed: 'mt' },
    },
    libraryReveal: {
        en: { t: "Show library folder",
              b: "Open the library folder on disk. You can copy .wav, .aif or .flac files into it yourself; they appear in the list the next time you open it." },
        fr: { t: "Afficher le dossier de la bibliothèque",
              b: "Ouvre le dossier de la bibliothèque sur le disque. Vous pouvez y copier vous-même des fichiers .wav, .aif ou .flac ; ils apparaissent dans la liste à sa prochaine ouverture.",
              reviewed: false },
        'zh-Hans': { t: "显示样本库文件夹",
                     b: "在磁盘上打开样本库文件夹。您也可以自己把 .wav、.aif 或 .flac 文件复制进去；下次打开列表时它们就会出现。",
                     reviewed: 'mt' },
    },
    sampleLock: {
        en: { t: "Sample Lock",
              b: "When on, loading a preset changes the controls but never the sample, so you can audition every preset on the sound you are working with. When off, each preset brings back the sample it was saved with." },
        fr: { t: "Verrou d’échantillon",
              b: "Activé, charger un préréglage change les commandes mais jamais l’échantillon : vous pouvez essayer chaque préréglage sur le son en cours. Désactivé, chaque préréglage ramène l’échantillon avec lequel il a été enregistré.",
              reviewed: false },
        'zh-Hans': { t: "样本锁定",
                     b: "开启时，载入预设只改变控件而从不改变样本，您可以在正在使用的声音上试听每个预设。关闭时，每个预设都会带回保存时所用的样本。",
                     reviewed: 'mt' },
    },
});

// ============================================================================
// LABELS — the page's own captions, v1.3.0
//
// Separate from I18N because a tooltip entry is a {title, body} PAIR and a
// label is one string.
//
// sameAsEn: true marks the seven captions whose faithful French IS the English
// word. It is a declaration, not a skip: assertion 4 rejects a silent
// passthrough and accepts a declared one.
//
// The toast.* and label.source* entries are the strings js/app.js writes at
// runtime through setLabel(). They were flat literals and template strings in
// v1.2.1; the prose outside the interpolation is what made them untranslatable
// where they stood, and the {name} / {error} tokens are the composed shape
// canon section 3 exists for.
//
// ALL FRENCH IS MACHINE-DRAFTED, reviewed: false.
// ============================================================================

export const LABELS = Object.freeze({

    // ── Header ──────────────────────────────────────────────────────────────
    'label.subtitle': {
        // v2.0.0: no-break space BEFORE the middot, so the strapline (two
        // lines in every Latin arm since the lesson bar widened) breaks after
        // the dot and never opens line 2 with it.
        en: { t: "Granular Synthesizer\u00a0· A Field Guide" },
        fr: { t: "Synthétiseur granulaire\u00a0· un guide de terrain", reviewed: true },
        'zh-Hans': { t: "颗粒合成器 · 实地指南", reviewed: 'bt' },
    },
    'aria.presetTour': {
        en: { t: "Concept presets" },
        fr: { t: "Préréglages pédagogiques", reviewed: true },
        'zh-Hans': { t: "概念预设", reviewed: 'bt' },
    },
    'label.tourSingleGrain': {
        en: { t: "Single Grain" },
        fr: { t: "Grain unique", reviewed: true },
        'zh-Hans': { t: "单颗粒", reviewed: 'bt' },
    },
    'label.tourPitchedBuzz': {
        en: { t: "Pitched Buzz" },
        fr: { t: "Bourdon harmonique", reviewed: true },
        'zh-Hans': { t: "有音高嗡鸣", reviewed: 'bt' },
    },
    'label.tourFragments': {
        en: { t: "Fragments" },
        fr: { t: "Fragments", sameAsEn: true, reviewed: true },
        'zh-Hans': { t: "碎片", reviewed: 'bt' },
    },
    'label.tourSmoothCloud': {
        en: { t: "Smooth Cloud" },
        fr: { t: "Nuage lisse", reviewed: true },
        'zh-Hans': { t: "平滑云团", reviewed: 'bt' },
    },
    'label.tourFrozenPad': {
        en: { t: "Frozen Pad" },
        fr: { t: "Nappe gelée", reviewed: true },
        'zh-Hans': { t: "冻结铺垫", reviewed: 'bt' },
    },
    'label.tourAsyncCloud': {
        en: { t: "Async Cloud" },
        fr: { t: "Nuage async", reviewed: true },
        'zh-Hans': { t: "异步云团", reviewed: 'bt' },
    },
    'label.tourGranularFire': {
        en: { t: "Granular Fire" },
        fr: { t: "Feu granulaire", reviewed: true },
        'zh-Hans': { t: "颗粒之火",
                     termNote: "the glossary root reads Fire as the verb (to trigger); on this page it is the flame in the crackling-fire recording the preset is built on",
                     reviewed: 'bt' },
    },
    'label.tourRectClick': {
        en: { t: "Rect Click" },
        fr: { t: "Clic rectangulaire", reviewed: true },
        'zh-Hans': { t: "矩形击声", reviewed: 'bt' },
    },
    'label.tourPulsarVowel': {
        en: { t: "Pulsar Vowel" },
        fr: { t: "Voyelle pulsar", reviewed: false },
        'zh-Hans': { t: "脉冲星元音", reviewed: 'mt' },
    },
    // The French face is the glossary's width alternate: the root "Masque
    // sous-harmonique" measures 126.89px against a 107.2px chip (the English
    // "Async Cloud" face under an "Asynchronous Cloud" tip is the precedent).
    'label.tourSubharmonicMask': {
        en: { t: "Subharmonic Mask" },
        fr: { t: "Sous-harmonique", reviewed: false },
        'zh-Hans': { t: "次谐波屏蔽", reviewed: 'mt' },
    },
    'label.tourCaption': {
        en: { t: "Hover any control for an explanation · pick a concept preset to hear it isolated." },
        fr: { t: "Survolez n’importe quelle commande pour une explication · choisissez un préréglage pédagogique pour l’entendre isolé.", reviewed: true },
        'zh-Hans': { t: "悬停任意控件查看说明 · 选择一个概念预设来单独试听", reviewed: 'bt' },
    },

    // ── Settings popover — the accessible names and the toggle face.
    // ui.on / ui.off are written by applyTipsEnabled() through two setLabel calls
    // behind an if/else, never a ternary in the argument (assertion 13). ────────
    'aria.langSelect': {
        en: { t: "Interface language" },
        fr: { t: "Langue de l’interface", reviewed: true },
        'zh-Hans': { t: "界面语言", reviewed: 'bt' },
    },
    'aria.helpToggle': {
        en: { t: "Toggle hover help" },
        fr: { t: "Activer ou désactiver les infobulles", reviewed: true },
        'zh-Hans': { t: "开关悬停帮助", reviewed: 'bt' },
    },
    'ui.on': {
        en: { t: "On" },
        fr: { t: "Activée", reviewed: true },
        'zh-Hans': { t: "开启", reviewed: 'bt' },
    },
    'ui.off': {
        en: { t: "Off" },
        fr: { t: "Désactivée", reviewed: true },
        'zh-Hans': { t: "关闭", reviewed: 'bt' },
    },

    // ── Visualization captions. Each viz-label is a caption span PLUS a hint span:
    // applyLabel writes textContent, so keying the parent would delete the hint.
    //
    // MEASURED, AND FLAGGED FOR THE REVIEWER: label.vizScope and its hint are the
    // one pair on this page where a faithful French did not fit. The scope cell
    // caption box is 261px; the English pair is 11.0px tall (one line) and the
    // longer French draft was 22.0px (two), which shrank the scope canvas under
    // it by 11px in French only and made the two spans union rects intersect
    // where they are disjoint in English (check-ui-labels assertion 8). The
    // other three cells are two lines in BOTH languages already, so only this
    // one flags. The draft was Oscilloscope de sortie plus la forme d onde
    // apres gain; it is now Oscilloscope plus l onde apres le gain, one line at
    // 261px and still accurate. A native-speaker reviewer may prefer the longer
    // pair; the cost of taking it back is 11px of scope canvas in French. ────
    'label.vizCloud': {
        en: { t: "Grain Cloud ·" },
        fr: { t: "Nuage de grains ·", reviewed: true },
        'zh-Hans': { t: "颗粒云团 ·", reviewed: 'bt' },
    },
    'label.vizCloudHint': {
        en: { t: "each grain scatters as a dot (read-position × pitch)" },
        fr: { t: "chaque grain se dépose en point (position de lecture × hauteur)", reviewed: true },
        'zh-Hans': { t: "每个颗粒散落成一个点（读取位置 × 音高）", reviewed: 'bt' },
    },
    'label.vizWave': {
        en: { t: "Source Waveform ·" },
        fr: { t: "Forme d’onde source ·", reviewed: true },
        'zh-Hans': { t: "源波形 ·", reviewed: 'bt' },
    },
    'label.vizWaveHint': {
        en: { t: "playhead, freeze pin & spray range" },
        fr: { t: "tête de lecture, épingle de gel et plage de dispersion", reviewed: true },
        'zh-Hans': { t: "读取头、冻结钉与散布范围", reviewed: 'bt' },
    },
    'label.windowInset': {
        en: { t: "Envelope" },
        fr: { t: "Enveloppe", reviewed: true },
        'zh-Hans': { t: "包络", reviewed: 'bt' },
    },
    'label.vizScope': {
        en: { t: "Output Scope ·" },
        fr: { t: "Oscilloscope ·", reviewed: true },
        'zh-Hans': { t: "输出示波 ·", reviewed: 'bt' },
    },
    'label.vizScopeHint': {
        en: { t: "the post-gain waveform" },
        fr: { t: "l’onde après le gain", reviewed: true },
        'zh-Hans': { t: "增益之后的波形", reviewed: 'bt' },
    },
    'label.vizSpectrum': {
        en: { t: "Spectrum ·" },
        fr: { t: "Spectre ·", reviewed: true },
        'zh-Hans': { t: "频谱 ·", reviewed: 'bt' },
    },
    'label.vizSpectrumHint': {
        en: { t: "discrete sidebands at scatter 0 → noise as scatter rises" },
        fr: { t: "bandes latérales discrètes à dispersion 0 → bruit quand il monte", reviewed: true },
        'zh-Hans': { t: "散布为 0 时是离散边带 → 散布升高则化为噪声", reviewed: 'bt' },
    },
    'label.readoutGrains': {
        en: { t: "Grains" },
        fr: { t: "Grains", sameAsEn: true, reviewed: true },
        'zh-Hans': { t: "颗粒数",
                     termNote: "a COUNT readout, and the bare glossary root is already the Grain group heading on this same page. The corpus ships the four-character form on O-ReverseDelay; this strip trims it to three, because the four-character form measures 42.84 px against the English key's 41.38 px and pushed the Overlap and CPU items 1.5 px right",
                     reviewed: 'bt' },
    },
    'label.readoutOverlap': {
        en: { t: "Overlap" },
        fr: { t: "Recouvrement", reviewed: true },
        'zh-Hans': { t: "重叠", reviewed: 'bt' },
    },
    'label.readoutCpu': {
        en: { t: "CPU" },
        fr: { t: "CPU", sameAsEn: true, reviewed: true },
        'zh-Hans': { t: "CPU", reviewed: 'bt' },
    },

    // ── Side rail ───────────────────────────────────────────────────────────
    'label.groupSource': {
        en: { t: "Source" },
        fr: { t: "Source", sameAsEn: true, reviewed: true },
        'zh-Hans': { t: "源", reviewed: 'bt' },
    },
    'label.btnLoad': {
        en: { t: "Load…" },
        fr: { t: "Charger…", reviewed: true },
        'zh-Hans': { t: "载入…", reviewed: 'bt' },
    },
    'label.dropZone': {
        en: { t: "Drag a .wav / .aif here to granulate your own sound" },
        fr: { t: "Glissez un .wav / .aif ici pour granuler votre propre son", reviewed: true },
        'zh-Hans': { t: "把 .wav / .aif 拖到这里，对您自己的声音做颗粒化", reviewed: 'bt' },
    },
    'label.groupGrain': {
        en: { t: "Grain" },
        fr: { t: "Grain", sameAsEn: true, reviewed: true },
        'zh-Hans': { t: "颗粒", reviewed: 'bt' },
    },
    'label.knobSize': {
        en: { t: "Size" },
        fr: { t: "Taille", reviewed: true },
        'zh-Hans': { t: "尺寸", reviewed: 'bt' },
    },
    'label.knobDensity': {
        en: { t: "Density" },
        fr: { t: "Densité", reviewed: true },
        'zh-Hans': { t: "密度", reviewed: 'bt' },
    },
    'label.knobPosition': {
        en: { t: "Position" },
        fr: { t: "Position", sameAsEn: true, reviewed: true },
        'zh-Hans': { t: "位置", reviewed: 'bt' },
    },
    'label.knobScan': {
        en: { t: "Scan" },
        fr: { t: "Balayage", reviewed: true },
        'zh-Hans': { t: "扫描", reviewed: 'bt' },
    },
    'label.toggleFreeze': {
        en: { t: "Freeze" },
        fr: { t: "Gel", reviewed: true },
        'zh-Hans': { t: "冻结", reviewed: 'bt' },
    },
    'label.groupWindow': {
        en: { t: "Window" },
        fr: { t: "Fenêtre", reviewed: true },
        'zh-Hans': { t: "窗口", reviewed: 'bt' },
    },
    'label.knobShape': {
        en: { t: "Shape" },
        fr: { t: "Forme", reviewed: true },
        'zh-Hans': { t: "形状", reviewed: 'bt' },
    },
    'label.knobTaper': {
        en: { t: "Taper" },
        fr: { t: "Fondu", reviewed: true },
        'zh-Hans': { t: "渐变", reviewed: 'bt' },
    },
    'label.knobTilt': {
        en: { t: "Tilt" },
        fr: { t: "Inclinaison", reviewed: false },
        'zh-Hans': { t: "倾斜", reviewed: 'mt' },
    },
    'label.groupSpray': {
        en: { t: "Spray & Scatter" },
        fr: { t: "Dispersions", reviewed: true },
        'zh-Hans': { t: "散布", reviewed: 'bt' },
    },
    'label.knobPitchSpray': {
        en: { t: "Pitch Spray" },
        fr: { t: "Dispersion hauteur", reviewed: true },
        'zh-Hans': { t: "音高散布", reviewed: 'bt' },
    },
    'label.knobPosSpray': {
        en: { t: "Pos Spray" },
        fr: { t: "Dispersion position", reviewed: true },
        'zh-Hans': { t: "位置散布", reviewed: 'bt' },
    },
    'label.knobScatter': {
        en: { t: "Scatter" },
        fr: { t: "Dispersion", reviewed: true },
        'zh-Hans': { t: "时间散布",
                     termNote: "this control randomises grain TIMING; the three Spray knobs beside it already carry the bare glossary root as their tail morpheme, and the bare root is the group heading directly above",
                     reviewed: 'bt' },
    },
    'label.knobGrainPitch': {
        en: { t: "Grain Pitch" },
        fr: { t: "Hauteur du grain", reviewed: true },
        'zh-Hans': { t: "颗粒音高", reviewed: 'bt' },
    },
    'label.knobPanSpray': {
        en: { t: "Pan Spray" },
        fr: { t: "Dispersion stéréo", reviewed: true },
        'zh-Hans': { t: "声像散布", reviewed: 'bt' },
    },
    'label.knobVelDensity': {
        en: { t: "Vel→Density" },
        fr: { t: "Vél.→Densité", reviewed: true },
        'zh-Hans': { t: "力度→密度", reviewed: 'bt' },
    },
    'label.knobSkip': {
        en: { t: "Skip" },
        fr: { t: "Omission", reviewed: false },
        'zh-Hans': { t: "跳过", reviewed: 'mt' },
    },
    // ── v2.0.0: Grain Mode + the Pulsar group ──────────────────────────────
    'label.knobMode': {
        en: { t: "Mode" },
        fr: { t: "Mode", sameAsEn: true, reviewed: false },
        'zh-Hans': { t: "模式", reviewed: 'mt' },
    },
    'label.groupPulsar': {
        en: { t: "Pulsar" },
        fr: { t: "Pulsar", sameAsEn: true, reviewed: false },
        'zh-Hans': { t: "脉冲星", reviewed: 'mt' },
    },
    'label.knobFormant': {
        en: { t: "Formant" },
        fr: { t: "Formant", sameAsEn: true, reviewed: false },
        'zh-Hans': { t: "共振峰", reviewed: 'mt' },
    },
    'label.knobFmDepth': {
        en: { t: "FM Depth" },
        fr: { t: "Prof. FM", reviewed: false },
        'zh-Hans': { t: "调频深度", reviewed: 'mt' },
    },
    'label.knobFmRatio': {
        en: { t: "FM Ratio" },
        fr: { t: "Ratio FM", reviewed: false },
        'zh-Hans': { t: "调频比率", reviewed: 'mt' },
    },
    'label.knobGlisson': {
        en: { t: "Glisson" },
        fr: { t: "Glisson", sameAsEn: true, reviewed: false },
        'zh-Hans': { t: "滑奏", reviewed: 'mt' },
    },
    'label.knobPulsaret': {
        en: { t: "Pulsaret" },
        fr: { t: "Pulsaret", sameAsEn: true, reviewed: false },
        'zh-Hans': { t: "脉冲子", reviewed: 'mt' },
    },
    'label.knobMask': {
        en: { t: "Mask" },
        fr: { t: "Masque", reviewed: false },
        'zh-Hans': { t: "屏蔽", reviewed: 'mt' },
    },
    'label.groupEnv': {
        en: { t: "Amplitude Envelope" },
        fr: { t: "Enveloppe d’amplitude", reviewed: true },
        'zh-Hans': { t: "振幅包络", reviewed: 'bt' },
    },
    'label.toggleAdsr': {
        en: { t: "ADSR" },
        fr: { t: "ADSR", sameAsEn: true, reviewed: true },
        'zh-Hans': { t: "ADSR", reviewed: 'bt' },
    },
    'label.knobAttack': {
        en: { t: "Attack" },
        fr: { t: "Attaque", reviewed: true },
        'zh-Hans': { t: "起音", reviewed: 'bt' },
    },
    'label.knobDecay': {
        en: { t: "Decay" },
        fr: { t: "Déclin", reviewed: true },
        'zh-Hans': { t: "衰减", reviewed: 'bt' },
    },
    'label.knobSustain': {
        en: { t: "Sustain" },
        fr: { t: "Maintien", reviewed: true },
        'zh-Hans': { t: "延音", reviewed: 'bt' },
    },
    'label.knobRelease': {
        en: { t: "Release" },
        fr: { t: "Relâchement", reviewed: true },
        'zh-Hans': { t: "释音", reviewed: 'bt' },
    },
    'label.groupOutput': {
        en: { t: "Output" },
        fr: { t: "Sortie", reviewed: true },
        'zh-Hans': { t: "输出", reviewed: 'bt' },
    },
    'label.knobLevel': {
        en: { t: "Level" },
        fr: { t: "Niveau", reviewed: true },
        'zh-Hans': { t: "电平", reviewed: 'bt' },
    },

    // ── On-screen keyboard ──────────────────────────────────────────────────
    'label.keyboard': {
        en: { t: "Play ·" },
        fr: { t: "Jouer ·", reviewed: true },
        'zh-Hans': { t: "播放 ·", reviewed: 'bt' },
    },
    'label.keyboardHint': {
        en: { t: "click the keys or use your computer keyboard (A\u200aS\u200aD\u200aF\u200aG\u200aH\u200aJ\u200aK · W\u200aE\u200aT\u200aY\u200aU)" },
        fr: { t: "cliquez les touches ou utilisez le clavier de l’ordinateur (A\u200aS\u200aD\u200aF\u200aG\u200aH\u200aJ\u200aK · W\u200aE\u200aT\u200aY\u200aU)", reviewed: true },
        'zh-Hans': { t: "点击琴键或使用电脑键盘 (A S D F G H J K · W E T Y U)", reviewed: 'bt' },
    },
    'aria.keyboard': {
        en: { t: "On-screen keyboard" },
        fr: { t: "Clavier à l’écran", reviewed: true },
        'zh-Hans': { t: "屏幕键盘", reviewed: 'bt' },
    },

    // ── Drop / load status, written from script through setLabel() ──────────
    'toast.loading': {
        en: { t: "Loading {name}…" },
        fr: { t: "Chargement de {name}…", reviewed: true },
        'zh-Hans': { t: "正在载入 {name}…", reviewed: 'bt' },
    },
    'toast.dropStartFailed': {
        en: { t: "Drop session start failed" },
        fr: { t: "Échec du démarrage du dépôt", reviewed: true },
        'zh-Hans': { t: "拖放会话启动失败", reviewed: 'bt' },
    },
    'toast.transferFailed': {
        en: { t: "File transfer failed" },
        fr: { t: "Échec du transfert du fichier", reviewed: true },
        'zh-Hans': { t: "文件传输失败", reviewed: 'bt' },
    },
    'toast.commitFailed': {
        en: { t: "File load failed at commit" },
        fr: { t: "Échec du chargement du fichier à la validation", reviewed: true },
        'zh-Hans': { t: "提交时文件载入失败", reviewed: 'bt' },
    },
    'toast.dropFailed': {
        en: { t: "Drop failed: {error}" },
        fr: { t: "Échec du dépôt\u00a0: {error}", reviewed: true },
        'zh-Hans': { t: "拖放失败：{error}", reviewed: 'bt' },
    },
    'toast.dropFolder': {
        en: { t: "Drop a single audio file, not a folder" },
        fr: { t: "Déposez un seul fichier audio, pas un dossier", reviewed: true },
        'zh-Hans': { t: "请拖入单个音频文件，而不是文件夹", reviewed: 'bt' },
    },
    'toast.dropFileType': {
        en: { t: "Drop a .wav / .aif / .aiff file" },
        fr: { t: "Déposez un fichier .wav / .aif / .aiff", reviewed: true },
        'zh-Hans': { t: "请拖入 .wav / .aif / .aiff 文件", reviewed: 'bt' },
    },
    'toast.loadFailed': {
        en: { t: "Load failed" },
        fr: { t: "Échec du chargement", reviewed: true },
        'zh-Hans': { t: "载入失败", reviewed: 'bt' },
    },
    'toast.sourceMissing': {
        en: { t: "Couldn't restore {name} — using the default source" },
        fr: { t: "Impossible de restaurer {name} — source par défaut utilisée", reviewed: false },
        'zh-Hans': { t: "无法恢复 {name} — 已改用默认源", reviewed: 'mt' },
    },
    'label.sourceTruncated': {
        en: { t: "{name} — truncated to 10 s" },
        fr: { t: "{name} — rogné à 10\u00a0s", reviewed: true },
        'zh-Hans': { t: "{name} — 已截断到 10 秒", reviewed: 'bt' },
    },
    'label.sourceLoaded': {
        en: { t: "{name} loaded" },
        fr: { t: "{name} chargé", reviewed: true },
        'zh-Hans': { t: "已载入 {name}", reviewed: 'bt' },
    },

    // ── Lesson captions. Chosen by a click, so never the resting string — written
    // raw they would be stranded in whichever language the button was pressed in. ────
    'label.captionSingleGrain': {
        en: { t: "Single Grain — one long grain fired slowly. Density at the floor keeps grains separated: hear a single slice on its own, the atom of granular synthesis." },
        fr: { t: "Grain unique — un seul grain long déclenché lentement. La densité au plancher garde les grains séparés\u00a0: écoutez une tranche seule, l’atome de la synthèse granulaire.", reviewed: true },
        'zh-Hans': { t: "单颗粒 — 一个长颗粒被缓慢触发。密度压到底让颗粒彼此分开：单独听一个切片，颗粒合成的原子。", reviewed: 'bt' },
    },
    'label.captionPitchedBuzz': {
        en: { t: "Pitched Buzz — tiny grains fired fast and in sync. Their rate becomes an audible pitch (a comb): granular can make tone, not just texture." },
        fr: { t: "Bourdon harmonique — grains minuscules, déclenchés vite et en phase. Leur cadence devient une hauteur audible (un peigne)\u00a0: le granulaire peut faire du timbre, pas que de la texture.", reviewed: true },
        'zh-Hans': { t: "有音高嗡鸣 — 微小的颗粒被快速且同步地触发。它们的速率变成可听的音高（一个梳状谱）：颗粒合成能做出音色，而不只是纹理。", reviewed: 'bt' },
    },
    'label.captionFragments': {
        en: { t: "Fragments — medium grains, sparse. You still recognise chunks of the source: the middle ground between one grain and a smooth cloud." },
        fr: { t: "Fragments — grains moyens, clairsemés. Vous reconnaissez encore des morceaux de la source\u00a0: le terrain intermédiaire entre un grain isolé et un nuage lisse.", reviewed: true },
        'zh-Hans': { t: "碎片 — 中等尺寸的颗粒，稀疏。您仍能认出源的片段：介于单个颗粒与平滑云团之间的中间地带。", reviewed: 'bt' },
    },
    'label.captionSmoothCloud': {
        en: { t: "Smooth Cloud — many overlapping Hann grains fuse into one continuous, glassy texture. Overlap-add at work: size × density well above 1." },
        fr: { t: "Nuage lisse — de nombreux grains Hann superposés fusionnent en une texture continue et vitreuse. La sommation par recouvrement à l’œuvre\u00a0: taille × densité bien au-dessus de 1.", reviewed: true },
        'zh-Hans': { t: "平滑云团 — 大量重叠的 Hann 颗粒融成一片连续而有玻璃质感的纹理。重叠相加在发挥作用：尺寸 × 密度远大于 1。", reviewed: 'bt' },
    },
    'label.captionFrozenPad': {
        en: { t: "Frozen Pad — Freeze pins the read head; Pitch Spray shimmers the frozen instant into a sustained, evolving pad that never moves through the source." },
        fr: { t: "Nappe gelée — Gel fige la tête de lecture\u00a0; la dispersion de hauteur fait scintiller l’instant gelé en une nappe soutenue et évolutive qui n’avance jamais dans la source.", reviewed: true },
        'zh-Hans': { t: "冻结铺垫 — 冻结把读取头钉住；音高散布让这个冻结的瞬间闪烁成一片持续演化、却从不在源中前进的铺垫。", reviewed: 'bt' },
    },
    'label.captionAsyncCloud': {
        en: { t: "Asynchronous Cloud — high Scatter randomises grain timing. The pitched comb dissolves and the spectrum smears into broadband noise: the async end of the axis." },
        fr: { t: "Nuage asynchrone — une forte dispersion déclenche les grains au hasard. Le peigne harmonique se dissout et le spectre s’étale en bruit large bande\u00a0: l’extrémité asynchrone de l’axe.", reviewed: true },
        'zh-Hans': { t: "异步云团 — 强烈的时间散布让颗粒的触发时刻随机化。有音高的梳状谱溶解，频谱抹成宽带噪声：这条轴异步的一端。", reviewed: 'bt' },
    },
    'label.captionGranularFire': {
        en: { t: "Granular Fire — the worked example on the crackling-fire recording. A lively grain/spray set turns a field recording into a moving granular bed." },
        fr: { t: "Feu granulaire — l’exemple travaillé sur l’enregistrement de feu crépitant. Un réglage vif de grain et de dispersion transforme un enregistrement de terrain en un lit granulaire mouvant.", reviewed: true },
        'zh-Hans': { t: "颗粒之火 — 以噼啪作响的火焰录音做的示范。一组灵动的颗粒与散布设置，把一段实地录音变成流动的颗粒声床。",
                     termNote: "the glossary root reads Fire as the verb (to trigger); on this page it is the flame in the crackling-fire recording",
                     reviewed: 'bt' },
    },
    'label.captionRectClick': {
        en: { t: "Rect Click — the rough end of the lesson: a rectangular window is flat with only a 1\u00a0ms guard at each edge, so every grain starts and stops abruptly. Sparse grains let each hard edge stand alone. Compare with Hann to hear why windows matter." },
        fr: { t: "Clic rectangulaire — l’extrémité rugueuse de la leçon\u00a0: une fenêtre rectangulaire est plate avec seulement 1\u00a0ms de garde à chaque bord, donc chaque grain démarre et s’arrête brutalement. Des grains clairsemés laissent chaque bord dur isolé. Comparez avec Hann pour entendre pourquoi les fenêtres comptent.", reviewed: true },
        'zh-Hans': { t: "矩形击声 — 这堂课粗糙的一端：矩形窗是平顶的，两端各只有 1 ms 的保护，所以每个颗粒都突兀地开始和结束。稀疏的颗粒让每一个生硬的边缘独自呈现。和 Hann 比一比，就能听出窗口为什么重要。", reviewed: 'bt' },
    },
    // v2.0.0 captions, MEASURED NOWRAP on the live #tourCaption (846px box):
    // Pulsar Vowel en 736.3 / fr 819.4 / zh 660.5; Subharmonic Mask en 721.1 /
    // fr 816.3 / zh 619.2. The first French drafts were 840.5 and 874.7 (the
    // second wrapped and moved the rack 13.2px in French only).
    'label.captionPulsarVowel': {
        en: { t: "Pulsar Vowel — sine pulsarets at Formant 5×. The key sets the pitch and the formant follows at that ratio: a buzzy, vowel-like tone. Turn Formant to change the vowel." },
        fr: { t: "Voyelle pulsar — pulsarets sinusoïdaux à Formant 5×. La touche fixe la hauteur, le formant la suit à ce rapport\u00a0: un timbre bourdonnant de voyelle. Tournez Formant\u00a0: la voyelle change.", reviewed: false },
        'zh-Hans': { t: "脉冲星元音 — 正弦脉冲子，共振峰 5×。琴键决定音高，共振峰按此比例跟随：一种带嗡鸣、像元音的音色。转动共振峰来改变元音。", reviewed: 'mt' },
    },
    'label.captionSubharmonicMask': {
        en: { t: "Subharmonic Mask — Pulsar at Formant 3× with Mask 3: every third pulse is muted, adding a subharmonic an octave and a fifth below. Try Mask 2 for the octave." },
        fr: { t: "Masque sous-harmonique — Pulsar, Formant 3×, Masque 3\u00a0: une impulsion sur trois est coupée, d’où une sous-harmonique une octave et une quinte plus bas. Masque 2 donne l’octave.", reviewed: false },
        'zh-Hans': { t: "次谐波屏蔽 — Pulsar，共振峰 3×，屏蔽 3：每三个脉冲静音一个，加入低一个八度加五度的次谐波。试试屏蔽 2 得到低八度。", reviewed: 'mt' },
    },

    // ── v1.9.0: user presets + the sample library ───────────────────────────
    'label.groupPresets': {
        en: { t: "Presets" },
        fr: { t: "Préréglages", reviewed: false },
        'zh-Hans': { t: "预设", reviewed: 'mt' },
    },
    'label.presetSave': {
        en: { t: "Save" },
        fr: { t: "Enreg.", reviewed: false },
        'zh-Hans': { t: "保存", reviewed: 'mt' },
    },
    'label.presetSaveCancel': {
        en: { t: "Cancel" },
        fr: { t: "Annuler", reviewed: false },
        'zh-Hans': { t: "取消", reviewed: 'mt' },
    },
    'label.presetNamePlaceholder': {
        en: { t: "Preset name" },
        fr: { t: "Nom du préréglage", reviewed: false },
        'zh-Hans': { t: "预设名称", reviewed: 'mt' },
    },
    'label.presetNone': {
        en: { t: "No preset" },
        fr: { t: "Aucun préréglage", reviewed: false },
        'zh-Hans': { t: "无预设", reviewed: 'mt' },
    },
    'label.libraryEmpty': {
        en: { t: "Library is empty" },
        fr: { t: "Bibliothèque vide", reviewed: false },
        'zh-Hans': { t: "样本库为空", reviewed: 'mt' },
    },
    'label.libraryPlaceholder': {
        en: { t: "Sample library ({count})" },
        fr: { t: "Bibliothèque ({count})", reviewed: false },
        'zh-Hans': { t: "样本库（{count}）", reviewed: 'mt' },
    },
    'label.sampleLock': {
        en: { t: "Sample Lock" },
        fr: { t: "Verrou d’échantillon", reviewed: false },
        'zh-Hans': { t: "样本锁定", reviewed: 'mt' },
    },
    'aria.presetPrev': {
        en: { t: "Previous preset" },
        fr: { t: "Préréglage précédent", reviewed: false },
        'zh-Hans': { t: "上一个预设", reviewed: 'mt' },
    },
    'aria.presetNext': {
        en: { t: "Next preset" },
        fr: { t: "Préréglage suivant", reviewed: false },
        'zh-Hans': { t: "下一个预设", reviewed: 'mt' },
    },
    'aria.presetName': {
        en: { t: "Preset name" },
        fr: { t: "Nom du préréglage", reviewed: false },
        'zh-Hans': { t: "预设名称", reviewed: 'mt' },
    },
    'toast.presetSaved': {
        en: { t: "Saved {name}" },
        fr: { t: "{name} enregistré", reviewed: false },
        'zh-Hans': { t: "已保存 {name}", reviewed: 'mt' },
    },
    'toast.presetSaveFailed': {
        en: { t: "Couldn't save the preset" },
        fr: { t: "Impossible d’enregistrer le préréglage", reviewed: false },
        'zh-Hans': { t: "无法保存预设", reviewed: 'mt' },
    },
    'toast.presetLoadFailed': {
        en: { t: "Couldn't load {name}" },
        fr: { t: "Impossible de charger {name}", reviewed: false },
        'zh-Hans': { t: "无法载入 {name}", reviewed: 'mt' },
    },
    'toast.presetSampleMissing': {
        en: { t: "{name} isn't in the library — kept the current sample" },
        fr: { t: "{name} n’est pas dans la bibliothèque — échantillon actuel conservé", reviewed: false },
        'zh-Hans': { t: "样本库中没有 {name} — 已保留当前样本", reviewed: 'mt' },
    },
    'toast.presetDeleteConfirm': {
        en: { t: "Click × again to delete {name}" },
        fr: { t: "Cliquez encore sur × pour supprimer {name}", reviewed: false },
        'zh-Hans': { t: "再次点击 × 以删除 {name}", reviewed: 'mt' },
    },
    'toast.presetDeleted': {
        en: { t: "Deleted {name}" },
        fr: { t: "{name} supprimé", reviewed: false },
        'zh-Hans': { t: "已删除 {name}", reviewed: 'mt' },
    },
    'label.presetExport': {
        en: { t: "Export with sample…" },
        fr: { t: "Exporter avec l’échantillon…", reviewed: false },
        'zh-Hans': { t: "连同样本导出…", reviewed: 'mt' },
    },
    'label.presetImport': {
        en: { t: "Import preset…" },
        fr: { t: "Importer un préréglage…", reviewed: false },
        'zh-Hans': { t: "导入预设…", reviewed: 'mt' },
    },
    'toast.presetExported': {
        en: { t: "Exported {name} with its sample" },
        fr: { t: "{name} exporté avec son échantillon", reviewed: false },
        'zh-Hans': { t: "已连同样本导出 {name}", reviewed: 'mt' },
    },
    'toast.presetExportedNoSample': {
        en: { t: "Exported {name} (built-in sound, no sample to embed)" },
        fr: { t: "{name} exporté (son intégré, aucun échantillon à inclure)", reviewed: false },
        'zh-Hans': { t: "已导出 {name}（内置声音，无需嵌入样本）", reviewed: 'mt' },
    },
    'toast.presetExportFailed': {
        en: { t: "Couldn't export the preset" },
        fr: { t: "Impossible d’exporter le préréglage", reviewed: false },
        'zh-Hans': { t: "无法导出预设", reviewed: 'mt' },
    },
    'toast.presetImported': {
        en: { t: "Imported {name}" },
        fr: { t: "{name} importé", reviewed: false },
        'zh-Hans': { t: "已导入 {name}", reviewed: 'mt' },
    },
    'toast.presetImportRejected': {
        en: { t: "Imported {name}, but its embedded sample is damaged — not added to the library" },
        fr: { t: "{name} importé, mais son échantillon inclus est endommagé — non ajouté à la bibliothèque", reviewed: false },
        'zh-Hans': { t: "已导入 {name}，但其中嵌入的样本已损坏 — 未加入样本库", reviewed: 'mt' },
    },
    'toast.presetImportNotPreset': {
        en: { t: "That file isn't an O-simpleGrain preset" },
        fr: { t: "Ce fichier n’est pas un préréglage O-simpleGrain", reviewed: false },
        'zh-Hans': { t: "该文件不是 O-simpleGrain 预设", reviewed: 'mt' },
    },
    'toast.presetImportFailed': {
        en: { t: "Couldn't import the preset" },
        fr: { t: "Impossible d’importer le préréglage", reviewed: false },
        'zh-Hans': { t: "无法导入预设", reviewed: 'mt' },
    },
    'toast.libraryLoadFailed': {
        en: { t: "Couldn't load {name} from the library" },
        fr: { t: "Impossible de charger {name} depuis la bibliothèque", reviewed: false },
        'zh-Hans': { t: "无法从样本库载入 {name}", reviewed: 'mt' },
    },
    'toast.libraryRemoveConfirm': {
        en: { t: "Click × again to remove {name} from the library" },
        fr: { t: "Cliquez encore sur × pour retirer {name} de la bibliothèque", reviewed: false },
        'zh-Hans': { t: "再次点击 × 以从样本库移除 {name}", reviewed: 'mt' },
    },
    'toast.libraryRemoved': {
        en: { t: "Removed {name} from the library" },
        fr: { t: "{name} retiré de la bibliothèque", reviewed: false },
        'zh-Hans': { t: "已从样本库移除 {name}", reviewed: 'mt' },
    },
});

// ============================================================================
// I18N_EXEMPT — reasoned exclusions, never silence
//
// Every visible string the coverage scan finds must be a [data-i18n] element, a
// setLabel() call, or an entry HERE WITH A REASON. A bare skip list would let a
// missed label hide as a deliberate one.
//
// The strings are matched against the extractor's NORMALISED text, which
// collapses runs of whitespace — so the wordmark's hair spaces come back as
// plain spaces and the entry below is written that way. In the markup itself
// the character is still U+200A.
// ============================================================================

export const I18N_EXEMPT = [
    // The h1 splits the product name across two text nodes so the second half
    // can carry the green italic .title-accent. Both halves are the same
    // untranslatable name; keying either would translate half a wordmark.
    ['O – simple',
     'the product name, first half of the split wordmark in the page heading — a product name is never translated'],

    // CAUTION, and the reason this entry carries a longer note than its
    // neighbours: the second half of the wordmark is the bare word "Grain",
    // which is ALSO the Grain group heading and the "Grain Pitch" caption's
    // first word. Exemption matches on TEXT with no selector, so this entry
    // silently covers the group heading too. That heading carries its own
    // data-i18n key (label.groupGrain) and is translated; it is not relying on
    // this entry. Anyone adding a third bare "Grain" to this page must key it
    // deliberately — the coverage assertion will not catch a miss.
    ['Grain',
     'the product name, second half of the split wordmark — a product name is never translated. SCOPED to .title-accent, because it collides by text with the Grain group heading, which carries label.groupGrain of its own and localizes',
     '.title-accent'],

    // The two endonyms in the language selector. A language name is written in
    // its OWN language: a French speaker looking for their language looks for
    // "Français", not "French".
    ['English',  'endonym — a language name is never translated'],
    ['Français', 'endonym — a language name is never translated'],
    ["简体中文", 'endonym — a language name is never translated'],
];

// ============================================================================
// TIP_BINDINGS — [selector, key, wrapper?, vars?]
//
// The tip anchor IS the element the selector finds: this page authors its tips
// on the cell rather than on the knob inside it, so no closest(wrapper) walk is
// needed anywhere.
//
// Through v1.2.1 the anchors carried the tip KEY in their own data-tip
// attribute and js/app.js looked the copy up in a TIPS object. That cannot
// survive canon v2 — applyI18n WRITES data-tip as the tip BODY, so the key and
// the copy would fight over one attribute, and check-i18n assertion 3 requires
// index.html to carry zero data-tip literals. The fifteen knob cells and the
// two select cells are addressed by data-param, which MOVED up from the inner
// .knob div (nothing read it there — no JS, no CSS, no gate); the two toggles
// gained one; the four visualization cells and the readout strip gained an id;
// the lesson buttons (ten since v2.0.0) are addressed by the data-preset they already
// carried, which is the C++ preset name and is never localized.
//
// The selector on a knob cell must find the CELL, not the .knob inside it —
// the cell is the hover target and the box the tip is measured against. Only
// the cell carries data-param now, so there is no ambiguity to resolve by
// document order.
// ============================================================================

export const TIP_BINDINGS = [
    ['#gear-btn',                                    'gear-btn'],
    ['#lang-select',                                 'lang-select'],
    ['#help-toggle',                                 'help-toggle'],

    ['#vizCloudCell',                                'vizCloud'],
    ['#vizWaveCell',                                 'vizWave'],
    ['#vizScopeCell',                                'vizScope'],
    ['#vizSpectrumCell',                             'vizSpectrum'],
    ['#grainReadout',                                'readout'],

    ['#presetSelect',                                'presetSelect'],
    ['#presetSave',                                  'presetSave'],
    ['#presetDelete',                                'presetDelete'],
    ['#presetMore',                                  'presetMore'],
    ['#presetExport',                                'presetExport'],
    ['#presetImport',                                'presetImport'],
    ['#librarySelect',                               'librarySelect'],
    ['#libraryRemove',                               'libraryRemove'],
    ['#libraryReveal',                               'libraryReveal'],
    ['#sampleLock',                                  'sampleLock'],

    ['[data-param="sourceSample"]',                  'sourceSample'],
    ['#btnLoad',                                     'loadSource'],
    ['#source-drop-zone',                            'dropZone'],

    ['[data-param="grainSize"]',                     'grainSize'],
    ['[data-param="density"]',                       'density'],
    ['[data-param="position"]',                      'position'],
    ['[data-param="scan"]',                          'scan'],
    ['[data-param="freeze"]',                        'freeze'],

    ['[data-param="windowShape"]',                   'windowShape'],
    ['[data-param="windowTaper"]',                   'windowTaper'],
    ['[data-param="grainTilt"]',                     'grainTilt'],

    ['[data-param="grainMode"]',                     'grainMode'],          // v2.0.0
    ['[data-param="formant"]',                       'formant'],
    ['[data-param="fmDepth"]',                       'fmDepth'],
    ['[data-param="fmRatio"]',                       'fmRatio'],
    ['[data-param="glisson"]',                       'glisson'],
    ['[data-param="pulsaretSource"]',                'pulsaretSource'],
    ['[data-param="pulseMask"]',                     'pulseMask'],

    ['[data-param="pitchSpray"]',                    'pitchSpray'],
    ['[data-param="positionSpray"]',                 'positionSpray'],
    ['[data-param="scatter"]',                       'scatter'],
    ['[data-param="grainPitch"]',                    'grainPitch'],
    ['[data-param="panSpray"]',                      'panSpray'],
    ['[data-param="velToDensity"]',                  'velToDensity'],
    ['[data-param="grainSkip"]',                     'grainSkip'],

    ['[data-param="adsrEnabled"]',                   'adsrEnabled'],
    ['[data-param="ampAttack"]',                     'ampAttack'],
    ['[data-param="ampDecay"]',                      'ampDecay'],
    ['[data-param="ampSustain"]',                    'ampSustain'],
    ['[data-param="ampRelease"]',                    'ampRelease'],

    ['[data-param="outputLevel"]',                   'outputLevel'],

    ['.tour-btn[data-preset="Single Grain"]',        'lessonSingleGrain'],
    ['.tour-btn[data-preset="Pitched Buzz"]',        'lessonPitchedBuzz'],
    ['.tour-btn[data-preset="Fragments"]',           'lessonFragments'],
    ['.tour-btn[data-preset="Smooth Cloud"]',        'lessonSmoothCloud'],
    ['.tour-btn[data-preset="Frozen Pad"]',          'lessonFrozenPad'],
    ['.tour-btn[data-preset="Asynchronous Cloud"]',  'lessonAsyncCloud'],
    ['.tour-btn[data-preset="Granular Fire"]',       'lessonGranularFire'],
    ['.tour-btn[data-preset="Rect Click"]',          'lessonRectClick'],
    ['.tour-btn[data-preset="Pulsar Vowel"]',        'lessonPulsarVowel'],      // v2.0.0
    ['.tour-btn[data-preset="Subharmonic Mask"]',    'lessonSubharmonicMask'],  // v2.0.0
];

export function tr(key, lang, vars) {
    const entry = I18N[key];
    if (!entry) { console.warn(`i18n: missing key ${key}`); return { t: key, b: '' }; }
    const s = entry[lang] || entry.en;

    // A var VALUE that is itself an I18N key resolves to that key's localized
    // title; anything else is used literally. This plugin's composed strings
    // pass a dropped file's NAME and a browser error message, neither of which
    // is a key, so only the literal arm runs here today. The resolving arm is
    // what lets a plugin compose a localized name into a tip without pinning
    // TIP_BINDINGS — which is static data evaluated once — to the load-time
    // language. The canon is one shape across all 43 plugins; this function is
    // not trimmed per plugin.
    const resolve = (v) => {
        const nested = I18N[v];
        return nested ? String((nested[lang] || nested.en).t) : String(v);
    };

    const sub = (v) => vars
        ? String(v).replace(/\{(\w+)\}/g, (m, n) => (n in vars ? resolve(vars[n]) : m))
        : String(v);

    return { t: sub(s.t), b: sub(s.b) };
}
