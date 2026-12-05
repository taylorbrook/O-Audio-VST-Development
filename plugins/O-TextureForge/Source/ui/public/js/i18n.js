/*
   This file is part of O-TextureForge, an Ouaricon Audio plugin.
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
// i18n.js — O-TextureForge page labels and hover-help, English + French (v1.2.1)
//
// An ES module that EXPORTS ONLY. It must never self-execute: a bare top-level
// statement here throws out of module evaluation and takes every later
// initializer on the page with it (pattern_module_toplevel_init_tdz).
// scripts/check-i18n.js assertion 7 enforces it.
//
// FILENAME: no hyphen. juce_add_binary_data STRIPS hyphens rather than
// converting them to underscores, so a second file named i18n-fr.js would have
// to be reached as the symbol i18nfr_js (critical_binary_data_strips_hyphens).
// One combined file for both languages sidesteps the question entirely. The
// companion module beside this one is js/i18n_init.js — an UNDERSCORE, for the
// same reason: it embeds as i18n_init_js, where i18n-init.js would embed as
// the unreadable i18ninit_js.
//
// ── v1.2.1: FRENCH QA PASS (Stage N, 2026-08-31) ────────────────────────────
// Every fr entry read against its en and against scripts/i18n-fr-glossary.js.
// Changed: 17 of 41 entries (10 terminology/idiom, 13 typography, 7 grammar or
// agreement, 2 meaning — an entry can carry more than one). sameAsEn: kept 8,
// translated 0. termNote exemptions: 0 — no glossary term is contextually wrong
// on this page. Left as drafted: the rest, including both chrome tips and
// tip.midiMode. reviewed: false throughout — no native speaker yet.
//
// DECISIONS THE NEXT READER NEEDS:
//
// 1. "Disp. X" / "Disp. Y" KEPT, and the v1.2.0 defence below is CONFIRMED by
//    re-measurement, not inherited: at the shipping 900 x 600, in the hard
//    72 px `.knob-row .knob-label` box, the glossary root "Dispersion X" is
//    65.14 px and still WRAPS TO TWO LINES (the space before the axis letter is
//    the break opportunity), taking the label rect 10 px -> 20 px and its top
//    296 -> 291. "Disp. X" is 38.78 px on one line, "Disp. Y" 37.92. The
//    glossary keys 'scatter' -> *dispersion*; the abbreviation keeps that root.
//
// 2. "Taille grain" -> "Taille de grain", because the v1.2.0 width defence for
//    the abbreviation MEASURED BACKWARDS. It was written as if `.bottom-knobs`
//    were still `justify-content: space-around`, where any caption width moved
//    all five groups. v1.1.0 replaced that with a five-column grid at 1fr —
//    173.6 px per column, caption-independent, with its own negative control in
//    the stylesheet. Measured now: "Taille de grain" is 76.94 px on ONE line in
//    a 173.6 px column, 96.66 px of clearance, `overflow: visible`, no clip and
//    no wrap. The glossary root fits, so the glossary root is what ships.
//
// 3. "Fondu" -> "Fondu enchaîné" for CROSSFADE. *Fondu* alone is a fade; a
//    crossfade is *un fondu enchaîné*, which is what the body describes — grain
//    envelopes overlapping their neighbours. 80.73 px in the same 173.6 px
//    column. 'crossfade' is not yet a glossary key; reported so the list can
//    grow rather than settled here.
//
// 4. THE CAPTION AND ITS TIP TITLE MOVE TOGETHER. Two French names for one
//    control is a defect, so knob.grainSize/tip.grainSize and
//    knob.crossfade/tip.crossfade were changed as pairs. Same reason
//    aria.settings and tip.settings both read *Réglages*.
//
// 5. *nappe*, not *lit*, for "bed" (tip.energy, tip.grainDensity). *Lit* is a
//    literal calque; *nappe* is the French audio term for a sustained layer,
//    and the glossary already uses it for 'looped pad'.
//
// 6. The three MIDI option words stay ENGLISH inside the French body, unchanged
//    from v1.2.0 and for the same reason — see the note above tip.midiMode.
//
// 7. TYPOGRAPHY, 20 U+00A0 inserted, all inside fr string VALUES: before % (8),
//    before ; (6), before : (3), and between a number and its unit (3 — 500 ms,
//    +12 dB, {size} Mo). U+2019 apostrophes and the U+2212 minus were already
//    correct at v1.2.0; T1, T2 and T6 were clean at baseline. The lint went
//    19 findings -> 0 (`--strict` exit 0).
//
// ── v1.2.0: HOVER-HELP ARRIVES, AND IT NEEDED A RENDERER AS WELL AS COPY ────
//
// Through v1.1.0 I18N and TIP_BINDINGS were both empty, which was this
// plugin's correct state rather than a gap: v1.0.2 carried no data-tip, no
// data-tooltip and not even a stray native title=, so there was no tooltip copy
// to MOVE and none was invented.
//
// v1.2.0 authors it: 12 parameter tips — one per dumped parameter, and every
// one of the twelve has a control on this page — plus 2 chrome tips, 14 in all.
//
// AUTHORING THE COPY WAS NOT THE WHOLE JOB. Canon v2's applyI18n() writes
// data-tip-title and data-tip ATTRIBUTES onto the anchors named in
// TIP_BINDINGS and stops there. The code that reads those attributes and paints
// a surface is per-plugin, and on this page it did not exist: id="tooltip" 0,
// .tooltip { 0, closest("[data-tip]") 0. Binding 14 entries with no renderer
// ships 14 invisible strings past three green gates — check-i18n reads the
// table statically, check-ui-labels has no tooltip awareness at all, and
// boot-all-uis counts aria-label and title, never data-tip. The renderer lives
// in js/i18n_init.js beside the canon (NOT in src/app.js, which webpack
// bundles), its surface is in index.html and its styling is in the stylesheet.
// tests/ui_tip_render_check.js is the gate that can see it paint.
//
// COPY IS textContent ON EVERY PATH — never innerHTML. check-i18n assertion 9
// rejects any innerHTML reference here and any string literal containing an
// angle bracket, so machine-drafted French cannot open a markup path. Three of
// the JS strings converted in this version USED to be written with innerHTML,
// into an element that also held a fleuron glyph; the markup is now authored
// once in index.html and only the text node is keyed. See LABELS below.
//
// ALL FRENCH IS MACHINE-DRAFTED AND FLAGGED `reviewed: false`. No native
// speaker has read it. `node scripts/check-i18n.js` prints the worklist.
// ============================================================================

export const LANGUAGES = ['en', 'fr', 'zh-Hans'];

// ============================================================================
// I18N — hover-help copy (v1.2.0). {en:{t, b}, fr:{t, b, reviewed}}.
//
// `t` is the TITLE — the control's own caption as the page shows it, so the tip
// names the thing the pointer is on rather than the automation lane's spelling.
// Three of the twelve differ from the parameter's display name and the CAPTION
// wins each time: GRAIN_DENSITY is "Grain Density" in the host and "Density" on
// the page, OUTPUT_GAIN is "Output Gain" and "Gain", and the French Scatter X/Y
// captions were shortened to "Disp. X" / "Disp. Y" in v1.1.0 against a measured
// 72 px box (see LABELS below).
//
// `b` is the BODY: what the control does, when to reach for it, ending with the
// range and its unit. Three sentences at most — this is a tooltip, not a manual.
//
// ── WHERE EVERY RANGE CAME FROM, AND THE THREE THAT COULD NOT COME FROM THE
//    PAGE ───────────────────────────────────────────────────────────────────
//
// The rule for this stage is that where the dump's `label` column is empty the
// range is phrased from the PAGE'S OWN formatter, never invented. Eight of the
// twelve resolve that way: fmtPercent at Source/ui/src/app.js:659 is
// `(n) => Math.round(n * 100) + '%'`, so ENERGY, BRIGHTNESS, TEXTURE, POSITION,
// SCATTER_X, SCATTER_Y, VARIATION and CROSSFADE all read 0-100% on screen
// whatever their C++ range is. CROSSFADE's own dump label is "%" and agrees.
//
// THREE OF THEM HAVE NO PAGE FORMATTER TO READ, because their formatter returns
// the EMPTY STRING: src/app.js:705, :706 and :708 pass `(n) => ''` for
// grainSize, grainDensity and outputGain, so those three .knob-value nodes
// render BLANK the moment setupKnob's initial updateDisplay() runs — measured
// in the harness, not reasoned, and present since v1.0.0. The static markup
// fallbacks in index.html (50ms, 8, 0 dB) are erased by that first write and no
// user ever sees them. Their ranges here therefore come from the PARAMETER
// DUMP, which is authoritative and which carries real units for two of the
// three: GRAIN_SIZE 10..500 with label "ms", OUTPUT_GAIN -60..+12 with label
// "dB", GRAIN_DENSITY an AudioParameterInt 1..64 with no label (the word
// "grains" is the page's own noun for what it counts, not an invented unit).
//
// REPORTED, NOT FIXED. Repairing those three formatters means editing
// Source/ui/src/app.js and rebuilding app.bundle.js, which is a webpack rebuild
// inside a hover-help commit — out of this stage's scope and a 220 KB
// unreviewable diff. It also makes the two I18N_EXEMPT entries below ("50ms",
// "0 dB") describe something real for the first time; their v1.1.0 reasons say
// those nodes are "written by src/app.js", and they are not written at all.
//
// ── FRENCH CONVENTION ───────────────────────────────────────────────────────
//
// A tooltip body is PROSE and takes French convention: a space before %, U+2212
// for the minus sign in -60 dB, and a decimal COMMA — settled repo-wide on
// 2026-08-30. No entry below happens to carry a decimal, so the comma does not
// appear; the rule is recorded so the next editor does not reopen it. The
// READOUT nodes keep their point, because D-03 exempts the readout NODE and
// that has not moved: a body and its readout spell a number differently on
// purpose, one being prose and the other a machine-formatted value.
//
// ALL FRENCH IS MACHINE-DRAFTED, every entry `reviewed: false`.
// ============================================================================

export const I18N = Object.freeze({

    // ── The six macro knobs, right panel ────────────────────────────────────
    // Each biases the KD-tree query in descriptor space. The three timbral ones
    // name the descriptor they steer, because that is what makes the difference
    // between them legible: GrainMetadata.h:45-47 maps BRIGHTNESS_DIM to
    // spectral centroid, TEXTURE_DIM to spectral flatness and ENERGY_DIM to RMS.
    'tip.energy': {
        en: { t: 'Energy',
              b: 'Biases the grain search toward louder or quieter material, matching each grain’s RMS energy. Turn it down for a hushed bed, up for the most forceful moments in the corpus. 0 to 100%.' },
        fr: { t: 'Énergie',
              b: 'Oriente la recherche de grains vers un matériau plus fort ou plus faible, selon l’énergie RMS de chaque grain. Baissez-le pour une nappe feutrée, montez-le pour les moments les plus puissants du corpus. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '能量',
              b: '让颗粒搜索偏向更响或更轻的素材，依据每个颗粒的 RMS 能量。调低可得到安静的铺底，调高则取语料库中最有力的时刻。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.brightness': {
        en: { t: 'Brightness',
              b: 'Biases the search toward darker or brighter grains, matching each grain’s spectral centroid. Low settings favour muffled, body-heavy material; high settings favour air and hiss. 0 to 100%.' },
        fr: { t: 'Brillance',
              b: 'Oriente la recherche vers des grains plus sombres ou plus clairs, selon le centroïde spectral de chaque grain. Les valeurs basses privilégient un matériau étouffé, riche en corps ; les valeurs hautes, l’air et le souffle. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '明亮度',
              b: '让搜索偏向更暗或更亮的颗粒，依据每个颗粒的频谱质心。低值偏向沉闷、以中低频为主的素材；高值偏向空气感和嘶声。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.texture': {
        en: { t: 'Texture',
              b: 'Biases the search between tonal and noisy grains, matching each grain’s spectral flatness. Low settings pick pitched, steady material; high settings pick breath, grit and noise. 0 to 100%.' },
        fr: { t: 'Texture', sameAsEn: true,
              b: 'Oriente la recherche entre des grains tonals et des grains bruités, selon la planéité spectrale de chaque grain. Les valeurs basses choisissent un matériau tenu, à hauteur définie ; les valeurs hautes, le souffle, la rugosité et le bruit. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '纹理',
              b: '让搜索在有调颗粒与噪声颗粒之间偏移，依据每个颗粒的频谱平坦度。低值挑出有音高的稳定素材；高值挑出气声、砂砾感和噪声。0 到 100%。',
              reviewed: 'bt' },
    },
    // The two scatter axes have their OWN entries rather than one shared one,
    // because they have their own knobs: the XY control here is the scatter map
    // itself, which is not a bound anchor (it is a canvas whose whole surface is
    // a click-to-select target, and a tip following the pointer across it would
    // sit on top of the thing being aimed at).
    'tip.scatterX': {
        en: { t: 'Scatter X',
              b: 'Moves the cursor horizontally across the scatter map and pulls grains from that region of the corpus. Drag on the map itself to move both axes at once. 0 to 100%.' },
        fr: { t: 'Disp. X',
              b: 'Déplace le curseur horizontalement sur la carte de dispersion et puise des grains dans cette zone du corpus. Faites glisser directement sur la carte pour déplacer les deux axes à la fois. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '散布 X',
              b: '让光标在散布图上水平移动，并从语料库的那个区域取用颗粒。直接在图上拖动可同时移动两个轴。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.scatterY': {
        en: { t: 'Scatter Y',
              b: 'Moves the cursor vertically across the scatter map and pulls grains from that region of the corpus. Drag on the map itself to move both axes at once. 0 to 100%.' },
        fr: { t: 'Disp. Y',
              b: 'Déplace le curseur verticalement sur la carte de dispersion et puise des grains dans cette zone du corpus. Faites glisser directement sur la carte pour déplacer les deux axes à la fois. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '散布 Y',
              b: '让光标在散布图上垂直移动，并从语料库的那个区域取用颗粒。直接在图上拖动可同时移动两个轴。0 到 100%。',
              reviewed: 'bt' },
    },
    'tip.variation': {
        en: { t: 'Variation',
              b: 'Randomises the search around the macro settings, so repeated grains are never quite the same. At 0 the same grain returns every time; raise it for a looser, more alive texture. 0 to 100%.' },
        fr: { t: 'Variation', sameAsEn: true,
              b: 'Rend la recherche aléatoire autour des réglages des macros, afin que les grains répétés ne soient jamais tout à fait identiques. À 0, le même grain revient à chaque fois ; montez-le pour une texture plus lâche et plus vivante. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '变化',
              b: '在宏观设定周围对搜索做随机化，使重复出现的颗粒永远不完全相同。为 0 时每次都返回同一个颗粒；调高可得到更松弛、更有生气的纹理。0 到 100%。',
              reviewed: 'bt' },
    },

    // ── The five bottom-strip knobs ─────────────────────────────────────────
    'tip.position': {
        en: { t: 'Position',
              b: 'Biases the search toward grains taken from a given point in the source recording. At 0 the texture draws on the opening; at the top of the range it draws on the end. 0 to 100%.' },
        fr: { t: 'Position', sameAsEn: true,
              b: 'Oriente la recherche vers des grains issus d’un point donné de l’enregistrement source. À 0, la texture puise au début ; en haut de la plage, à la fin. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '位置',
              b: '让搜索偏向取自源录音中某个位置的颗粒。为 0 时纹理取自开头；到范围顶端时取自结尾。0 到 100%。',
              reviewed: 'bt' },
    },
    // Range from the DUMP: this knob's readout is blank at runtime. See the
    // header. The dump's label column carries "ms" for GRAIN_SIZE.
    'tip.grainSize': {
        en: { t: 'Grain Size',
              b: 'Sets how long each grain plays. Short values granulate the source into a fine cloud; long values let recognisable fragments of the recording through. 10 to 500 ms.' },
        fr: { t: 'Taille de grain',
              b: 'Définit la durée de lecture de chaque grain. Les valeurs courtes granulent la source en un nuage fin ; les valeurs longues laissent passer des fragments reconnaissables de l’enregistrement. 10 à 500 ms.',
              reviewed: true },
    
        'zh-Hans': { t: '颗粒尺寸',
              b: '设定每个颗粒播放多久。短值把源素材颗粒化成细密的云；长值则让录音中可辨认的片段透出来。10 到 500 ms。',
              reviewed: 'bt' },
    },
    // Range from the DUMP (AudioParameterInt 1..64, no label). "grains" is the
    // page's own noun for what this counts, not an invented unit.
    'tip.grainDensity': {
        en: { t: 'Density',
              b: 'Sets how often new grains are fired in the drone mode, thinning the texture out or thickening it. Low values leave audible gaps; high values overlap into a continuous bed. 1 to 64 grains.' },
        fr: { t: 'Densité',
              b: 'Définit la fréquence de déclenchement de nouveaux grains en mode drone, ce qui éclaircit ou épaissit la texture. Les valeurs basses laissent des trous audibles ; les valeurs hautes font se recouvrir les grains en une nappe continue. 1 à 64 grains.',
              reviewed: true },
    
        'zh-Hans': { t: '密度',
              b: '设定在持续音模式下新颗粒被触发的频率，让纹理变稀或变密。低值会留下听得见的空隙；高值则重叠成一张连续的铺底。1 到 64 个颗粒。',
              reviewed: 'bt' },
    },
    'tip.crossfade': {
        en: { t: 'Crossfade',
              b: 'Shapes each grain’s envelope, from a narrow peak to a wide flat top that overlaps its neighbours. Raise it to smooth a grainy texture, lower it for rhythm and attack. 0 to 100%.' },
        fr: { t: 'Fondu enchaîné',
              b: 'Façonne l’enveloppe de chaque grain, d’un pic étroit à un plateau large qui recouvre ses voisins. Montez-le pour lisser une texture granuleuse, baissez-le pour le rythme et l’attaque. 0 à 100 %.',
              reviewed: true },
    
        'zh-Hans': { t: '交叉渐变',
              b: '塑造每个颗粒的包络，从窄峰到与相邻颗粒重叠的宽平顶。调高可让颗粒感的纹理变平滑，调低则换来节奏和起音。0 到 100%。',
              reviewed: 'bt' },
    },
    // Range from the DUMP (label "dB"); this readout is blank at runtime too.
    // U+2212 MINUS SIGN, not a hyphen, in both languages.
    'tip.gain': {
        en: { t: 'Gain',
              b: 'Trims the plugin’s output level after the grain cloud has been summed. Dense settings stack many grains at once, so pull it down if the output clips. −60 to +12 dB.' },
        fr: { t: 'Gain', sameAsEn: true,
              b: 'Ajuste le niveau de sortie du plugin après la somme du nuage de grains. Les réglages denses empilent de nombreux grains à la fois : baissez-le si la sortie écrête. −60 à +12 dB.',
              reviewed: true },
    
        'zh-Hans': { t: '增益',
              b: '在颗粒云求和之后微调插件的输出电平。密度高时会同时叠加许多颗粒，因此输出削波就把它拉下来。−60 到 +12 dB。',
              reviewed: 'bt' },
    },

    // ── v1.8.0: the grain-search controls ───────────────────────────────────
    // Four steerable descriptor weights (three in the macro panel's Weight
    // column, Timbre in the bottom strip) and the two pick controls. French is
    // machine-drafted (reviewed: false), Chinese authored at 'mt'.
    'tip.weightEnergy': {
        en: { t: 'Energy Weight',
              b: 'Sets how strongly the Energy knob steers the grain search. At 100% it pulls as it always has; lower lets the other qualities decide and 0% ignores loudness, higher lets loudness dominate. 0 to 400%.' },
        fr: { t: 'Poids de l’énergie',
              b: 'Règle la force avec laquelle le bouton Énergie oriente la recherche de grains. À 100 %, il agit comme toujours ; plus bas, les autres qualités décident et 0 % ignore le volume ; plus haut, le volume domine. 0 à 400 %.',
              reviewed: false },
        'zh-Hans': { t: '能量权重',
              b: '设定能量旋钮对颗粒搜索的引导强度。100% 时与以往相同；调低则让其他特性来决定，0% 完全忽略响度；调高则让响度占主导。0 到 400%。',
              reviewed: 'mt' },
    },
    'tip.weightBrightness': {
        en: { t: 'Brightness Weight',
              b: 'Sets how strongly the Brightness knob steers the grain search. At 100% it pulls as it always has; lower lets the other qualities decide and 0% ignores brightness, higher lets brightness dominate. 0 to 400%.' },
        fr: { t: 'Poids de la brillance',
              b: 'Règle la force avec laquelle le bouton Brillance oriente la recherche de grains. À 100 %, il agit comme toujours ; plus bas, les autres qualités décident et 0 % ignore la brillance ; plus haut, la brillance domine. 0 à 400 %.',
              reviewed: false },
        'zh-Hans': { t: '明亮度权重',
              b: '设定明亮度旋钮对颗粒搜索的引导强度。100% 时与以往相同；调低则让其他特性来决定，0% 完全忽略明亮度；调高则让明亮度占主导。0 到 400%。',
              reviewed: 'mt' },
    },
    'tip.weightTexture': {
        en: { t: 'Texture Weight',
              b: 'Sets how strongly the Texture knob steers the grain search. At 100% it pulls as it always has; lower lets the other qualities decide and 0% ignores noisiness, higher lets it dominate. 0 to 400%.' },
        fr: { t: 'Poids de la texture',
              b: 'Règle la force avec laquelle le bouton Texture oriente la recherche de grains. À 100 %, il agit comme toujours ; plus bas, les autres qualités décident et 0 % ignore le caractère bruité ; plus haut, il domine. 0 à 400 %.',
              reviewed: false },
        'zh-Hans': { t: '纹理权重',
              b: '设定纹理旋钮对颗粒搜索的引导强度。100% 时与以往相同；调低则让其他特性来决定，0% 完全忽略噪声感；调高则让它占主导。0 到 400%。',
              reviewed: 'mt' },
    },
    'tip.weightTimbre': {
        en: { t: 'Timbre Weight',
              b: 'Sets how much each grain’s overall timbre, the qualities no macro steers, counts in the search. Lower it to let the three macros choose on their own; raise it to stay near the corpus’s typical sound. 0 to 400%.' },
        fr: { t: 'Poids du timbre',
              b: 'Règle le poids du timbre global de chaque grain, les qualités qu’aucune macro n’oriente, dans la recherche. Baissez-le pour laisser les trois macros choisir seules ; montez-le pour rester près du son typique du corpus. 0 à 400 %.',
              reviewed: false },
        'zh-Hans': { t: '音色权重',
              b: '设定每个颗粒的整体音色（没有宏控引导的那些特性）在搜索中所占的分量。调低可让三个宏控单独决定；调高则贴近语料库的典型声音。0 到 400%。',
              reviewed: 'mt' },
    },
    // v1.9.0
    'tip.embed': {
        en: { t: 'Embed',
              b: 'Saves a lossless copy (FLAC) of the corpus inside the project, so it still opens on another computer or after the file moves. Up to 16 MB of FLAC, roughly two to three minutes of stereo audio; a larger corpus is not embedded. Off: only the file’s location is saved.' },
        fr: { t: 'Intégrer',
              b: 'Enregistre une copie sans perte (FLAC) du corpus dans le projet, pour qu’il s’ouvre encore sur un autre ordinateur ou après un déplacement du fichier. Jusqu’à 16 Mo de FLAC, soit environ deux à trois minutes d’audio stéréo ; un corpus plus volumineux n’est pas intégré. Désactivé : seul l’emplacement du fichier est enregistré.',
              reviewed: false },
        'zh-Hans': { t: '嵌入',
              b: '在工程内保存语料的无损副本（FLAC），这样换一台电脑或文件被移动后仍能打开。FLAC 最多 16 MB，约两到三分钟的立体声音频；更大的语料不会嵌入。关闭时只保存文件位置。',
              reviewed: 'mt' },
    },
    'tip.locate': {
        en: { t: 'Locate',
              b: 'Find the missing corpus file. The project remembers the audio itself, so the original is recognised wherever it now lives; choosing a different file loads it and says so.' },
        fr: { t: 'Localiser',
              b: 'Retrouvez le fichier du corpus manquant. Le projet mémorise l’audio lui-même : l’original est reconnu où qu’il se trouve désormais ; un autre fichier est chargé, avec un avertissement.',
              reviewed: false },
        'zh-Hans': { t: '定位',
              b: '找到缺失的语料文件。工程会记住音频本身，因此无论原文件现在在哪里都能识别；选择其他文件也会载入，并给出提示。',
              reviewed: 'mt' },
    },
    'tip.pickSpread': {
        en: { t: 'Pick Spread',
              b: 'Instead of always taking the single nearest grain, picks at random among the 16 nearest, favouring the closest. At 0 the nearest always wins; raise it to loosen a texture that keeps hammering one grain. 0 to 100%.' },
        fr: { t: 'Étal. du choix',
              b: 'Au lieu de toujours prendre le grain le plus proche, choisit de façon aléatoire parmi les 16 plus proches, en privilégiant les plus proches. À 0, le plus proche l’emporte toujours ; montez-le pour assouplir une texture qui martèle un seul grain. 0 à 100 %.',
              reviewed: false },
        'zh-Hans': { t: '选取扩散',
              b: '不再总是取最接近的那一个颗粒，而是在最接近的 16 个颗粒中随机选取，并偏向更接近的。为 0 时总是取最接近的；调高可让反复敲击同一颗粒的纹理松动。0 到 100%。',
              reviewed: 'mt' },
    },
    'tip.repeatAvoid': {
        en: { t: 'Avoid Repeats',
              b: 'Holds back grains that were just played, so one grain does not fire again and again. At 100% a grain never plays twice in a row while another candidate is near; the hold fades over the last eight picks. 0 to 100%.' },
        fr: { t: 'Éviter répét.',
              b: 'Écarte les grains qui viennent d’être joués, afin qu’un même grain ne revienne pas sans cesse. À 100 %, aucune répétition immédiate tant qu’un autre candidat est proche ; l’effet s’estompe sur les huit derniers choix. 0 à 100 %.',
              reviewed: false },
        'zh-Hans': { t: '避免重复',
              b: '暂时避开刚刚播放过的颗粒，使同一个颗粒不会一再触发。100% 时只要附近还有其他候选，颗粒就绝不会连续重复；这种避让会在最近八次选取中逐渐减弱。0 到 100%。',
              reviewed: 'mt' },
    },

    // ── The MIDI mode select ────────────────────────────────────────────────
    // The three option words stay ENGLISH inside the French body, deliberately
    // and against the general rule that prose naming an option is localized.
    // They are I18N_EXEMPT under D-01 arm 1 — byte-identical MIDI_MODE choice
    // strings — so they stay English ON THE PAGE in both languages. A French
    // body naming French option words would be pointing at captions the reader
    // cannot find in the dropdown two centimetres below the tip.
    'tip.midiMode': {
        en: { t: 'MIDI Mode',
              b: 'Chooses how the plugin answers MIDI. Pitch-Mapped transposes grains from the note played, Trigger + Modulate fires a grain per note and takes CC control, and Generative Drone runs on its own with no notes at all. Three settings.' },
        fr: { t: 'Mode MIDI',
              b: 'Choisit la façon dont le plugin répond au MIDI. Pitch-Mapped transpose les grains selon la note jouée, Trigger + Modulate déclenche un grain par note et accepte le contrôle CC, et Generative Drone tourne seul, sans aucune note. Trois réglages.',
              reviewed: true },
    
        'zh-Hans': { t: 'MIDI 模式',
              b: '选择插件如何响应 MIDI。Pitch-Mapped 按所弹音符移调颗粒，Trigger + Modulate 每个音符触发一个颗粒并接受 CC 控制，Generative Drone 则完全不需要音符自行运行。三个档位。',
              reviewed: 'bt' },
    },

    // ── Chrome ──────────────────────────────────────────────────────────────
    // The gear tip is what tells a user hover-help exists at all, so it must
    // describe ONLY what this popover actually contains: one row, the language
    // selector. This plugin has no hover-help on/off toggle, and a tip that
    // promised one would be a tip that lies.
    'tip.settings': {
        en: { t: 'Settings',
              b: 'Opens the settings panel. Nothing in it changes the sound or any saved parameter.' },
        fr: { t: 'Réglages',
              b: 'Ouvre le panneau de réglages. Rien ici ne modifie ni le son ni un paramètre enregistré.',
              reviewed: true },
    
        'zh-Hans': { t: '设置',
              b: '打开设置面板。其中任何内容都不会改变声音或任何已保存的参数。',
              reviewed: 'bt' },
    },
    // v1.4.0 — BOTH BODIES BELOW LOST AN ENUMERATION, in en and fr alike.
    //
    // The gear body counted the popover's controls and named the only one it
    // found. That stopped being true when v1.3.0 added the hover-help switch,
    // and no gate in this repo could see it: check-i18n assertion [16] REQUIRES
    // that switch to exist, keyed and bound, which is precisely what makes the
    // clause false.
    //
    // The language body ended by naming the selector's options in full. That was
    // true for exactly as long as the selector held two entries and became false
    // the moment this version added a third. Both are DELETIONS rather than
    // extensions: a body that lists a control's options has to be re-edited every
    // time the control grows, in every language, and it is that edit that gets
    // forgotten. The endonyms still live in I18N_EXEMPT below, because the
    // <option> texts themselves are never translated — the selector is now the
    // only place the list appears, and it is the one place it cannot go stale.
    // The superseded phrasings are in the CHANGELOG and deliberately not repeated
    // here, so a repo grep for either stays at zero.
    'tip.language': {
        en: { t: 'Language',
              b: 'Chooses the language of the captions and of this hover help. Value readouts stay in English. The choice is saved with the session, not with a preset.' },
        fr: { t: 'Langue',
              b: 'Choisit la langue des libellés et de ces infobulles. Les valeurs affichées restent en anglais. Le choix est enregistré avec la session, pas avec un préréglage.',
              reviewed: true },
    
        'zh-Hans': { t: '语言',
              b: '选择说明文字和这些悬停帮助所用的语言。数值读数保持英文。所选语言随会话保存，而不是随预设保存。',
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
// ── WHERE THE STRINGS CAME FROM ─────────────────────────────────────────────
//
// 21 of them are HTML text nodes, which is the orchestrator's measured LABEL
// count exactly. EIGHT MORE ARE JAVASCRIPT PROSE THAT NO SCANNER IN THIS REPO
// CAN SEE. The extractor reports this plugin at 0 js-prose, and that number is
// an artifact of two rules meeting: i18n-extract.js skips *.bundle.js
// (i18n-extract.js:444, correctly — a minified vendor bundle is not authored
// page code), and the AUTHORED controller lives at Source/ui/src/app.js,
// OUTSIDE the served UI root, so no scan reaches it either. The eight were
// found by reading the file. They are: two placeholder writes, a WebGL-failure
// message, two toast messages, a composed large-file warning and its two
// dialog buttons, and the UMAP cancel button. Every one is user-visible.
//
// ── THE D-01 TEST, ALL THREE ARMS ───────────────────────────────────────────
//
// ARM 1 exempts the three MIDI-mode options: they are the MIDI_MODE
// AudioParameterChoice option strings byte for byte. They carry a SECOND,
// independent reason recorded in I18N_EXEMPT — src/app.js rebuilds that option
// list from the backend on every propertiesChanged, so a data-i18n on those
// <option>s would be destroyed the first time C++ pushed its properties. A key
// there would be dead markup that LOOKS localized.
//
// ARM 2 exempts the two readout nodes, 50ms and 0 dB.
//
// ARM 3 needed one judgement and made one SPLIT. .scatter-placeholder held a
// fleuron glyph element AND a bare text node as siblings; applyLabel writes
// textContent, which would have deleted the glyph. The text now lives in its
// own .placeholder-text span and only that span is keyed (contract section 5).
// Every .knob-value is already a separate sibling of its .knob-label, so no
// other node on this page carries a caption and a number at once.
//
// ── GEOMETRY — MEASURED at the shipping 900 x 600, not reasoned ─────────────
//
// .bottom-knobs USED TO BE the tight place, and it is not any more. THROUGH
// v1.0.2 it was justify-content: space-around over five shrink-wrapped
// .bottom-knob-group columns, which divides the free space around items of
// whatever width they happen to have — so ANY change to any caption's width
// moved ALL FIVE GROUPS, in both directions, and a group is not a label and not
// inside one, so every one of them was an assertion-7 element.
//
// v1.1.0 REPLACED IT with a five-column grid at 1fr, pinned in the stylesheet
// with its reasoning and its negative control. Every group is 173.6 px whatever
// it contains, so no caption in either language can move anything, and a
// caption's only remaining constraint is its own content box (assertion 4).
//
// READ THAT TENSE CAREFULLY. v1.2.0's caption notes were written as if
// space-around were still live and defended an abbreviation on a width cost
// that no longer exists; v1.2.1 re-measured and applied the glossary root. The
// live constraint is the 173.6 px column, NOT the 38 px knob.
//
// The macro panel is a different box and its constraint IS still live:
// .knob-row .knob-label is a hard `width: 72px`, right-aligned, 9 px with 1 px
// of letter-spacing, `white-space: normal`. A caption over ~65 px wraps to two
// lines there — which is what keeps "Disp. X" from becoming "Dispersion X".
// The per-caption measurements are in the commit message.
// ============================================================================

export const LABELS = Object.freeze({

    // ── Header ──────────────────────────────────────────────────────────────
    // The h1 is NOT here: a product name is never translated. It is an
    // I18N_EXEMPT entry with that reason, so a genuinely missed label cannot
    // hide as a deliberate one.
    'label.tagline': {
        en: { t: 'Concatenative Texture Engine' },
        fr: { t: 'Moteur de texture concaténatif', reviewed: true },
     'zh-Hans': { t: '拼接式纹理引擎', reviewed: 'bt' }},

    // ── The scatter placeholder ─────────────────────────────────────────────
    // Three states of ONE element, written by src/app.js. Before v1.1.0 all
    // three were innerHTML writes that re-authored the fleuron glyph each time;
    // the glyph is now a permanent sibling span in the markup and these key
    // only the text.
    'placeholder.dropToBegin': {
        en: { t: 'Drop an audio file to begin' },
        fr: { t: 'Déposez un fichier audio pour commencer', reviewed: true },
     'zh-Hans': { t: '拖入一个音频文件即可开始', reviewed: 'bt' }},
    'placeholder.webglUnavailable': {
        en: { t: 'WebGL unavailable' },
        fr: { t: 'WebGL indisponible', reviewed: true },
     'zh-Hans': { t: 'WebGL 不可用', reviewed: 'bt' }},
    // Composed. {path} is the saved corpus path, substituted literally — it is
    // a filesystem path and resolves through trLabel's `resolve` arm to itself
    // because no LABELS key is spelled like a path.
    //
    // NO BRANCH AND NO INFLECTION (contract section 6). The path sits on its
    // OWN LINE rather than inside the sentence, and both sentences around it
    // read correctly whether that line is a 200-character path, a short one or
    // empty — so there is no count, no ternary and no second wording to choose
    // between. src/app.js first wrote `data.path || 'placeholder.unknownPath'`
    // inside the setLabel argument and carried a second entry here for the
    // fallback word; assertion 13 was right to reject it, and the condition it
    // guarded cannot fire in any case, because C++ reaches onCorpusMissing only
    // inside `else if (savedPath.isNotEmpty())` (PluginProcessor.cpp:294). Both
    // the branch and the fallback entry are gone.
    //
    // The line break is \n with white-space: pre-line on the span — never a
    // <br>, which assertion 9 would reject and which would need innerHTML to
    // render. Its own line is also what makes a long path legible inside the
    // 320 px box, with overflow-wrap: anywhere to break it.
    // v1.9.0: the three MISSING-corpus messages, one per reason the processor
    // latches. Each now points at the Locate button below it (action.locate).
    'placeholder.fileNotFound': {
        en: { t: 'File not found:\n{path}\nLocate it, or drop a new file.' },
        fr: { t: 'Fichier introuvable :\n{path}\nLocalisez-le ou déposez un nouveau fichier.', reviewed: false },
     'zh-Hans': { t: '找不到文件：\n{path}\n请定位该文件，或拖入一个新文件。', reviewed: 'mt' }},
    'placeholder.fileChanged': {
        en: { t: 'A different file is now at:\n{path}\nLocate the original, or drop a new file.' },
        fr: { t: 'Un autre fichier se trouve désormais à :\n{path}\nLocalisez l’original ou déposez un nouveau fichier.', reviewed: false },
     'zh-Hans': { t: '该位置现在是另一个文件：\n{path}\n请定位原文件，或拖入一个新文件。', reviewed: 'mt' }},
    'placeholder.fileUnreadable': {
        en: { t: 'Could not read:\n{path}\nLocate it, or drop a new file.' },
        fr: { t: 'Lecture impossible :\n{path}\nLocalisez-le ou déposez un nouveau fichier.', reviewed: false },
     'zh-Hans': { t: '无法读取：\n{path}\n请定位该文件，或拖入一个新文件。', reviewed: 'mt' }},
    'action.locate': {
        en: { t: 'Locate…' },
        fr: { t: 'Localiser…', reviewed: false },
     'zh-Hans': { t: '定位…', reviewed: 'mt' }},

    // ── Macro panel section captions ────────────────────────────────────────
    'section.timbralMacros': {
        en: { t: 'Timbral Macros' },
        fr: { t: 'Macros timbrales', reviewed: true },
     'zh-Hans': { t: '音色宏控', reviewed: 'bt' }},
    'section.scatterPosition': {
        en: { t: 'Scatter Position' },
        fr: { t: 'Position de dispersion', reviewed: true },
     'zh-Hans': { t: '散布位置', reviewed: 'bt' }},
    // v1.8.0: the head of the macro panel's Weight column.
    'section.weight': {
        en: { t: 'Weight' },
        fr: { t: 'Poids', reviewed: false },
     'zh-Hans': { t: '权重', reviewed: 'mt' }},

    // ── The six macro knobs ─────────────────────────────────────────────────
    // Every one is an AudioParameterFloat display name, not a choice option, so
    // D-01 arm 1 does not apply and they localize. Their .knob-value siblings
    // are the readouts and are untouched.
    'knob.energy':     { en: { t: 'Energy' },     fr: { t: 'Énergie',   reviewed: true } , 'zh-Hans': { t: '能量', reviewed: 'bt' }},
    'knob.brightness': { en: { t: 'Brightness' }, fr: { t: 'Brillance', reviewed: true } , 'zh-Hans': { t: '明亮度', reviewed: 'bt' }},
    // Identical in French. sameAsEn is REQUIRED here: check-i18n assertion 4
    // rejects a French entry that merely repeats the English unless the repeat
    // is declared deliberate, so an untranslated string cannot hide as a
    // coincidence.
    'knob.texture':    { en: { t: 'Texture' },    fr: { t: 'Texture',   reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '纹理', reviewed: 'bt' }},
    // MEASURED, not guessed. .knob-row .knob-label is a hard `width: 72px`
    // right-aligned box at 9 px with 1 px of letter-spacing. "Dispersion X" is
    // 65.14 px of text and still WRAPS TO TWO LINES in that box — the space
    // before the axis letter is a break opportunity and "Dispersion" alone
    // fills 65 of the 72 — taking the label's rect from 10 px tall to 20 and
    // its top from 296 to 291. The row is `height: 50px` with align-items
    // center, so nothing else moved, but a two-line caption beside a one-line
    // one is a defect the clip check cannot see.
    //
    // "Disp. X" keeps the section caption's root ("Position de dispersion")
    // and is the same abbreviation shape the two axes already have in English.
    'knob.scatterX':   { en: { t: 'Scatter X' },  fr: { t: 'Disp. X', reviewed: true } , 'zh-Hans': { t: '散布 X', reviewed: 'bt' }},
    'knob.scatterY':   { en: { t: 'Scatter Y' },  fr: { t: 'Disp. Y', reviewed: true } , 'zh-Hans': { t: '散布 Y', reviewed: 'bt' }},
    'knob.variation':  { en: { t: 'Variation' },  fr: { t: 'Variation', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '变化', reviewed: 'bt' }},

    // ── The five bottom-strip knobs ─────────────────────────────────────────
    // The tight row. See the GEOMETRY note above and the pin in the stylesheet.
    'knob.position':     { en: { t: 'Position' },   fr: { t: 'Position', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '位置', reviewed: 'bt' }},
    // "Grain Size" is GRAIN_SIZE's display name and "Taille de grain" is the
    // glossary ROOT for it. v1.2.0 shipped the abbreviation "Taille grain" on a
    // width argument that v1.1.0 had already made obsolete — see decision 2 in
    // the header. Re-measured at 900 x 600: 76.94 px on one line inside a
    // 173.6 px grid column. The root fits, so the root ships.
    'knob.grainSize':    { en: { t: 'Grain Size' }, fr: { t: 'Taille de grain', reviewed: true } , 'zh-Hans': { t: '颗粒尺寸', reviewed: 'bt' }},
    // The page caption is "Density"; the parameter is "Grain Density". The
    // caption is what is localized, because the caption is what is rendered.
    'knob.grainDensity': { en: { t: 'Density' },    fr: { t: 'Densité',  reviewed: true } , 'zh-Hans': { t: '密度', reviewed: 'bt' }},
    // "Fondu" alone is a FADE. A crossfade is *un fondu enchaîné*, and that is
    // what tip.crossfade's body describes. 80.73 px in the 173.6 px column.
    'knob.crossfade':    { en: { t: 'Crossfade' },  fr: { t: 'Fondu enchaîné', reviewed: true } , 'zh-Hans': { t: '交叉渐变', reviewed: 'bt' }},
    // The page caption is "Gain"; the parameter is "Output Gain". Spelled
    // identically in French, hence sameAsEn.
    'knob.gain':         { en: { t: 'Gain' },       fr: { t: 'Gain',     reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '增益', reviewed: 'bt' }},
    // v1.8.0: three more bottom-strip columns (108.5 px each in the 8-column grid).
    // "Étal." keeps the glossary root for spread (étalement); "répét." the root
    // for repeats.
    'knob.weightTimbre': { en: { t: 'Timbre Weight' }, fr: { t: 'Poids timbre', reviewed: false } , 'zh-Hans': { t: '音色权重', reviewed: 'mt' }},
    'knob.pickSpread':   { en: { t: 'Pick Spread' },   fr: { t: 'Étal. du choix', reviewed: false } , 'zh-Hans': { t: '选取扩散', reviewed: 'mt' }},
    'knob.repeatAvoid':  { en: { t: 'Avoid Repeats' }, fr: { t: 'Éviter répét.', reviewed: false } , 'zh-Hans': { t: '避免重复', reviewed: 'mt' }},

    // ── Bottom controls ─────────────────────────────────────────────────────
    // "MIDI Mode" is the MIDI_MODE parameter's DISPLAY NAME, not one of its
    // option strings, so arm 1 does not reach it — only the three options it
    // offers are exempt. MIDI stays uppercase and untranslated: it is a
    // protocol name.
    'label.midiMode': {
        en: { t: 'MIDI Mode' },
        fr: { t: 'Mode MIDI', reviewed: true },
     'zh-Hans': { t: 'MIDI 模式', reviewed: 'bt' }},
    // Used TWICE — on the drop zone in the markup, and by src/app.js when an
    // empty corpus arrives and the placeholder falls back to the same
    // invitation. One key rather than two copies of one sentence drifting
    // apart in two files.
    'label.dropZone': {
        en: { t: 'Drop audio file here' },
        fr: { t: 'Déposez un fichier audio ici', reviewed: true },
     'zh-Hans': { t: '把音频文件拖到这里', reviewed: 'bt' }},

    // ── Toasts and the large-file dialog, all written by src/app.js ─────────
    // "UMAP" and "PCA" are untranslated: both are algorithm names used in
    // French technical writing in their English acronym form, and UMAP is
    // already the visible caption of the progress row above.
    'toast.umapCancelled': {
        en: { t: 'UMAP cancelled — using PCA layout' },
        fr: { t: 'UMAP annulé — disposition PCA conservée', reviewed: true },
     'zh-Hans': { t: 'UMAP 已取消——改用 PCA 布局', reviewed: 'bt' }},
    // The FALLBACK only. When C++ supplies a reason it is shown verbatim and is
    // NOT localized — see the note in I18N_EXEMPT.
    'toast.loadFailed': {
        en: { t: 'Failed to load file' },
        fr: { t: 'Échec du chargement du fichier', reviewed: true },
     'zh-Hans': { t: '文件加载失败', reviewed: 'bt' }},
    // Composed. {size} is a number the caller has already formatted to one
    // decimal; it is a readout and is not translated (D-03). "MB" becomes "Mo",
    // which is the French unit symbol for megabyte and is a genuine
    // localization rather than a translation of prose.
    //
    // NO INFLECTION: the sentence reads correctly at any size, so there is no
    // plural to engineer (contract section 6).
    'dialog.largeFile': {
        en: { t: 'Large file: {size} MB. This may use significant memory.' },
        fr: { t: 'Fichier volumineux : {size} Mo. Cela peut consommer beaucoup de mémoire.', reviewed: true },
     'zh-Hans': { t: '大文件：{size} MB。这可能占用大量内存。', reviewed: 'bt' }},
    'dialog.loadAnyway': {
        en: { t: 'Load Anyway' },
        fr: { t: 'Charger quand même', reviewed: true },
     'zh-Hans': { t: '仍要载入', reviewed: 'bt' }},
    // Used twice: the large-file dialog's dismiss button and the UMAP progress
    // row's cancel button. Same word, same meaning, one key.
    'action.cancel': {
        en: { t: 'Cancel' },
        fr: { t: 'Annuler', reviewed: true },
     'zh-Hans': { t: '取消', reviewed: 'bt' }},

    // ── The settings popover (v1.1.0) ───────────────────────────────────────
    // ── v1.9.0: the corpus Embed toggle and its status line ────────────────
    // {size} is a READOUT (the embedded FLAC in MB, one decimal); the unit is
    // authored per language (Mo in French, as dialog.largeFile).
    'label.embed': {
        en: { t: 'Embed' },
        fr: { t: 'Intégrer', reviewed: false },
     'zh-Hans': { t: '嵌入', reviewed: 'mt' }},
    'embed.noCorpus': {
        en: { t: 'No corpus loaded' },
        fr: { t: 'Aucun corpus chargé', reviewed: false },
     'zh-Hans': { t: '未载入语料', reviewed: 'mt' }},
    'embed.resolving': {
        en: { t: 'Loading…' },
        fr: { t: 'Chargement…', reviewed: false },
     'zh-Hans': { t: '载入中…', reviewed: 'mt' }},
    'embed.off': {
        en: { t: 'Not saved in project' },
        fr: { t: 'Non enregistré dans le projet', reviewed: false },
     'zh-Hans': { t: '未存入工程', reviewed: 'mt' }},
    'embed.saved': {
        en: { t: 'In project · {size} MB' },
        fr: { t: 'Dans le projet · {size} Mo', reviewed: false },
     'zh-Hans': { t: '已存入工程 · {size} MB', reviewed: 'mt' }},
    'embed.fromCopy': {
        en: { t: 'Playing project copy · {size} MB' },
        fr: { t: 'Copie du projet · {size} Mo', reviewed: false },
     'zh-Hans': { t: '正在播放工程副本 · {size} MB', reviewed: 'mt' }},
    'embed.working': {
        en: { t: 'Embedding…' },
        fr: { t: 'Intégration…', reviewed: false },
     'zh-Hans': { t: '正在嵌入…', reviewed: 'mt' }},
    'embed.tooLarge': {
        en: { t: 'Too large to embed (> 16 MB)' },
        fr: { t: 'Trop volumineux (> 16 Mo)', reviewed: false },
     'zh-Hans': { t: '过大，无法嵌入（> 16 MB）', reviewed: 'mt' }},
    'embed.failed': {
        en: { t: 'File changed: cannot embed' },
        fr: { t: 'Fichier modifié : intégration impossible', reviewed: false },
     'zh-Hans': { t: '文件已更改，无法嵌入', reviewed: 'mt' }},
    'embed.missing': {
        en: { t: 'Corpus missing' },
        fr: { t: 'Corpus introuvable', reviewed: false },
     'zh-Hans': { t: '语料缺失', reviewed: 'mt' }},
    'toast.relinkMismatch': {
        en: { t: 'The located file is different audio from the one this project saved' },
        fr: { t: 'Le fichier localisé ne contient pas le même audio que celui enregistré dans le projet', reviewed: false },
     'zh-Hans': { t: '所定位的文件与工程保存的音频不同', reviewed: 'mt' }},

    'label.language': { en: { t: 'Language' }, fr: { t: 'Langue', reviewed: true } , 'zh-Hans': { t: '语言', reviewed: 'bt' }},

    // v1.3.0. All four renderings below are settled glossary ROOTS, copied
    // rather than authored: scripts/i18n-fr-glossary.js carries them as the
    // roots for 'hover help', 'on', 'off' and 'toggle hover help'. They take
    // the same review mark this file's other roots carry, and for the same
    // reason — they are not new machine output.
    'label.hoverHelp': { en: { t: 'Hover help' }, fr: { t: 'Infobulles', reviewed: true } , 'zh-Hans': { t: '悬停帮助', reviewed: 'bt' }},
    'ui.on':           { en: { t: 'On' },         fr: { t: 'Marche', reviewed: true } , 'zh-Hans': { t: '开', reviewed: 'bt' }},
    'ui.off':          { en: { t: 'Off' },        fr: { t: 'Arrêt',  reviewed: true } , 'zh-Hans': { t: '关', reviewed: 'bt' }},

    // ── Accessible names ────────────────────────────────────────────────────
    // Resolved through the same sweep via data-i18n-aria, so a screen reader
    // hears the language the page is showing.
    'aria.settings':   { en: { t: 'Settings' },           fr: { t: 'Réglages',              reviewed: true } , 'zh-Hans': { t: '设置', reviewed: 'bt' }},
    'aria.langSelect': { en: { t: 'Interface language' }, fr: { t: 'Langue de l’interface', reviewed: true } , 'zh-Hans': { t: '界面语言', reviewed: 'bt' }},
    'aria.helpToggle': { en: { t: 'Toggle hover help' }, fr: { t: 'Activer ou désactiver les infobulles', reviewed: true } , 'zh-Hans': { t: '开关悬停帮助', reviewed: 'bt' }},
});

// ============================================================================
// I18N_EXEMPT — reasoned exclusions, never silence
//
// Every visible string the coverage scan finds must be a [data-i18n] element, a
// setLabel() call, or an entry HERE WITH A REASON. A bare skip list would let a
// missed label hide as a deliberate one.
// ============================================================================

export const I18N_EXEMPT = [
    ['O-TextureForge',
     'the product display name in the h1 and in the document title — a product name is never translated. It is the plugin\'s registered PRODUCT_NAME in CMakeLists.txt:29'],

    // ── D-01 arm 1: the captions that ARE the option strings ────────────────
    //
    // TWO independent reasons, and the second is the stronger one. Byte-identity
    // with the MIDI_MODE options means a French caption would make the page and
    // the host automation lane disagree about the same setting. But even
    // setting that aside, these three <option> elements are DESTROYED AND
    // REBUILT from comboState.properties.choices by setupMidiMode() in
    // src/app.js the first time C++ pushes its properties — a data-i18n on them
    // would be dead markup that looks localized in the source and renders
    // English at runtime, which is worse than an honest exemption.
    ['Pitch-Mapped',
     'a MIDI_MODE AudioParameterChoice option string VERBATIM (PluginProcessor.cpp:137, StringArray {"Pitch-Mapped","Trigger + Modulate","Generative Drone"}) — D-01 arm 1; and the option element is rebuilt from the backend by setupMidiMode(), so a key on it could not survive'],
    ['Trigger + Modulate',
     'a MIDI_MODE option string VERBATIM (PluginProcessor.cpp:137) — D-01 arm 1; rebuilt from the backend by setupMidiMode()'],
    ['Generative Drone',
     'a MIDI_MODE option string VERBATIM (PluginProcessor.cpp:137) — D-01 arm 1; rebuilt from the backend by setupMidiMode()'],

    // ── D-01 arm 2 / arm 3: the readouts ────────────────────────────────────
    // Listed rather than left silent even though the extractor already classes
    // them READOUT and assertion 10 does not ask about them: an explicit entry
    // is what distinguishes a decision from an oversight when the next stage
    // reads this file.
    // CORRECTED in v1.2.0. Both reasons said these were "written by src/app.js";
    // they are not written at all. setupKnob is passed `(n) => ''` for grainSize,
    // grainDensity and outputGain (src/app.js:705, :706, :708), so the first
    // updateDisplay() ERASES the authored markup and all three readouts render
    // blank for the rest of the session — measured in the harness, and true
    // since v1.0.0. The exemption still stands on the same D-03 grounds: they
    // are a number and its unit in a readout node either way.
    ['50ms',
     'the GRAIN_SIZE .knob-value READOUT node — a number and its unit (D-03, arm 2), and a readout node is never a [data-i18n] element (arm 3). Authored in index.html and erased at init by an empty formatter (src/app.js:705); reported, not fixed, in the v1.2.0 commit message'],
    ['-6 dB',   // v1.5.1: was '0 dB' — the authored readout follows the new -6 dB default
     'the OUTPUT_GAIN .knob-value READOUT node — a number and its unit (D-03, arm 2), and a readout node is never a [data-i18n] element (arm 3). Authored in index.html and erased at init by an empty formatter (src/app.js:708); reported, not fixed, in the v1.2.0 commit message'],

    // ── Acronyms and proper nouns ───────────────────────────────────────────
    ['UMAP',
     'the algorithm name Uniform Manifold Approximation and Projection, used untranslated in French technical writing exactly as in English. It is also the .umap-progress-label caption, so translating it would rename a published algorithm on screen'],
    ['MIDI',
     'a protocol name — never translated, and it appears only inside label.midiMode, whose French keeps it verbatim'],
    ['PCA',
     'the algorithm name Principal Component Analysis, kept in its English acronym form for the same reason as UMAP and to match the UMAP caption beside it. It appears only inside toast.umapCancelled'],

    // ── C++-authored prose that reaches the page over the event bus ─────────
    ['Unsupported format: ',
     'authored in C++ at Source/dsp/CorpusLoader.cpp:102 and delivered to the page as an opaque `reason` string in the loadFailed event. The page cannot key a string it receives at runtime; localizing it means C++ emitting a KEY instead of a sentence, which changes the event payload contract. REPORTED, not fixed, in the v1.1.0 commit message. The page-side fallback for a missing reason IS localized (toast.loadFailed)'],

    // ── Endonyms ────────────────────────────────────────────────────────────
    ['English',  'endonym — a language name is never translated'],
    ['Français', 'endonym — a language name is never translated'],

    // ── Pictographs ─────────────────────────────────────────────────────────
    ['⚙', 'the GEAR SYMBOL U+2699 is the settings button\'s only content — a pictograph, not prose. Its meaning is carried by data-i18n-aria="aria.settings", which IS localized'],
    ['❧', 'the ROTATED FLORAL HEART BULLET U+2767, this plugin\'s fleuron. A decorative glyph used as the scatter placeholder\'s ornament and as the panel divider — not prose, and language-neutral'],
];

// ============================================================================
// TIP_BINDINGS — [selector, key] or [selector, key, wrapper] (v1.2.0)
//
// applyI18n() runs document.querySelector(selector), walks closest(wrapper)
// when a third element is given, and writes data-tip-title + data-tip onto
// whatever it lands on.
//
// ── "BIND TO THE IDS THE UI ALREADY USES" IS FALSE HERE, ON BOTH HALVES ─────
//
// T17 says to bind the ids the page already has. Eleven of these fourteen
// anchors carry NO id: the knobs are .knob[data-param="..."] divs, and the only
// ids on the whole page are #scatter-canvas, #cursor-overlay, #midi-mode,
// #drop-zone, #gear-btn, #settings-popover and #lang-select. So the selector
// half fails eleven times.
//
// The TARGET half fails on the same eleven, independently and for a different
// reason: a .knob is a 44 px circle (28 px in the bottom strip), and its label
// and its readout are SIBLINGS of it, not children. A tip bound to the circle
// alone would vanish the moment the pointer crossed onto the caption the user
// is reading. The wrapper walk puts the tip on the whole cell — .knob-row in
// the macro panel, .bottom-knob-group in the bottom strip — which is the area a
// pointer actually occupies.
//
// ── THE THREE THAT BIND BARE, AND WHY ───────────────────────────────────────
//
// #gear-btn and #lang-select bind BARE even though both sit inside
// .settings-cluster. A wrapper walk to that ancestor would make hovering the
// language selector resolve to the GEAR's tip, because .settings-cluster
// contains the gear AND the popover the selector lives in — the O-Comp trap.
//
// #midi-mode binds bare for the mirror-image reason: its only useful ancestor
// is .bottom-controls, which also holds #drop-zone, so a wrapper walk would put
// the MIDI tip over the drop zone as well.
//
// Every binding must land on a DISTINCT element; the render gate asserts that
// by node identity. applyI18n writes onto whatever a selector resolves to, so
// two bindings on one node mean the second silently overwrites the first while
// check-i18n reports both as bound.
// ============================================================================

export const TIP_BINDINGS = [
    // Macro panel — the cell is the label + knob + readout row.
    ['.knob[data-param="energy"]',       'tip.energy',       '.knob-row'],
    ['.knob[data-param="brightness"]',   'tip.brightness',   '.knob-row'],
    ['.knob[data-param="texture"]',      'tip.texture',      '.knob-row'],
    ['.knob[data-param="scatterX"]',     'tip.scatterX',     '.knob-row'],
    ['.knob[data-param="scatterY"]',     'tip.scatterY',     '.knob-row'],
    ['.knob[data-param="variation"]',    'tip.variation',    '.knob-row'],

    // v1.8.0: the Weight column — each cell is its own wrapper, nested inside
    // its macro's .knob-row, so the two tips land on distinct elements.
    ['.knob[data-param="weightEnergy"]',     'tip.weightEnergy',     '.weight-cell'],
    ['.knob[data-param="weightBrightness"]', 'tip.weightBrightness', '.weight-cell'],
    ['.knob[data-param="weightTexture"]',    'tip.weightTexture',    '.weight-cell'],

    // Bottom strip — the cell is the knob + caption + readout column.
    ['.knob[data-param="position"]',     'tip.position',     '.bottom-knob-group'],
    ['.knob[data-param="grainSize"]',    'tip.grainSize',    '.bottom-knob-group'],
    ['.knob[data-param="grainDensity"]', 'tip.grainDensity', '.bottom-knob-group'],
    ['.knob[data-param="crossfade"]',    'tip.crossfade',    '.bottom-knob-group'],
    ['.knob[data-param="weightTimbre"]', 'tip.weightTimbre', '.bottom-knob-group'],   // v1.8.0
    ['.knob[data-param="pickSpread"]',   'tip.pickSpread',   '.bottom-knob-group'],
    ['.knob[data-param="repeatAvoid"]',  'tip.repeatAvoid',  '.bottom-knob-group'],
    ['.knob[data-param="outputGain"]',   'tip.gain',         '.bottom-knob-group'],

    // Bare — see the header.
    ['#midi-mode',                       'tip.midiMode'],
    ['#gear-btn',                        'tip.settings'],
    ['#lang-select',                     'tip.language'],
    ['#tips-toggle',                     'tip.tipsToggle'],
    ['#embed-toggle',                    'tip.embed'],      // v1.9.0
    ['#locate-btn',                      'tip.locate'],     // v1.9.0
];

// The tooltip lookup. Returns {t, b} — never null, never a bare key without a
// console.warn saying so, because a silently-missing tip renders as an empty
// surface that looks like a positioning bug rather than a missing entry.
//
// Live as of v1.2.0: applyI18n() calls it once per TIP_BINDINGS row, on every
// language change. Through v1.1.0 the loop was empty and this function was
// exported unreferenced, so that the canon block stayed byte-identical to the
// other forty-two copies; nothing about its shape changed when the bodies
// arrived, which is what that arrangement was for.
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
