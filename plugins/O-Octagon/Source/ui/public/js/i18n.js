/*
   This file is part of O-Octagon, an Ouaricon Audio plugin.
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
// ── v1.12.0: SIMPLIFIED CHINESE (zh-Hans rollout Stage 3, 2026-09-04) ───────
//
// LANGUAGES is now ['en', 'fr', 'zh-Hans'] and all 187 entries — 59 in I18N,
// 128 in LABELS, 56 of those generated from seven templates — carry a zh-Hans
// value. 246 back-translation rows.
//
// THE ENTRY COUNT THIS FILE ACTUALLY HAS. The Stage-3 plan said "131 entries";
// that number is not reproducible against this file by any counting rule.
// The true figures, and the command that produces each:
//     187  entries      Object.keys(I18N).length + Object.keys(LABELS).length
//     138  source lines carrying a `reviewed:` marker  (187 minus the 56
//          template-generated entries, plus the 7 template lines that make them)
//     246  back-translation rows  (labels + tooltip titles + tooltip bodies)
// A gate written against 131 would have failed on a correct file. 246 is right.
//
// ── WHERE THE CHINESE CAME FROM, AND WHAT THE FLAG CLAIMS ───────────────────
//
// The zh flag is an ENUM, not the boolean French uses, because nobody on this
// project reads Chinese: 'mt' (machine draft), 'bt' (back-translated through an
// INDEPENDENT reverse pass), 'native'.
//
// ALL 187 ENTRIES ARE AT 'bt' — the SECOND of the three levels. Each was
// drafted, then read back against its English through an INDEPENDENT reverse
// pass, triple by triple, all 246 rows.
//
// WHAT MADE THE REVERSE PASS INDEPENDENT. `--emit` withholds the English from
// the batch by design, and since 37c9b2ab the row IDS ARE BLINDED — opaque
// 12-hex under a per-batch salt — because an id like `label.rolloff` leaks the
// English word it is supposed to recover, and joining on real ids would hand
// the answer to the pass being tested. Both blinding controls were fired on
// THIS batch, not merely assumed to work: every one of the 246 ids matched
// /^[0-9a-f]{12}$/, and `grep -cE 'O-|label\.|tip\.'` over the batch returned
// 0 — no plugin name, no key fragment. The reverse pass was a different model
// in a fresh session, handed the batch file and nothing else, explicitly
// forbidden the repo and the manifest. `--ingest` refuses a provenance that is
// missing or byte-identical to the forward one; both strings are recorded in
// the manifest and named in the CHANGELOG, so the bar is auditable after the
// fact. 246 joined, 0 REFUSED, 0 unjoinable.
//
// ── THE 246 TRIPLES: 0 CORRECTED, 1 TYPOGRAPHY FIX, THE REST ACCEPTED ───────
//
// NO TRIPLE SAID SOMETHING ITS ENGLISH DID NOT, so no Chinese WORD was changed.
// The lexical score is a SORT KEY, not a verdict: the thirteen 0.00 rows are
// all correct, and several 1.00 rows would still have needed reading. The
// drifts worth recording, each with the reason it is not an error:
//
//   aria.scene-store   en "Arm store" -> 存储待命 -> en' "Store armed"
//       THE ONLY ONE THAT NEEDED A DECISION. English names an ACTION and the
//       reverse pass returned a STATE. Chinese does not mark the causative /
//       stative distinction on a verb-object compound, so 存储待命 carries both
//       readings and neither is available to disambiguate. KEPT, because the
//       control is a TOGGLE whose aria-pressed already carries armed-vs-not:
//       the accessible NAME should name the control, and the state belongs to
//       the state attribute. Rewriting to a causative 使存储待命 would have
//       duplicated aria-pressed in prose and, being a changed word, would have
//       needed a second reverse pass to stay at 'bt'.
//   label.plan     "Plan"  -> 平面图 -> "Floor plan"     more specific, and right
//   label.field    "Field" -> 声场   -> "Sound field"    the DBAP field IS a sound field
//   label.set      "Set"   -> 输出集 -> "Output set"     the deliberate expansion; see the
//                                                       .rail-line pin in styles.css
//   label.derive   "Derive"-> 计算   -> "Calculate"      matches the French "Calculer"
//   rake           "Rake"  -> 坡度   -> "Slope"          audience rake IS the seating slope
//   *ping*         "ping"  -> 激励   -> "stimulus"       the glossary root
//   label.vcol.class "Class" -> 类别 -> "Category"       same sense, venue table column
//   the eight aria.spkN.{x,y,z} "Speaker N X metres" -> "Speaker N, X coordinate (m)"
//                                                       adds "coordinate", which is what X is
//   plural / part-of-speech only: oo-roles, label.group.scenes, aria.scene-row,
//       decorr, delay-derive — Chinese marks neither number nor part of speech.
//
// ONE STRING WAS CORRECTED AFTER THE READ, AND IT CHANGED NO TOKEN. Triple 96
// (the `puck` body) showed 同时写入 源 X 与 源 Y — two stray U+0020 between Han
// runs, from writing the caption name 源 X as if the space belonged to the word
// rather than to the Latin boundary. Removed. This did NOT go back for a second
// reverse pass, and the reason is that re-looping it would have been theatre:
// Chinese has no word delimiter, an interior space is noise a reader steps over,
// and every token either side is byte-identical. A scan of the whole table for
// the same defect (/\p{Script=Han} \p{Script=Han}/u) now returns ZERO. Note
// that no lint rule catches this: Z4 polices the Latin/Han boundary only, so a
// space between two Han runs is invisible to it. It was found by READING, which
// is the argument for reading all 246 rather than the twelve the tool prints.
//
// THE THIRD LEVEL STAYS OPEN AND IS NOT A BLOCKER. **This project has no native
// Chinese reader.** Nobody who reads Chinese as a first language has looked at
// any string in this file.
//
// ── TERMINOLOGY ─────────────────────────────────────────────────────────────
//
// Every English label and tooltip title that is a TERMS key in
// scripts/i18n-zh-glossary.js (552 terms) renders as that term's ROOT; lint
// rule Z5 enforces it and reports zero. The pan/spatial vocabulary was
// available for the first time here — Z3's 像 false positive was fixed in
// 6da6bd22 specifically for this plugin — though in the event O-Octagon's own
// vocabulary is DBAP and venue geometry rather than 声像.
//
// TERMS THIS PLUGIN SETTLED THAT THE GLOSSARY DOES NOT YET CARRY. Recorded here
// so the Stage-4 spatial plugins inherit them instead of re-deriving:
//     speaker            扬声器        (the rig's transducer, never 音箱)
//     rig / array        扩声系统 / 阵列
//     venue              场地          hall/room in prose: 厅堂
//     room (the tab)     房间
//     solve (DBAP)       解算
//     hull               外壳          (hull attenuation -> 外壳衰减, glossary root)
//     blur               模糊
//     air (the filter)   空气
//     decorrelate        去相关
//     rake               坡度 / 观众席坡度
//     alignment delay    对齐延迟
//     anchor             锚点
//     bounding box       包围盒
//     fold-down          折叠
//     comb filtering     梳状滤波
//     plan (the view)    平面图
//     field              声场
//
// ── TYPOGRAPHY ──────────────────────────────────────────────────────────────
//
//   Z1  full-width punctuation throughout — ，。、； never ASCII.
//   Z2  NO U+00A0 anywhere. The French entries on this same page carry them by
//       rule; the full-width forms already have their own half-em sidebearing
//       and a no-break space doubles it. Same page, opposite rule.
//   Z4  ONE PLAIN U+0020 at every Latin/Han boundary — "DBAP 解算", "0 到 1",
//       "8 通道", "−2 到 8 m". Chosen once and applied table-wide; the unspaced
//       count is zero, so the TABLE-scoped consistency half of Z4 is satisfied
//       by construction rather than by luck.
//   Z7  no full-width Latin or digits. Units stay ASCII: m, ms, dB, Hz.
//
// THE SIX MOTION PATH FACES AND THE SYNC DIVISIONS STAY ENGLISH, exactly as
// they do in French and for the same reason: they come from
// juce::StringArray literals in PluginProcessor.cpp:200-204 and are what the
// <option>s are built from, so a user hunting for "Figure-8" in the dropdown
// must find that string in the tooltip too. Orbit / Figure-8 / Sweep / Drift /
// Pendulum / Spiral, and Free / 1 Bar / 1/4.
//
// NO sameAsEn ENTRY EXISTS IN THE zh TABLE, and that is a measured result, not
// an omission: this plugin has no bare LFO/MIDI/dB caption. Every one of the
// 187 renderings differs from its English.
//
// ── THE CJK FONT TAIL: TWO TOKENS, NOT EIGHT STACKS ─────────────────────────
//
// index.html carries ZERO font-family declarations. All 29 live in the EXTERNAL
// Source/ui/public/css/styles.css — and every one of them is var(--serif) or
// var(--mono), so the whole page resolves through TWO custom properties. The
// tail went on those two. See the block at the head of styles.css for the
// measurement, and for the third stack (bare Arial, reached only through
// aria-label on the sixteen range inputs) that was deliberately left alone.
//
// THE SET WAS MEASURED, never derived from the 170 [data-i18n] nodes: a keyed
// scan misses the #tooltip surface (filled from data-tip at hover time, never
// keyed) and the endonym <option> (the only Han in the markup). Both are real
// here, as they were on O-Chorus.
//
// ── THE LINE-HEIGHT AND WIDTH PINS ──────────────────────────────────────────
//
// styles.css declared line-height on TWO rules before this version, so every
// caption inherited `normal` — the font's own metrics — and that inherited set
// was the entire exposure: 98 non-label elements moved on the first Chinese run
// in the default state, 196 on the Venue screen. Every pin is that node's own
// MEASURED English line box over its own font size, written unitless. NO GLOBAL
// line-height was added. The residue after the pins was four movers carrying dx
// only, then one, then two un-wrap cases; all seven are documented at the pins
// themselves in styles.css. check-ui-labels now exits 0 with explicit geometry
// PASSes on the fr AND zh-Hans arms.
//
// NO NEW BUDGETS CELL WAS ADDED to scripts/i18n-zh-glossary.js, and the
// measurement is why. styles.css carries 11 `text-transform: uppercase` rules
// and text-transform is a NO-OP on Han, so the worry was an English caption
// rendering uppercased-and-wider against a pinned cell its Chinese counterpart
// under-fills. Assertion 4 of check-ui-labels passed on all three arms — no
// Chinese caption is wider or taller than its own content box — and every
// already-pinned cell has room: .caption-field 50 px holds 声场 (~27),
// #readout-label-envelope 82 px holds 包络 (~27), #btn-scene-store 46 px holds
// 存储. The three existing BUDGETS entries are O-Chorus's and are untouched.
// ============================================================================
// ============================================================================
// ── v1.11.1: FRENCH QA PASS (Stage N, 2026-08-31) ──────────────────────────
// Every fr entry read against its en and against scripts/i18n-fr-glossary.js.
// Changed: 40 entries (29 terminology, 8 typography, 1 grammar/agreement,
// 2 meaning). sameAsEn: kept 14, translated 0, added 1 (label.group.ping, which
// the glossary's settled "ping" makes a straight copy). termNote exemptions: 4
// (listed below). Left as drafted: the rest. reviewed: false throughout — no
// native speaker yet. Lint 30 -> 1; the 1 is reported, not fixed, below.
//
// THE DECISIONS A NEXT READER NEEDS, each measured with the check-ui-labels
// method (Range.selectNodeContents on the real node at the shipping 1100x720):
//
//  - Décroissance (rolloff) is 81.59 px in an 88 px content box. THE v1.9.0
//    HEADER BELOW WAS WRONG about this: it defended "Décroiss." on "a 72 px
//    cell that holds 9", and the cell is 88. The root term fits, so the caption,
//    the tip title and the aria-label are now ONE string — they were two
//    ("Décroiss." on screen, "Atténuation" in the accessible name), which is a
//    WCAG 2.5.3 label-in-name miss as well as two French names for one control.
//  - Trajectoire (motionPath) is 66.73 px in a 52 px box and does NOT fit, so
//    the caption stays "Tracé" — and the TIP TITLE moved to "Tracé" to meet it,
//    rather than leaving the aria-label saying "Trajectoire" over a caption
//    saying "Tracé". "Trajectoire" stays in the prose bodies, where it is the
//    right word and costs no geometry. The glossary accepts both for `path`.
//  - Enregistrer 72.83 px and Charger 46.34 px both fit the 121 px content box
//    of the .vbtn pairs, so label.save / label.load carry the ROOT terms rather
//    than "Enreg." / "Ouvrir". The v1.9.0 comment below defended the two
//    abbreviations on a 168 px rail; the buttons measure 121 px of content each
//    and 133 px border-box, two of them inside a 278 px row. Three sibling
//    plugins still ship "Enreg." — that is now a suite question, recorded in
//    the Stage N report, not a reason to keep a form that does not fit anything.
//  - "H.-parleur" KEPT: "Haut-parleur" wraps inside the 74 px popover box (both
//    measure 61.92 px because both wrap), and a wrapped caption fails gate [4].
//  - "Att. env." KEPT: it is the glossary's listed abbreviation for `hull atten`
//    and the root "Atténuation hors enveloppe" is far past the same 88 px box.
//  - THE SIX MOTION PATH FACES AND THE SYNC DIVISIONS ARE ENGLISH ON SCREEN in
//    both languages: they come from juce::StringArray literals in
//    PluginProcessor.cpp:200-204 (a host automation lane must read "Figure-8"),
//    and <option>s are built from those choices. So the French bodies now name
//    Orbit / Figure-8 / Sweep / Drift / Pendulum / Spiral and Free / 1 Bar
//    exactly as the English bodies do, instead of Orbite / Huit / Balayage /
//    Dérive / Pendule / Spirale, which the user cannot find in the dropdown.
//    The mirror rule is the English author's own: a CAPITALISED name is a face
//    and stays English; a lower-case "une orbite", "un huit" is generic prose
//    and is translated.
//  - FOUR CAPTIONS THAT *ARE* LOCALIZED were still named in English inside
//    French bodies, and are now named in French: « Derive » -> « Calculer »,
//    « Ear » -> « Oreille », "la colonne Delay" -> "la colonne Retard", and
//    "Armez d'abord STORE" -> "Armez d'abord MÉM.". The comment at scene-slot
//    that justified the last one has been corrected: it predates the LABELS
//    table and page chrome IS localized now.
//  - termNote x4: rolloff and label.rolloff (a DBAP dB-per-doubling distance
//    law, not the glossary's filter `pente` — and this page HAS a filter, Air),
//    label.delay and label.vcol.delay (the alignment delay the glossary names
//    this plugin for).
//  - REPORTED, NOT FIXED — the lint's one remaining finding is a FALSE
//    POSITIVE: T2 reads every `\d.\d` in French prose as a decimal needing a
//    comma, and safe-banner's "Stereo -> 7.1" is Logic's surround-format
//    identifier and the literal menu entry the user has to find. "7,1" is not a
//    channel format in any DAW. The glossary already exempts readout values and
//    identifiers; the lint has no exemption for one, and termNote covers G1/F1
//    only.
//  - NO ENGLISH DEFECT FOUND. The three claims worth checking against the
//    processor all hold: motionRate's "centred on 0.3" is rateRange's skew
//    centre (PluginProcessor.cpp:188-189), srcZ's "−2 to 8 m" is its range
//    (:120), and motionSize's "a 6 m orbit" is the 0-24 m range's default (:206).
// ============================================================================
// i18n.js — O-Octagon hover help AND page labels, English + French (v1.9.0)
//
// An ES module that EXPORTS ONLY. It must never self-execute: a bare top-level
// statement here throws out of module evaluation and takes every later
// initializer on the page with it (pattern_module_toplevel_init_tdz). Two
// independent gates enforce that — scripts/check-i18n.js assertion 7, and
// section 2 of tests/ui_frontend_check.js, which additionally requires init()
// to remain the literal last statement of app.js. That is why app.js calls
// initI18n() from INSIDE init() rather than from a foot-of-file block.
//
// FILENAME: no hyphen. juce_add_binary_data STRIPS hyphens rather than
// converting them to underscores, so a second file named i18n-fr.js would have
// to be reached as the symbol i18nfr_js (critical_binary_data_strips_hyphens).
// One combined file for both languages sidesteps the question entirely.
//
// COPY IS textContent ON EVERY PATH — never innerHTML. showTip() in app.js
// builds the tip with createElement + textContent, and check-i18n assertion 9
// rejects any innerHTML reference here and any string literal containing `<`.
// A line break, if one is ever needed, is \n plus CSS white-space: pre-line,
// never a markup tag.
//
// THE ENGLISH WAS MOVED, NOT REWRITTEN. Every en entry below is byte-for-byte
// what index.html carried through v1.5.0, with its HTML entities decoded to the
// characters they named (&#8212; -> —, &#8202; -> \u200A, and so on) because
// setAttribute + textContent do not decode entities.
//
// ALL FRENCH IS MACHINE-DRAFTED AND FLAGGED `reviewed: false`. No native
// speaker has read it. `node scripts/check-i18n.js` prints the worklist.
// ============================================================================

export const LANGUAGES = ['en', 'fr', 'zh-Hans'];

// key -> { en: {t, b}, fr: {t, b, reviewed} }
//   t = tooltip title (the small caps line), b = tooltip body.
//
// Object.freeze() rather than a bare `{...}` literal for two reasons. It says
// out loud that this module is inert data nothing may mutate at runtime — and
// it keeps the export a SINGLE top-level statement, because a statement written
// `export const X = {...};` closes its brace at depth zero and segments the
// trailing `;` off on its own.
//
// PARAMETERISED ENTRIES carry {token} placeholders substituted by tr()'s `vars`
// argument. They are NOT template literals: the table is inert data, evaluated
// once at module load, so a value interpolated here would be frozen at whatever
// the language happened to be then.
export const I18N = Object.freeze({

    // ── Header ──────────────────────────────────────────────────────────────
    'tab-room': {
        en: { t: 'Room',
              b: 'The performance view — plan, puck, weights, scenes, meters and the DBAP field.' },
        fr: { t: 'Salle',
              b: 'La vue de jeu — le plan, le repère de source, les poids, les scènes, les indicateurs de niveau et le champ DBAP.',
              reviewed: true },
        'zh-Hans': { t: '房间',
              b: '演出视图：平面图、源点、权重、场景、电平表以及 DBAP 声场。',
              reviewed: 'bt' },
    },
    'tab-venue': {
        en: { t: 'Venue',
              b: 'The 42 measured values that define the room — positions, trims, rake — plus venue files, presets, output order and the verify ping.' },
        fr: { t: 'Lieu',
              b: 'Les 42 valeurs mesurées qui définissent la salle — positions, corrections, inclinaison des gradins — ainsi que les fichiers de lieu, les préréglages, l’ordre des sorties et le ping de vérification.',
              reviewed: true },
        'zh-Hans': { t: '场地',
              b: '定义这个厅堂的 42 个实测值：位置、微调电平、观众席坡度，'
                + '另有场地文件、预设、输出顺序和验证激励。',
              reviewed: 'bt' },
    },

    // ── The settings popover (v1.6.0) ───────────────────────────────────────
    // The gear and the language selector are new. The hover-help entry is the
    // v1.2.0 "?" toggle's copy, moved here unchanged along with the control.
    'settings': {
        en: { t: 'Settings',
              b: 'Choose the language of this hover help, and turn the hover help on or off. Both choices are remembered with the session.' },
        fr: { t: 'Réglages',
              b: 'Choisir la langue de ces infobulles et les activer ou les désactiver. Les deux choix sont conservés avec la session.',
              reviewed: true },
        'zh-Hans': { t: '设置',
              b: '选择这项悬停帮助的语言，并开启或关闭悬停帮助。'
                + '两项选择都会随会话一同保存。',
              reviewed: 'bt' },
    },
    'lang-select': {
        // v1.12.0 — THE ENUMERATION WAS REMOVED, not extended (deviation Rule 1).
        // Both bodies read "English and French are available" / "l'anglais et le
        // français sont disponibles", which became FALSE the moment the zh-Hans
        // option landed in the selector this entry is bound to. Naming all three
        // instead would put Han inside the `en` and `fr` bodies, which moves the
        // English tooltip's own geometry and drags the CJK font tail onto the
        // baseline every gate measures against. The selector itself lists the
        // languages, in their endonyms — the one form a reader recognises without
        // already knowing the page language — so a body that counts them
        // duplicates the control it describes and can only go stale again at
        // Stage 4. O-Chorus still ships the two-language enumeration it wrote at
        // v1.5.0; that is the same defect, and it is recorded in the Stage 3
        // SUMMARY rather than reached into from inside this plugin's commit.
        en: { t: 'Language',
              b: 'The language this hover help is written in. The labels on the page change with it, but numbers and unit symbols stay as they are.' },
        fr: { t: 'Langue',
              b: 'La langue dans laquelle ces infobulles sont rédigées. Les libellés de la page changent avec elle, mais les nombres et les symboles d’unité restent inchangés.',
              reviewed: true },
        'zh-Hans': { t: '语言',
              b: '这项悬停帮助所用的语言。'
                + '页面上的标签会随之改变，但数字和单位符号保持不变。',
              reviewed: 'bt' },
    },
    // ONE key covering both states, never a state-swapped pair. applyI18n()
    // re-renders every tip straight from this table on a language change, so a
    // state-dependent string written outside it would be stranded in the
    // previous language the moment the selector fires — and window.__setLanguage(),
    // which the clamp gates drive, fires no `change` event at all, so no
    // listener workaround would cover both paths. The two buttons and their
    // aria-pressed carry the state instead.
    'tips-toggle': {
        en: { t: 'Hover help',
              b: 'Show a short description when the pointer rests on a control. The setting is remembered with the session.' },
        fr: { t: 'Infobulles',
              b: 'Affiche une courte description lorsque le pointeur s’arrête sur une commande. Le réglage est conservé avec la session.',
              reviewed: true },
        'zh-Hans': { t: '悬停帮助',
              b: '当指针停在某个控件上时显示一段简短说明。'
                + '该设置会随会话一同保存。',
              reviewed: 'bt' },
    },

    // ── Banners ─────────────────────────────────────────────────────────────
    'safe-banner': {
        en: { t: 'Safe mode',
              b: 'The host negotiated stereo, not the 8\u200A·\u200Achannel rig — what you hear is a fold-down. In Logic, insert via the slot\'s Stereo → 7.1 entry.' },
        fr: { t: 'Mode sécurisé',
              b: 'L’hôte a négocié une sortie stéréo, pas le dispositif à 8\u200A·\u200Acanaux — ce que vous entendez est un repli. Dans Logic, insérez le plugin par l’entrée Stéréo → 7.1 de l’emplacement.',
              reviewed: true },
        'zh-Hans': { t: '安全模式',
              b: '宿主协商出的是立体声，而不是 8 通道扩声系统，你听到的是一次折叠。'
                + '在 Logic 中，请通过插件槽的立体声 → 7.1 条目插入。',
              reviewed: 'bt' },
    },
    'map-banner': {
        en: { t: 'Map invalid',
              b: 'A speaker label no longer resolves against the negotiated output set — the reason and the row to fix are printed here. Until fixed, the rig falls back to a raw stereo split.' },
        fr: { t: 'Affectation invalide',
              b: 'Un libellé de haut-parleur ne correspond plus au jeu de sorties négocié — la raison et la ligne à corriger sont indiquées ici. Tant que ce n’est pas corrigé, le dispositif revient à un simple partage stéréo.',
              reviewed: true },
        'zh-Hans': { t: '映射无效',
              b: '某个扬声器标签已无法与协商得到的输出集对应，原因和需要修正的行都显示在这里。'
                + '在修正之前，扩声系统会退回到简单的立体声分配。',
              reviewed: 'bt' },
    },

    'monitor-banner': {
        en: { t: 'Monitor fold-down',
              b: 'Headphone fold of the eight solved feeds into outputs 1\u20112, with the other six muted. Never included in an offline bounce, never remembered across a reload, and switched off when this window closes.' },
        fr: { t: 'Repli de contrôle',
              b: 'Repli casque des huit sorties calculées vers les sorties 1\u20112, les six autres étant coupées. Jamais inclus dans un export hors ligne, jamais conservé au rechargement, et désactivé à la fermeture de cette fenêtre.',
              reviewed: true },
        'zh-Hans': { t: '监听折叠',
              b: '把八路解算后的馈送折叠到输出 1‑2，其余六路静音。'
                + '离线导出中绝不包含，重新载入后不会保留，本窗口关闭时自动关闭。',
              reviewed: 'bt' },
    },
    'monitor-toggle': {
        en: { t: 'Monitor on headphones',
              b: 'Fold the eight speaker feeds to a stereo pair so the piece can be heard away from the venue. Position, distance and inter-aural delay come from the measured venue geometry. On the 8‑channel rig this is a listening aid that cannot reach an offline render; on a stereo bus it is on by default, is remembered with the session, and is what the bus outputs.' },
        fr: { t: 'Contrôle au casque',
              b: 'Replie les huit sorties haut-parleur en une paire stéréo pour écouter la pièce hors du lieu. La position, la distance et le retard interaural proviennent de la géométrie mesurée du lieu. Sur le dispositif à 8 canaux, c’est une aide à l’écoute qui ne peut pas atteindre un export hors ligne ; sur un bus stéréo, le repli est actif par défaut, conservé avec la session, et constitue la sortie du bus.',
              reviewed: true },
        'zh-Hans': { t: '耳机监听',
              b: '把八路扬声器馈送折叠成一对立体声，让作品在场地之外也能听到。'
                + '位置、距离和双耳时间差都来自实测的场地几何。'
                + '在 8 通道扩声系统上，这是一项无法进入离线渲染的试听辅助；在立体声总线上，它默认开启，随会话一同保存，并且就是总线的输出。',
              reviewed: 'bt' },
    },

    // ── Room plan ───────────────────────────────────────────────────────────
    'puck': {
        en: { t: 'Source',
              b: 'Drag to move the source over the plan — writes Source X and Y together. Elsewhere, Alt-click a knob or slider to reset it; double-click it to type a value.' },
        fr: { t: 'Source',
              b: 'Faites glisser pour déplacer la source sur le plan — écrit Source X et Y ensemble. Ailleurs, Alt-clic sur un bouton ou un curseur pour le réinitialiser ; double-clic pour saisir une valeur.',
              reviewed: false },
        'zh-Hans': { t: '源',
              b: '拖动即可在平面图上移动声源，同时写入源 X 与源 Y。'
                + '在别处 Alt 点击旋钮或推子可将其复位；双击可输入数值。',
              reviewed: 'mt' },
    },
    // {n} is a speaker number, substituted literally — not an I18N key. The
    // eight weight cells shared one sentence in the markup and share one entry
    // here, which is also what stops seven of the eight going stale when the
    // wording changes.
    'weight': {
        en: { t: 'Weight {n}',
              b: 'Speaker {n}’s share of the DBAP solve, 0–1. Double-click the glyph to reassign its physical output. On the slider, Alt-click resets and double-click types a value.' },
        fr: { t: 'Poids {n}',
              b: 'Part du haut-parleur {n} dans la résolution DBAP, de 0 à 1. Double-cliquez sur le glyphe pour réaffecter sa sortie physique ; sur le curseur, Alt-clic pour réinitialiser, double-clic pour saisir une valeur.',
              reviewed: false },
        'zh-Hans': { t: '权重 {n}',
              b: '扬声器 {n} 在 DBAP 解算中所占的份额，0 到 1。'
                + '双击该图标可重新指定它的物理输出；在推子上 Alt 点击可复位，双击可输入数值。',
              reviewed: 'mt' },
    },

    // ── Position ────────────────────────────────────────────────────────────
    'srcX': {
        en: { t: 'Source X',
              b: 'Left–right position of the source, resolved against the measured speaker bounding box — the metres readout below is live.' },
        fr: { t: 'Source X',
              b: 'Position gauche–droite de la source, rapportée au rectangle englobant mesuré des haut-parleurs — l’affichage en mètres ci-dessous est en temps réel.',
              reviewed: true },
        'zh-Hans': { t: '源 X',
              b: '声源的左右位置，按实测的扬声器包围盒解算，下方以米为单位的读数是实时的。',
              reviewed: 'bt' },
    },
    'srcY': {
        en: { t: 'Source Y',
              b: 'Front–back position of the source, resolved against the measured speaker bounding box.' },
        fr: { t: 'Source Y',
              b: 'Position avant–arrière de la source, rapportée au rectangle englobant mesuré des haut-parleurs.',
              reviewed: true },
        'zh-Hans': { t: '源 Y',
              b: '声源的前后位置，按实测的扬声器包围盒解算。',
              reviewed: 'bt' },
    },
    'srcZ': {
        en: { t: 'Source Z',
              b: 'Source height, −2 to 8 m. Rising toward the speaker plane gets louder and sharper; flying above the array recedes (±6 dB proximity cue). The elevation strip shows it against the rake and the speaker heights — the marker clamps, the numbers never do.' },
        fr: { t: 'Source Z',
              b: 'Hauteur de la source, de −2 à 8 m. En montant vers le plan des haut-parleurs, le son gagne en niveau et en netteté ; en s’élevant au-dessus du dispositif, il s’éloigne (indice de proximité de ±6 dB). La bande d’élévation la situe par rapport à l’inclinaison des gradins et aux hauteurs des haut-parleurs — le repère est borné, jamais les valeurs.',
              reviewed: true },
        'zh-Hans': { t: '源 Z',
              b: '声源高度，−2 到 8 m。'
                + '升向扬声器平面时更响也更清晰；升到阵列上方则远去（±6 dB 的距离感提示）。'
                + '仰角带会把它对照坡度和各扬声器高度显示出来，标记会被限位，数值永远不会。',
              reviewed: 'bt' },
    },
    'width': {
        en: { t: 'Width',
              b: 'Spreads the source into sub-points around its position, up to 12 m apart — wider reads as a broader image across the rig. On stereo material it pulls the L and R feeds to different parts of the room; on mono material, reach for Decorrelate below.' },
        fr: { t: 'Largeur',
              b: 'Répartit la source en points secondaires autour de sa position, jusqu’à 12 m d’écart — plus la valeur est élevée, plus l’image s’élargit sur le dispositif. Sur du matériel stéréo, les voies G et D sont envoyées vers des zones différentes de la salle ; sur du mono, utilisez Décorréler ci-dessous.',
              reviewed: true },
        'zh-Hans': { t: '宽度',
              b: '把声源展开成围绕其位置的若干子点，最远相距 12 m，数值越大，在整个扩声系统上读到的像越宽。'
                + '对立体声素材，它把左右两路拉到厅堂的不同区域；对单声道素材，请使用下方的去相关。',
              reviewed: 'bt' },
    },
    // ── v1.8.0 — the motion engine ──
    'gtab-position': {
        en: { t: 'Position',
              b: 'The anchor: where the source sits, its height and its width. With motion running the anchor is the hollow ghost on the map and the path travels with it.' },
        fr: { t: 'Position',
              b: 'L’ancrage : la position de la source, sa hauteur et sa largeur. Quand le mouvement tourne, l’ancrage est le fantôme creux sur le plan et la trajectoire se déplace avec lui.',
              reviewed: true },
        'zh-Hans': { t: '位置',
              b: '锚点：声源所在的位置、它的高度和宽度。'
                + '运动开启时，锚点是平面图上那个空心的幽灵标记，轨迹随它一同移动。',
              reviewed: 'bt' },
    },
    'gtab-motion': {
        en: { t: 'Motion',
              b: 'Generative trajectories around the anchor — orbits, figure-8s, sweeps, a seeded random walk — drawn in venue metres and locked to the host tempo. Switch Motion on and the map draws the trace the source will follow. The dot lights while motion runs.' },
        fr: { t: 'Mouvement',
              b: 'Trajectoires génératives autour de l’ancrage — orbites, huit, balayages, marche aléatoire à graine — tracées en mètres de salle et calées sur le tempo de l’hôte. Activez le mouvement et le plan trace le chemin que suivra la source. Le point s’allume quand le mouvement tourne.',
              reviewed: true },
        'zh-Hans': { t: '运动',
              b: '围绕锚点生成的轨迹——环绕、8 字、扫掠、带种子的随机游走——以场地米为单位绘制，并锁定到宿主速度。'
                + '开启运动后，平面图会画出声源将要走过的轨迹线。运动运行时那个点会亮起。',
              reviewed: 'bt' },
    },
    'motionOn': {
        en: { t: 'Run',
              b: 'Starts the trajectory. Off, the plugin renders exactly as it did before motion existed — bit for bit — and the three position lanes are never written either way: motion is an offset added downstream of them.' },
        fr: { t: 'Marche',
              b: 'Lance la trajectoire. Désactivé, le plugin rend exactement ce qu’il rendait avant l’existence du mouvement — bit pour bit — et les trois pistes de position ne sont jamais écrites dans un cas comme dans l’autre : le mouvement est un décalage ajouté en aval.',
              reviewed: true },
        'zh-Hans': { t: '运行',
              b: '启动轨迹。'
                + '关闭时，插件的渲染与运动功能存在之前完全一致，逐比特相同；无论开关与否，三条位置轨道都不会被写入：运动是在它们之后叠加的一个偏移。',
              reviewed: 'bt' },
    },
    'motionPath': {
        en: { t: 'Path',
              b: 'Orbit (ellipse, Ratio sets the minor axis), Figure-8 (a 1:2 Lissajous), Sweep (a line with a ping-pong fold), Drift (a seeded Perlin walk — no trace, a tail), Pendulum (a single-axis swing) and Spiral (winds in over the first half-cycle, out over the second).' },
        fr: { t: 'Tracé',
              b: 'Orbit (ellipse, Ratio règle le petit axe), Figure-8 (Lissajous 1:2), Sweep (une ligne avec repli aller-retour), Drift (marche de Perlin à graine — pas de trace, une traîne), Pendulum (balancement sur un axe) et Spiral (s’enroule sur la première moitié du cycle, se déroule sur la seconde).',
              reviewed: true },
        'zh-Hans': { t: '路径',
              b: 'Orbit（椭圆，Ratio 决定短轴）、Figure-8（1:2 利萨如图形）、Sweep（一条带往返折返的直线）、'
                + 'Drift（带种子的柏林游走，没有轨迹线，只有拖尾）、Pendulum（单轴摆动）和 Spiral（前半周期向内卷，后半周期向外展）。',
              reviewed: 'bt' },
    },
    'motionSync': {
        en: { t: 'Sync',
              b: 'Free runs at the Rate in Hz. A division locks one cycle to the host clock — 1/4 is one cycle per beat, 1 Bar one cycle per four beats (4/4 assumed) — so a bounce is downbeat-aligned and repeatable; with the transport stopped the source rests where playback will resume.' },
        fr: { t: 'Synchro',
              b: 'Le mode Free suit la Vitesse en Hz. Une division cale un cycle sur l’horloge de l’hôte — 1/4 fait un cycle par temps, 1 Bar un cycle par quatre temps (4/4 supposé) — de sorte qu’un export soit aligné sur le temps fort et reproductible ; transport arrêté, la source se pose là où la lecture reprendra.',
              reviewed: true },
        'zh-Hans': { t: '同步',
              b: 'Free 模式按速率以 Hz 运行。'
                + '选择一个时值则把一个周期锁到宿主时钟上，1/4 是每拍一个周期，1 Bar 是每四拍一个周期（按 4/4 计），这样导出就对齐强拍并可重现；'
                + '走带停止时，声源停在播放将要恢复的位置。',
              reviewed: 'bt' },
    },
    'motionRate': {
        en: { t: 'Rate',
              b: 'Cycles per second in Free mode, 0.01 to 4 Hz, centred on 0.3. Ignored while Sync is a tempo division.' },
        fr: { t: 'Vitesse',
              b: 'Cycles par seconde en mode Free, de 0,01 à 4 Hz, centré sur 0,3. Ignoré tant que Synchro est une division du tempo.',
              reviewed: true },
        'zh-Hans': { t: '速率',
              b: 'Free 模式下每秒的周期数，0.01 到 4 Hz，中心在 0.3。'
                + '当同步选为一个速度时值时，本参数被忽略。',
              reviewed: 'bt' },
    },
    'motionSize': {
        en: { t: 'Size',
              b: 'The path’s extent in venue metres — a 6 m orbit is 6 m across in any hall. It may leave the speaker rig: the hull trim and the rolloff model that honestly, and it is the one gesture no host automation can draw.' },
        fr: { t: 'Taille',
              b: 'L’étendue de la trajectoire en mètres de salle — une orbite de 6 m mesure 6 m de large dans n’importe quelle salle. Elle peut sortir du dispositif de haut-parleurs : l’atténuation hors enveloppe et la décroissance le modélisent honnêtement, et c’est le geste qu’aucune automation d’hôte ne peut dessiner.',
              reviewed: true },
        'zh-Hans': { t: '尺寸',
              b: '轨迹在场地米中的范围，一个 6 m 的环绕在任何厅堂里都是 6 m 宽。'
                + '它可以走出扬声器阵列：外壳衰减和滚降会如实地建模这一点，而这也是任何宿主自动化都画不出来的动作。',
              reviewed: 'bt' },
    },
    'motionRatio': {
        en: { t: 'Ratio',
              b: 'Minor axis over major, 0 to 1. 1 is a circle; 0 collapses Orbit and Figure-8 onto a line.' },
        fr: { t: 'Ratio',
              b: 'Petit axe sur grand axe, de 0 à 1. 1 donne un cercle ; 0 aplatit Orbit et Figure-8 sur une ligne.',
              reviewed: true },
        'zh-Hans': { t: '比率',
              b: '短轴与长轴之比，0 到 1。'
                + '1 得到一个圆；0 把 Orbit 和 Figure-8 压成一条线。',
              reviewed: 'bt' },
    },
    'motionAngle': {
        en: { t: 'Angle',
              b: 'Rotates the path about the anchor, so a Sweep or a Pendulum can run front-to-back in a portrait room.' },
        fr: { t: 'Angle',
              b: 'Fait pivoter la trajectoire autour de l’ancrage, pour qu’un Sweep ou un Pendulum puisse aller d’avant en arrière dans une salle en longueur.',
              reviewed: true },
        'zh-Hans': { t: '角度',
              b: '让轨迹绕锚点旋转，这样 Sweep 或 Pendulum 在纵深型的厅堂里也能前后运行。',
              reviewed: 'bt' },
    },
    'motionHeight': {
        en: { t: 'Height',
              b: 'Vertical amplitude in metres, coupled to the same phase: an orbit tilts into a ring, a figure-8 becomes a lobe. Added to Source Z; the elevation strip shows the live height.' },
        fr: { t: 'Hauteur',
              b: 'Amplitude verticale en mètres, couplée à la même phase : une orbite s’incline en anneau, un huit devient un lobe. Ajoutée à Source Z ; la bande d’élévation montre la hauteur en temps réel.',
              reviewed: true },
        'zh-Hans': { t: '高度',
              b: '垂直方向的幅度，以米为单位，与同一相位耦合：一个环绕会倾斜成一个环，一个 8 字会变成一个瓣。'
                + '它叠加到源 Z 之上；仰角带显示实时高度。',
              reviewed: 'bt' },
    },
    'motionPhase': {
        en: { t: 'Phase',
              b: 'Where on the path the cycle starts, in degrees. Offset two instances to stagger them against one beat.' },
        fr: { t: 'Phase',
              b: 'Point de départ du cycle sur la trajectoire, en degrés. Décalez deux instances pour les échelonner sur un même temps.',
              reviewed: true },
        'zh-Hans': { t: '相位',
              b: '周期从轨迹上的哪一点开始，以度为单位。'
                + '把两个实例错开，就能让它们在同一拍上交错。',
              reviewed: 'bt' },
    },
    'motionSeed': {
        en: { t: 'Seed',
              b: 'Drift only. Picks the wander — shop for a shape, and the preset keeps it. Two bounces of one session are identical.' },
        fr: { t: 'Graine',
              b: 'Drift uniquement. Choisit l’errance — cherchez une forme, le préréglage la conserve. Deux exports d’une même session sont identiques.',
              reviewed: true },
        'zh-Hans': { t: '种子',
              b: '仅对 Drift 有效。'
                + '它挑选游走的形态，找到一个满意的形状后，预设就会保留它。同一会话的两次导出完全相同。',
              reviewed: 'bt' },
    },
    'decorr': {
        en: { t: 'Decorrelate',
              b: 'Makes Width audible on mono material. Width alone moves two IDENTICAL copies of the signal apart in the room, and two identical copies comb rather than widen; this gives each copy its own all-pass network so they share a spectrum but not a phase. Off by default, and inert at Width 0 — where the two feeds land on the same speakers, decorrelating them would only cost you the coherent sum. Expect up to 3 dB less level where the two feeds overlap: that is the combing going away.' },
        fr: { t: 'Décorréler',
              b: 'Rend la Largeur audible sur du matériel mono. La Largeur seule éloigne deux copies IDENTIQUES du signal dans la salle, et deux copies identiques produisent un filtrage en peigne au lieu d’élargir ; ici, chaque copie reçoit son propre réseau passe-tout, de sorte qu’elles partagent le spectre mais pas la phase. Désactivé par défaut, et sans effet à Largeur 0 — là où les deux voies aboutissent aux mêmes haut-parleurs, les décorréler ne ferait que vous coûter la somme cohérente. Attendez-vous à jusqu’à 3 dB de niveau en moins là où les deux voies se recouvrent : c’est le filtrage en peigne qui disparaît.',
              reviewed: true },
        'zh-Hans': { t: '去相关',
              b: '让宽度在单声道素材上变得可闻。'
                + '单靠宽度只是把两份完全相同的信号副本在厅堂中拉开，而两份相同的副本只会产生梳状滤波而不会变宽；这里给每份副本各自的全通网络，使它们共享频谱但不共享相位。'
                + '默认关闭，并且在宽度为 0 时不起作用：两路馈送落在同一批扬声器上时，去相关只会让你失去相干相加。两路馈送重叠处电平最多会低 3 dB，那正是梳状滤波在消失。',
              reviewed: 'bt' },
    },

    // ── Solve ───────────────────────────────────────────────────────────────
    'rolloff': {
        en: { t: 'Rolloff',
              b: 'DBAP distance rolloff, 3–18 dB per distance doubling. Higher concentrates energy hard into the nearest speakers; lower spreads it across the whole array.' },
        fr: { t: 'Décroissance',
              termNote: 'DBAP distance rolloff — a dB-per-doubling attenuation law, not a filter slope; this page has a real filter (Air) and Pente would name that instead',
              b: 'Décroissance DBAP avec la distance, de 3 à 18 dB par doublement de distance. Une valeur élevée concentre fortement l’énergie sur les haut-parleurs les plus proches ; une valeur faible la répartit sur tout le dispositif.',
              reviewed: true },
        'zh-Hans': { t: '滚降',
              b: 'DBAP 距离滚降，每距离加倍 3 到 18 dB。'
                + '数值越高，能量越集中到最近的扬声器上；越低则铺满整个阵列。',
              reviewed: 'bt' },
    },
    'blur': {
        en: { t: 'Blur',
              b: 'Softens the distance differences the solve sees — full blur washes the source across the whole array. Scaled with the rig, not in metres, so a patch means the same thing in a club and a hall.' },
        fr: { t: 'Flou',
              b: 'Adoucit les écarts de distance que voit la résolution — au maximum, la source se répand sur tout le dispositif. La valeur suit l’échelle du dispositif et non des mètres, si bien qu’un réglage a le même sens dans un club et dans une grande salle.',
              reviewed: true },
        'zh-Hans': { t: '模糊',
              b: '柔化解算所看到的距离差异，模糊到最大时声源会铺满整个阵列。'
                + '它按扩声系统的尺度缩放，而不是按米，因此同一组参数在小俱乐部和大厅里含义相同。',
              reviewed: 'bt' },
    },

    // ── Space ───────────────────────────────────────────────────────────────
    'hullAtten': {
        en: { t: 'Hull attenuation',
              b: 'How strongly the source fades as it crosses outside the speaker hull.' },
        fr: { t: 'Atténuation hors enveloppe',
              b: 'Détermine l’intensité avec laquelle la source s’efface lorsqu’elle sort de l’enveloppe des haut-parleurs.',
              reviewed: true },
        'zh-Hans': { t: '外壳衰减',
              b: '声源越出扬声器外壳时衰减的强弱。',
              reviewed: 'bt' },
    },
    'airAmount': {
        en: { t: 'Air',
              b: 'Distance air filter — high frequencies fall away as the source moves out from the centre of the array, with the cutoff derived from the venue geometry.' },
        fr: { t: 'Air',
              b: 'Filtre d’air lié à la distance — les aigus s’estompent à mesure que la source s’éloigne du centre du dispositif, la fréquence de coupure étant déduite de la géométrie du lieu.',
              reviewed: false },
        'zh-Hans': { t: '空气',
              b: '与距离相关的空气滤波，声源离阵列中心越远，高频衰减越多，截止频率由场地几何推导得出。',
              reviewed: 'bt' },
    },

    // ── Output ──────────────────────────────────────────────────────────────
    'outputGain': {
        en: { t: 'Output',
              b: 'Master trim for all eight channels.' },
        fr: { t: 'Sortie',
              b: 'Réglage général de niveau pour les huit canaux.',
              reviewed: true },
        'zh-Hans': { t: '输出',
              b: '八个通道的总电平微调。',
              reviewed: 'bt' },
    },

    // ── Scenes ──────────────────────────────────────────────────────────────
    'scene-store': {
        en: { t: 'Store',
              b: 'Arm, then click a U slot to capture the current eight weights into it. Disarms after one capture.' },
        fr: { t: 'Mémoriser',
              b: 'Armez, puis cliquez sur un emplacement U pour y enregistrer les huit poids actuels. Se désarme après une seule capture.',
              reviewed: true },
        'zh-Hans': { t: '存储',
              b: '先让它待命，再点击一个 U 槽，把当前的八个权重写入其中。'
                + '一次捕获之后自动解除待命。',
              reviewed: 'bt' },
    },
    'scene-all': {
        en: { t: 'All',
              b: 'All eight speakers at full weight.' },
        fr: { t: 'Tous',
              b: 'Les huit haut-parleurs à poids maximal.',
              reviewed: true },
        'zh-Hans': { t: '全部',
              b: '八个扬声器全部处于最大权重。',
              reviewed: 'bt' },
    },
    'scene-front': {
        en: { t: 'Front',
              b: 'The front speakers only — membership is derived from the measured geometry, not from fixed slot numbers.' },
        fr: { t: 'Avant',
              b: 'Les haut-parleurs avant uniquement — l’appartenance est déduite de la géométrie mesurée, et non de numéros d’emplacement fixes.',
              reviewed: true },
        'zh-Hans': { t: '前',
              b: '仅前方的扬声器，成员由实测几何推导，而不是由固定的槽位编号决定。',
              reviewed: 'bt' },
    },
    'scene-rear': {
        en: { t: 'Rear',
              b: 'The rear speakers only, derived from the measured geometry.' },
        fr: { t: 'Arrière',
              b: 'Les haut-parleurs arrière uniquement, déduits de la géométrie mesurée.',
              reviewed: true },
        'zh-Hans': { t: '后',
              b: '仅后方的扬声器，由实测几何推导。',
              reviewed: 'bt' },
    },
    'scene-left': {
        en: { t: 'Left',
              b: 'The left-side speakers only, derived from the measured geometry.' },
        fr: { t: 'Gauche',
              b: 'Les haut-parleurs du côté gauche uniquement, déduits de la géométrie mesurée.',
              reviewed: true },
        'zh-Hans': { t: '左',
              b: '仅左侧的扬声器，由实测几何推导。',
              reviewed: 'bt' },
    },
    'scene-right': {
        en: { t: 'Right',
              b: 'The right-side speakers only, derived from the measured geometry.' },
        fr: { t: 'Droite',
              b: 'Les haut-parleurs du côté droit uniquement, déduits de la géométrie mesurée.',
              reviewed: true },
        'zh-Hans': { t: '右',
              b: '仅右侧的扬声器，由实测几何推导。',
              reviewed: 'bt' },
    },
    'scene-sides': {
        en: { t: 'Sides',
              b: 'The side speakers only, derived from the measured geometry.' },
        fr: { t: 'Côtés',
              b: 'Les haut-parleurs latéraux uniquement, déduits de la géométrie mesurée.',
              reviewed: true },
        'zh-Hans': { t: '侧向',
              b: '仅侧面的扬声器，由实测几何推导。',
              reviewed: 'bt' },
    },
    // {n} is a slot number, substituted literally. The body names the STORE
    // button by the face the reader can actually see, which since the LABELS
    // table landed (canon v2, v1.9.0) is "MÉM." in French — the sentence here
    // said "STORE" until Stage N, from a v1.2.0 comment written when page
    // chrome was still English everywhere.
    'scene-slot': {
        en: { t: 'User scene {n}',
              b: 'Click to recall this stored weight scene. Arm STORE first to capture the current weights into it.' },
        fr: { t: 'Scène utilisateur {n}',
              b: 'Cliquez pour rappeler cette scène de poids enregistrée. Armez d’abord MÉM. pour y enregistrer les poids actuels.',
              reviewed: true },
        'zh-Hans': { t: '用户场景 {n}',
              b: '点击可调出这个已存储的权重场景。'
                + '先让“存储”待命，才能把当前权重写入其中。',
              reviewed: 'bt' },
    },

    // ── Elevation strip ─────────────────────────────────────────────────────
    'elevation': {
        en: { t: 'Elevation',
              b: 'The room side-on — rake line, speaker heights and the source marker. Ear is the listener height under the source; Source is its absolute height.' },
        fr: { t: 'Élévation',
              b: 'La salle vue de côté — ligne d’inclinaison des gradins, hauteurs des haut-parleurs et repère de la source. « Oreille » est la hauteur d’écoute sous la source ; « Source » est sa hauteur absolue.',
              reviewed: true },
        'zh-Hans': { t: '仰角',
              b: '从侧面看到的厅堂：坡度线、各扬声器高度和声源标记。'
                + '“耳”是声源下方的听音高度；“源”是它的绝对高度。',
              reviewed: 'bt' },
    },

    // ── Venue screen ────────────────────────────────────────────────────────
    'rake': {
        en: { t: 'Rake',
              b: 'Audience rake — ear height at the front and rear of the seating. Heights between are interpolated along the room depth.' },
        fr: { t: 'Inclinaison',
              b: 'Inclinaison des gradins — hauteur d’oreille à l’avant et à l’arrière du public. Les hauteurs intermédiaires sont interpolées sur la profondeur de la salle.',
              reviewed: true },
        'zh-Hans': { t: '坡度',
              b: '观众席坡度，即座席前端和后端的耳朵高度。'
                + '中间的高度沿厅堂纵深插值得到。',
              reviewed: 'bt' },
    },
    'delay': {
        en: { t: 'Alignment delay',
              b: 'Per-speaker delay that time-aligns arrivals at one seat. Derive fills all eight from the measured distances; every value stays editable afterwards.' },
        fr: { t: 'Retard d’alignement',
              b: 'Retard par haut-parleur qui aligne temporellement les arrivées à une place donnée. « Calculer » remplit les huit valeurs à partir des distances mesurées ; chaque valeur reste modifiable ensuite.',
              reviewed: true },
        'zh-Hans': { t: '对齐延迟',
              b: '逐扬声器的延迟，使各路声音在某一个座位上同时到达。'
                + '“计算”会依据实测距离填满全部八个值；之后每个值仍可编辑。',
              reviewed: 'bt' },
    },
    'delay-unit': {
        en: { t: 'Delay unit',
              b: 'Show the Delay column in milliseconds or in metres of path difference. Values are stored as milliseconds either way.' },
        fr: { t: 'Unité de retard',
              b: 'Affiche la colonne Retard en millisecondes ou en mètres de différence de trajet. Les valeurs sont enregistrées en millisecondes dans les deux cas.',
              reviewed: true },
        'zh-Hans': { t: '延迟单位',
              b: '把“延迟”列显示为毫秒，或显示为路程差的米数。'
                + '两种情况下数值都以毫秒存储。',
              reviewed: 'bt' },
    },
    'delay-derive': {
        en: { t: 'Derive delays',
              b: 'Fill all eight delays to time-align arrivals at the centre of the array, at the ear height the rake gives that depth. The farthest speaker gets zero. Every value stays editable afterwards.' },
        fr: { t: 'Calculer les retards',
              b: 'Remplit les huit retards afin d’aligner temporellement les arrivées au centre du dispositif, à la hauteur d’oreille que l’inclinaison donne à cette profondeur. Le haut-parleur le plus éloigné reçoit zéro. Chaque valeur reste modifiable ensuite.',
              reviewed: true },
        'zh-Hans': { t: '计算延迟',
              b: '填入全部八个延迟，使各路声音在阵列中心、在坡度给出的该纵深处的耳朵高度上同时到达。'
                + '最远的扬声器取零。之后每个值仍可编辑。',
              reviewed: 'bt' },
    },
    'output-set': {
        en: { t: 'Output set',
              b: 'The surround format the host negotiated — speaker labels must resolve against it.' },
        fr: { t: 'Jeu de sorties',
              b: 'Le format surround négocié par l’hôte — les libellés des haut-parleurs doivent y correspondre.',
              reviewed: true },
        'zh-Hans': { t: '输出集',
              b: '宿主协商得到的环绕格式，扬声器标签必须能与它对应。',
              reviewed: 'bt' },
    },
    'venue-save': {
        en: { t: 'Save venue',
              b: 'Write the 42 measured values to a .venue file — independent of musical presets.' },
        fr: { t: 'Enregistrer le lieu',
              b: 'Écrit les 42 valeurs mesurées dans un fichier .venue — indépendant des préréglages musicaux.',
              reviewed: true },
        'zh-Hans': { t: '保存场地',
              b: '把 42 个实测值写入一个 venue 文件，与音乐预设互不相干。',
              reviewed: 'bt' },
    },
    'venue-load': {
        en: { t: 'Load venue',
              b: 'Load a .venue file. Rejected if its labels do not resolve against the negotiated output set.' },
        fr: { t: 'Charger un lieu',
              b: 'Charge un fichier .venue. Refusé si ses libellés ne correspondent pas au jeu de sorties négocié.',
              reviewed: true },
        'zh-Hans': { t: '载入场地',
              b: '载入一个 venue 文件。'
                + '如果其中的标签无法与协商得到的输出集对应，则会被拒绝。',
              reviewed: 'bt' },
    },
    'preset-list': {
        en: { t: 'Preset',
              b: 'A preset carries the room character, the motion and the four user scenes. Loading one never moves the source, the speaker weights, the output level or the 42 measured venue values.' },
        fr: { t: 'Préréglage',
              b: 'Un préréglage contient le caractère de la salle, le mouvement et les quatre scènes utilisateur. Le charger ne déplace jamais la source, les poids des haut-parleurs, le niveau de sortie ni les 42 valeurs mesurées du lieu.',
              reviewed: false },
        'zh-Hans': { t: '预设',
              b: '预设包含房间特性、运动和四个用户场景。载入预设绝不会移动声源，也不会改变扬声器权重、输出电平或 42 个实测场地值。',
              reviewed: 'mt' },
    },
    'preset-save': {
        en: { t: 'Save as',
              b: 'Save the current settings and user scenes as a user preset under the name on the left. Factory presets are read-only.' },
        fr: { t: 'Enregistrer sous',
              b: 'Enregistre les réglages et les scènes utilisateur actuels comme préréglage utilisateur, sous le nom de gauche. Les préréglages d’usine sont en lecture seule.',
              reviewed: false },
        'zh-Hans': { t: '另存为',
              b: '把当前设置和用户场景以左侧的名称保存为用户预设。出厂预设为只读。',
              reviewed: 'mt' },
    },
    'preset-name': {
        en: { t: 'Preset name',
              b: 'The name Save as writes. A factory name cannot be saved over; an existing user name is replaced.' },
        fr: { t: 'Nom du préréglage',
              b: 'Le nom sous lequel « Enregistrer sous » écrit. Un nom d’usine ne peut pas être écrasé ; un nom utilisateur existant est remplacé.',
              reviewed: false },
        'zh-Hans': { t: '预设名称',
              b: '“另存为”所使用的名称。出厂预设名不能被覆盖；已有的用户预设名会被替换。',
              reviewed: 'mt' },
    },
    'preset-load': {
        en: { t: 'Load preset',
              b: 'Load the selected preset. The venue is untouched.' },
        fr: { t: 'Charger un préréglage',
              b: 'Charge le préréglage sélectionné. Le lieu n’est pas modifié.',
              reviewed: true },
        'zh-Hans': { t: '载入预设',
              b: '载入所选预设。场地不受影响。',
              reviewed: 'bt' },
    },
    'oo-direct': {
        en: { t: 'Direct 1–8',
              b: 'Wire speaker n to physical output n under the measured CoreAudio device order — the one-click fix for a rig cabled 1–8.' },
        fr: { t: 'Direct 1–8',
              b: 'Relie le haut-parleur n à la sortie physique n selon l’ordre de périphérique CoreAudio mesuré — la correction en un clic pour un dispositif câblé de 1 à 8.',
              reviewed: true },
        'zh-Hans': { t: '直达 1–8',
              b: '按实测的 CoreAudio 设备顺序，把扬声器 n 接到物理输出 n，'
                + '这是为按 1 到 8 布线的扩声系统准备的一键修正。',
              reviewed: 'bt' },
    },
    // v1.18.0 — FR / zh-Hans unreviewed ('mt'): no reverse pass yet.
    'oo-bounce': {
        en: { t: 'Bounce 1–8',
              b: 'On: an offline surround bounce in Logic writes file channel n = what output n plays. Logic otherwise files channels 3–6 in a different order from its outputs. Turn off before Freeze or Bounce in Place — those play back by role and would come back swapped. Acts only on the AU in Logic on a 7.1 bus.' },
        fr: { t: 'Export 1–8',
              b: 'Activé : un export surround hors ligne dans Logic écrit sur le canal n du fichier ce que joue la sortie n. Sinon, Logic range les canaux 3 à 6 du fichier dans un autre ordre que ses sorties. À désactiver avant un Freeze ou un Bounce in Place — ils sont relus par rôle et reviendraient permutés. N’agit que sur l’AU dans Logic, sur un bus 7.1.',
              reviewed: false },
        'zh-Hans': { t: '导出 1–8',
              b: '开启时，Logic 中的离线环绕导出会把输出 n 播放的内容写入文件第 n 声道。'
                + '否则 Logic 写入文件的第 3–6 声道顺序与其输出不同。'
                + '冻结或原位导出前请关闭——它们按角色回放，会被调换。'
                + '仅在 Logic 中、7.1 总线上的 AU 生效。',
              reviewed: 'mt' },
    },
    'oo-roles': {
        en: { t: 'Roles',
              b: 'Restore the factory surround-role labels.' },
        fr: { t: 'Rôles',
              b: 'Rétablit les libellés de rôles surround d’usine.',
              reviewed: true },
        'zh-Hans': { t: '角色',
              b: '恢复出厂的环绕角色标签。',
              reviewed: 'bt' },
    },
    // v1.16.0 — the Factory venue pair. zh-Hans at 'mt' (glossary roots 出厂 /
    // 场地 / 默认), fr unreviewed: neither has had its reverse pass yet.
    'room-placeholder': {
        en: { t: 'Default venue',
              b: 'Load the built-in Roy Barnett estimate — a placeholder, not a measurement. Labels are kept; trims and delays reset.' },
        fr: { t: 'Lieu par défaut',
              b: 'Charge l’estimation intégrée de Roy Barnett — une valeur provisoire, pas une mesure. Les libellés sont conservés ; les corrections de niveau et les délais sont remis à zéro.',
              reviewed: false },
        'zh-Hans': { t: '默认场地',
              b: '载入内置的 Roy Barnett 估算布局——这是占位值，不是实测值。保留标签；电平修正和延迟归零。',
              reviewed: 'mt' },
    },
    'room-ring': {
        en: { t: 'Flat ring',
              b: 'Load a generic ring: eight speakers 45° apart on a 5 m circle, at ear height, over a flat floor. Speaker 1 is front-left, then clockwise. Labels are kept; trims and delays reset.' },
        fr: { t: 'Anneau plat',
              b: 'Charge un anneau générique : huit haut-parleurs espacés de 45° sur un cercle de 5 m, à hauteur d’oreille, sur un sol plat. Le haut-parleur 1 est à l’avant gauche, puis dans le sens horaire. Les libellés sont conservés ; les corrections de niveau et les délais sont remis à zéro.',
              reviewed: false },
        'zh-Hans': { t: '平面环形',
              b: '载入通用环形布局：八只扬声器以 45° 间隔分布在半径 5 m 的圆上，位于耳朵高度，地面平坦。扬声器 1 在左前方，然后按顺时针排列。保留标签；电平修正和延迟归零。',
              reviewed: 'mt' },
    },
    'ping-grid': {
        en: { t: 'Verify ping',
              b: 'Sound a confirmation ping from one speaker. The lit number is what the plugin reports playing — never a timer.' },
        fr: { t: 'Ping de vérification',
              b: 'Émet un ping de confirmation depuis un haut-parleur. Le numéro allumé est celui que le plugin déclare en train de jouer — jamais une minuterie.',
              reviewed: true },
        'zh-Hans': { t: '验证激励',
              b: '从某一个扬声器发出一次确认激励。'
                + '亮起的编号是插件报告正在播放的那一个，而不是一个计时器。',
              reviewed: 'bt' },
    },
    'ping-auto': {
        en: { t: 'Auto ping',
              b: 'Step the ping around all eight speakers in order.' },
        fr: { t: 'Ping automatique',
              b: 'Fait passer le ping successivement sur les huit haut-parleurs, dans l’ordre.',
              reviewed: true },
        'zh-Hans': { t: '自动激励',
              b: '让激励按顺序依次经过全部八个扬声器。',
              reviewed: 'bt' },
    },
    'ping-stop': {
        en: { t: 'Stop',
              b: 'Stop the ping.' },
        fr: { t: 'Arrêter',
              b: 'Arrête le ping.',
              reviewed: true },
        'zh-Hans': { t: '停止',
              b: '停止激励。',
              reviewed: 'bt' },
    },

    // ── Footer readouts ─────────────────────────────────────────────────────
    'readout-source': {
        en: { t: 'Source',
              b: 'The source position in metres, resolved against the live venue geometry.' },
        fr: { t: 'Source',
              b: 'La position de la source en mètres, rapportée à la géométrie du lieu en temps réel.',
              reviewed: true },
        'zh-Hans': { t: '源',
              b: '以米表示的声源位置，按实时的场地几何解算。',
              reviewed: 'bt' },
    },
    'readout-envelope': {
        en: { t: 'Envelope',
              b: 'The drawn plan extent in metres — the speaker bounding box plus its margin.' },
        fr: { t: 'Enveloppe',
              b: 'L’étendue du plan dessiné en mètres — le rectangle englobant des haut-parleurs augmenté de sa marge.',
              reviewed: true },
        'zh-Hans': { t: '包络',
              b: '绘制的平面图范围，以米为单位，即扬声器包围盒加上它的边距。',
              reviewed: 'bt' },
    },
});

// [selector, key] or [selector, key, wrapperSelector] or
// [selector, key, wrapperSelector, vars].
//
// The selector is the BINDING SITE. It is a selector rather than a
// key-on-the-element attribute because several tips here attach to elements the
// markup does not give an id — the ten `.cell` control groups, the venue rake
// and delay rows, the ping grid — and the wrapper form reaches them from the
// control they already contain. Everything with an id simply uses '#<id>'.
//
// `vars` is static data. A var value is substituted literally by tr() unless it
// is itself an I18N key, in which case it resolves against the CURRENT
// language; O-Octagon's two parameterised entries both take a plain number.
// ============================================================================
// LABELS — the page's own captions, English + French (canon v2, v1.9.0)
//
// Separate from I18N because the two tables answer different questions. I18N
// holds hover-help: a TITLE and a BODY, prose, read only when the pointer
// rests. LABELS holds the words printed ON the control — one string, no body,
// and every one of them occupies a box whose width the layout depends on.
//
// trLabel() falls back to I18N, so a control whose tooltip TITLE already IS its
// label carries ONE key rather than two copies of the same string in two tables
// drifting apart. THE REUSE RULE, settled in Stage F and applied here: a label
// reuses a tooltip key only where the string is right in BOTH languages. An
// English-only match is not enough. #ctl-rolloff was the worked example here
// through v1.11.0, and Stage N retired it: the cell measures 88 px, not the 72
// this paragraph claimed, so the root "Décroissance" (81.59 px) fits and the
// separate label.rolloff entry now carries the SAME string as the tip title.
// The entry is kept rather than folded into the reuse, because the reason to
// keep it is unchanged — a future tooltip edit must not silently resize a cell.
// #ctl-motionPath is the live example: "Trajectoire" is 66.73 px in a 52 px
// box, so label.motionPath keeps its own, shorter caption.
//
// ALL FRENCH IS MACHINE-DRAFTED AND FLAGGED `reviewed: false`. No native
// speaker has read one. Entries whose French was chosen with WIDTH as a
// constraint say so at the entry — those are the ones a reviewer should
// challenge first.
//
// EVERY `en` VALUE WAS MOVED, NEVER RE-TYPED: each came out of
// scripts/i18n-extract.js's inventory of index.html, and the generated table
// was compared back against the markup before it was pasted.
// ============================================================================

// The eight speaker rows in the Venue table carry six accessible names each,
// and the eight weight cells one each — 56 of this plugin's 89 aria-labels.
// GENERATED FROM A TEMPLATE, not transcribed 56 times, for the reason §21 of
// ui_frontend_check gives about the module registry: a transcribed list is a
// list that goes stale in one row and passes every gate.
//
// They are generated rather than carrying one parameterised key with {n},
// because canon v2's applyI18nAttributes() calls trLabel(key, lang, null) —
// an ATTRIBUTE sweep has no vars argument. A {n} key would render the literal
// "Speaker {n} X metres" into the accessible name, which is worse than English.
// The eight speaker rows in the Venue table carry six accessible names each,
// and the eight weight cells one each — 56 of this plugin's 89 aria-labels.
// GENERATED FROM A TEMPLATE, not transcribed 56 times, for the reason §21 of
// ui_frontend_check gives about the module registry: a transcribed list is a
// list that goes stale in one row and passes every gate.
//
// They are generated rather than carrying ONE parameterised key with {n},
// because canon v2's applyI18nAttributes() calls trLabel(key, lang, null) — an
// ATTRIBUTE sweep has no vars argument. A {n} key would put the literal
// "Speaker {n} X metres" into the accessible name, which is worse than English.
//
// THE GENERATORS LIVE INSIDE THE EXPORT DECLARATION, not above it. assertion 7
// of scripts/check-i18n.js bans every top-level statement here that is not an
// export, and it is right to: this module must never self-execute
// (pattern_module_toplevel_init_tdz). A top-level `const f = (n) => [...]` is
// inert in fact, but "this particular top-level statement is harmless" is the
// judgement the rule exists to refuse.

export const LABELS = Object.freeze({

    // ...spread in, so the whole table is still ONE export declaration.

    // ── Header ──────────────────────────────────────────────────────────────
    // The product name itself is I18N_EXEMPT; only the strapline is localized.
    'label.subtitle':    { en: { t: 'Eight · Channel DBAP' },
                           fr: { t: 'DBAP · Huit canaux', reviewed: true },
                           'zh-Hans': { t: '八 · 通道 DBAP', reviewed: 'bt' } },
    'aria.screens':      { en: { t: 'Screen' },  fr: { t: 'Écran', reviewed: true },
                                                 'zh-Hans': { t: '屏幕', reviewed: 'bt' } },

    // ── Settings popover ────────────────────────────────────────────────────
    // 'lang-select', 'tips-toggle' and 'settings' come from I18N through
    // trLabel's fallback: their tooltip titles ARE these captions, in both
    // languages. The two BUTTON faces do not — a tip title of "Hover help"
    // is not the word printed on the On button.
    'aria.lang-select':  { en: { t: 'Hover help language' },
                           fr: { t: 'Langue des infobulles', reviewed: true },
                           'zh-Hans': { t: '悬停帮助语言', reviewed: 'bt' } },
    'label.on':          { en: { t: 'On' },  fr: { t: 'Marche', reviewed: true },
                                             'zh-Hans': { t: '开', reviewed: 'bt' } },
    'label.off':         { en: { t: 'Off' }, fr: { t: 'Arrêt',  reviewed: true },
                                             'zh-Hans': { t: '关', reviewed: 'bt' } },

    // ── The three frame banners ─────────────────────────────────────────────
    // The TAGS are small-caps badges in a fixed-width slot, so each French tag
    // was chosen to sit inside the English one's box wherever it could.
    'label.safe-tag':    { en: { t: 'SAFE' },    fr: { t: 'REPLI',    reviewed: true },
                                                 'zh-Hans': { t: '安全', reviewed: 'bt' } },
    'label.safe-copy':   { en: { t: 'Stereo fold — not the 8 · channel rig' },
                           fr: { t: 'Repli stéréo — pas le dispositif à 8 · canaux', reviewed: true },
                           'zh-Hans': { t: '立体声折叠，不是 8 · 通道扩声系统', reviewed: 'bt' } },
    'label.map-tag':     { en: { t: 'MAP' },     fr: { t: 'AFFECT.',  reviewed: true },
                                                 'zh-Hans': { t: '映射', reviewed: 'bt' } },
    'label.monitor-tag': { en: { t: 'MONITOR' }, fr: { t: 'CONTRÔLE', reviewed: true },
                                                 'zh-Hans': { t: '监听', reviewed: 'bt' } },

    // The MAP banner's copy half. C++ sends a REASON CODE, never prose — see
    // MAP_REASON_COPY's replacement in app.js — so each code gets two entries:
    // one bare, one naming the row. TWO KEYS RATHER THAN A {n} THAT IS
    // SOMETIMES ABSENT, because contract §6 authors around the inflection
    // instead of engineering it, and because assertion 13 rejects the ternary
    // that a single key would need at its call site.
    'map.notEightChannels':     { en: { t: 'output set is not 8 channels' },
                                  fr: { t: 'le jeu de sorties n’a pas 8 canaux', reviewed: true },
                                  'zh-Hans': { t: '输出集不是 8 通道', reviewed: 'bt' } },
    'map.notEightChannels.spk': { en: { t: 'output set is not 8 channels — speaker {n}' },
                                  fr: { t: 'le jeu de sorties n’a pas 8 canaux — haut-parleur {n}', reviewed: true },
                                  'zh-Hans': { t: '输出集不是 8 通道——扬声器 {n}', reviewed: 'bt' } },
    'map.labelNotInSet':        { en: { t: 'label not in the negotiated set' },
                                  fr: { t: 'libellé absent du jeu négocié', reviewed: true },
                                  'zh-Hans': { t: '标签不在协商得到的集合中', reviewed: 'bt' } },
    'map.labelNotInSet.spk':    { en: { t: 'label not in the negotiated set — speaker {n}' },
                                  fr: { t: 'libellé absent du jeu négocié — haut-parleur {n}', reviewed: true },
                                  'zh-Hans': { t: '标签不在协商得到的集合中——扬声器 {n}', reviewed: 'bt' } },
    'map.duplicateLabel':       { en: { t: 'duplicate label' },
                                  fr: { t: 'libellé en double', reviewed: true },
                                  'zh-Hans': { t: '标签重复', reviewed: 'bt' } },
    'map.duplicateLabel.spk':   { en: { t: 'duplicate label — speaker {n}' },
                                  fr: { t: 'libellé en double — haut-parleur {n}', reviewed: true },
                                  'zh-Hans': { t: '标签重复——扬声器 {n}', reviewed: 'bt' } },

    // The MONITOR banner's copy half and the Venue rail's state line. Both are
    // written by renderMonitor() through setLabel(), so the language sweep owns
    // them: through v1.8.0 they were JS literals, which would have left the
    // banner stranded in English the instant the selector fired mid-fold.
    'monitor.folding':     { en: { t: 'Headphone fold — rig outputs muted' },
                             fr: { t: 'Repli casque — sorties du dispositif coupées', reviewed: true },
                             'zh-Hans': { t: '耳机折叠——扩声系统输出已静音', reviewed: 'bt' } },
    // WIDTH, and it is the widest string on the whole page. The full form
    // "Désactivé pour l’export hors ligne — l’export est propre" measures
    // 370.8 px against the English 311.2, which puts the banner at 461.7 in a
    // 1100 px header that already carries the title, the tab pair and the gear.
    // Shortened ONCE, here, in the table — never chosen at runtime (D-04).
    'monitor.suppressed':  { en: { t: 'Suppressed for offline render — bounce is clean' },
                             fr: { t: 'Désactivé hors ligne — l’export est propre', reviewed: true },
                             'zh-Hans': { t: '离线渲染时停用——导出干净', reviewed: 'bt' } },
    'monitor.unavailable': { en: { t: 'unavailable on this output' },
                             fr: { t: 'indisponible sur cette sortie', reviewed: true },
                             'zh-Hans': { t: '此输出上不可用', reviewed: 'bt' } },
    'monitor.armed':       { en: { t: 'armed — suppressed offline' },
                             fr: { t: 'armé — désactivé hors ligne', reviewed: true },
                             'zh-Hans': { t: '已待命——离线时停用', reviewed: 'bt' } },
    'monitor.folding.rail':{ en: { t: 'folding to outputs 1–2' },
                             fr: { t: 'repli vers les sorties 1–2', reviewed: true },
                             'zh-Hans': { t: '正折叠到输出 1–2', reviewed: 'bt' } },
    'monitor.off':         { en: { t: 'off' }, fr: { t: 'désactivé', reviewed: true },
                                               'zh-Hans': { t: '关', reviewed: 'bt' } },

    // v1.11.0 — the stereo-bus binaural arm. The banner's copy half and the
    // rail line, through the same renderMonitor() / setLabel() path.
    // WIDTH, as monitor.suppressed: the header already carries the title, the tab pair and
    // the gear, and check-ui-labels measured the long form ("Repli binaural du dispositif à
    // 8 · canaux — bus stéréo", 358 px) crossing the 1100 px frame. Shortened ONCE, here.
    'monitor.binaural':    { en: { t: 'Binaural fold — stereo bus, not the rig' },
                             fr: { t: 'Repli binaural — bus stéréo, pas le dispositif', reviewed: true },
                             'zh-Hans': { t: '双耳折叠——立体声总线，而非扩声系统', reviewed: 'bt' } },
    'monitor.binaural.rail':{ en: { t: 'binaural on the stereo bus' },
                             fr: { t: 'binaural sur le bus stéréo', reviewed: true },
                             'zh-Hans': { t: '立体声总线上的双耳折叠', reviewed: 'bt' } },

    // ── Room screen: the plan, the puck, the weights ────────────────────────
    'aria.puck':         { en: { t: 'Source position' },
                           fr: { t: 'Position de la source', reviewed: true },
                           'zh-Hans': { t: '声源位置', reviewed: 'bt' } },
    ...Object.fromEntries([1, 2, 3, 4, 5, 6, 7, 8].flatMap((n) => [
        [`aria.w${n}`, { en: { t: `Weight ${n}` },
                         fr: { t: `Poids ${n}`, reviewed: true },
                         'zh-Hans': { t: `权重 ${n}`, reviewed: 'bt' } }],
    ])),

    // The speaker→output popover.
    'label.speaker':     { en: { t: 'Speaker' },  fr: { t: 'H.-parleur', reviewed: true },
                                                  'zh-Hans': { t: '扬声器', reviewed: 'bt' } },
    // WIDTH: the caption sits in a 3-part title line inside a 168 px popover;
    // "Haut-parleur" is the correct full form and is used everywhere it fits.
    'label.to-output':   { en: { t: '→ output' }, fr: { t: '→ sortie', reviewed: true },
                                                  'zh-Hans': { t: '→ 输出', reviewed: 'bt' } },
    'label.out-pop-note':{ en: { t: 'CoreAudio order · confirm with ping' },
                           fr: { t: 'Ordre CoreAudio · à confirmer par le ping', reviewed: true },
                           'zh-Hans': { t: 'CoreAudio 顺序 · 用激励确认', reviewed: 'bt' } },

    // The plan caption. "Plan" is the same word in both languages.
    'label.plan':        { en: { t: 'Plan' },  fr: { t: 'Plan', sameAsEn: true, reviewed: true },
                                               'zh-Hans': { t: '平面图', reviewed: 'bt' } },
    'label.field':       { en: { t: 'Field' }, fr: { t: 'Champ', reviewed: true },
                                               'zh-Hans': { t: '声场', reviewed: 'bt' } },

    // ── Controls column ─────────────────────────────────────────────────────
    'aria.gtabs':        { en: { t: 'Position or Motion' },
                           fr: { t: 'Position ou mouvement', reviewed: true },
                           'zh-Hans': { t: '位置或运动', reviewed: 'bt' } },
    // 'gtab-position', 'gtab-motion', 'srcX', 'srcY', 'srcZ', 'width',
    // 'decorr', 'motionOn', 'motionPath', 'motionSync', 'motionRate',
    // 'motionSize', 'motionRatio', 'motionAngle', 'motionHeight',
    // 'motionPhase', 'motionSeed', 'blur', 'airAmount' and 'outputGain' all
    // reuse their I18N tip title: identical in BOTH languages, and every one
    // fits its cell.
    //
    // These do NOT reuse, and each says why.
    // MEASURED, not inherited (Stage N): the cell's content box is 88 px, and
    // "Décroissance" is 81.59 px in it — 6.41 px of clearance, nowrap,
    // overflow: visible. It carries the same string as the tip title so the
    // caption and the aria-label (which reads that title) are one name; the
    // entry stays separate only so a tooltip edit cannot resize the cell.
    'label.rolloff':     { en: { t: 'Rolloff' },
                           fr: { t: 'Décroissance', reviewed: true,
                                 termNote: 'DBAP distance rolloff — a dB-per-doubling attenuation law, not a filter slope; this page has a real filter (Air) and Pente would name that instead' },
                           'zh-Hans': { t: '滚降', reviewed: 'bt' } },
    // THE REUSE RULE, applied. "Trajectoire" is right for a sentence and
    // measures 66.73 px in a caption track that reaches 52 even after v1.8.0
    // widened it (Stage N re-measured: 66.73, not the 66.7 recorded here —
    // the number held). Stage N moved the TIP TITLE to "Tracé" to match this
    // caption, because the select's aria-label reads that title and a caption
    // the accessible name does not contain is a WCAG 2.5.3 miss. "Tracé" is the better caption in
    // its own right — the plugin's own English internals call this the TRACE
    // (refreshTrace, TRACE_SHAPE_IDS) — so this is a case where the width
    // constraint and the better French agree, which is the only kind of
    // width-driven wording that should not worry a reviewer. Same shape as
    // Stage F's "Suivi tonal", and it is recorded here for the same reason. */
    'label.motionPath':  { en: { t: 'Path' },       fr: { t: 'Tracé', reviewed: true },
                                                    'zh-Hans': { t: '路径', reviewed: 'bt' } },
    // The tip title is the full "Hull attenuation"; the cell carries the
    // abbreviation the English markup already used.
    'label.hullAtten':   { en: { t: 'Hull Atten' }, fr: { t: 'Att. env.', reviewed: true },
                                                    'zh-Hans': { t: '外壳衰减', reviewed: 'bt' } },
    'aria.hullAtten':    { en: { t: 'Hull Atten' },
                           fr: { t: 'Atténuation hors enveloppe', reviewed: true },
                           'zh-Hans': { t: '外壳衰减', reviewed: 'bt' } },

    // Group headings. None of these has a tooltip of its own.
    'label.group.solve':   { en: { t: 'Solve' },    fr: { t: 'Calcul', reviewed: true },
                                                    'zh-Hans': { t: '解算', reviewed: 'bt' } },
    'label.group.space':   { en: { t: 'Space' },    fr: { t: 'Espace', reviewed: true },
                                                    'zh-Hans': { t: '空间', reviewed: 'bt' } },
    'label.group.output':  { en: { t: 'Output' },   fr: { t: 'Sortie', reviewed: true },
                                                    'zh-Hans': { t: '输出', reviewed: 'bt' } },
    'label.group.scenes':  { en: { t: 'Scenes' },   fr: { t: 'Scènes', reviewed: true },
                                                    'zh-Hans': { t: '场景', reviewed: 'bt' } },

    // ── Scenes row ──────────────────────────────────────────────────────────
    // UPPERCASE IS AUTHORED, not a text-transform: these seven captions are the
    // literal strings §36 of ui_frontend_check greps for as `>ALL<`, so the
    // French halves are authored uppercase too rather than relying on CSS that
    // is not there.
    'aria.scene-store':  { en: { t: 'Arm store' },     fr: { t: 'Armer la mémorisation', reviewed: true },
                                                       'zh-Hans': { t: '存储待命', reviewed: 'bt' } },
    'aria.scene-row':    { en: { t: 'Weight scenes' }, fr: { t: 'Scènes de poids', reviewed: true },
                                                       'zh-Hans': { t: '权重场景', reviewed: 'bt' } },
    'label.store':       { en: { t: 'STORE' }, fr: { t: 'MÉM.',   reviewed: true },
                                               'zh-Hans': { t: '存储', reviewed: 'bt' } },
    'label.all':         { en: { t: 'ALL' },   fr: { t: 'TOUS',   reviewed: true },
                                               'zh-Hans': { t: '全部', reviewed: 'bt' } },
    'label.front':       { en: { t: 'FRONT' }, fr: { t: 'AVANT',  reviewed: true },
                                               'zh-Hans': { t: '前', reviewed: 'bt' } },
    'label.rear':        { en: { t: 'REAR' },  fr: { t: 'ARR.',   reviewed: true },
                                               'zh-Hans': { t: '后', reviewed: 'bt' } },
    'label.left':        { en: { t: 'LEFT' },  fr: { t: 'GAUCHE', reviewed: true },
                                               'zh-Hans': { t: '左', reviewed: 'bt' } },
    'label.right':       { en: { t: 'RIGHT' }, fr: { t: 'DROITE', reviewed: true },
                                               'zh-Hans': { t: '右', reviewed: 'bt' } },
    'label.sides':       { en: { t: 'SIDES' }, fr: { t: 'CÔTÉS',  reviewed: true },
                                               'zh-Hans': { t: '侧向', reviewed: 'bt' } },

    // ── Elevation strip ─────────────────────────────────────────────────────
    'label.ear':         { en: { t: 'Ear' },    fr: { t: 'Oreille', reviewed: true },
                                                'zh-Hans': { t: '耳', reviewed: 'bt' } },
    'label.source':      { en: { t: 'Source' }, fr: { t: 'Source', sameAsEn: true, reviewed: true },
                                                'zh-Hans': { t: '源', reviewed: 'bt' } },
    'label.envelope':    { en: { t: 'Envelope' }, fr: { t: 'Enveloppe', reviewed: true },
                                                  'zh-Hans': { t: '包络', reviewed: 'bt' } },

    // ── Venue screen: the table head ────────────────────────────────────────
    'label.vcol.label':  { en: { t: 'Label' },   fr: { t: 'Libellé', reviewed: true },
                                                 'zh-Hans': { t: '标签', reviewed: 'bt' } },
    'label.vcol.trim':   { en: { t: 'Trim dB' }, fr: { t: 'Corr. dB', reviewed: true },
                                                 'zh-Hans': { t: '微调 dB', reviewed: 'bt' } },
    // SPLIT OUT OF ITS <th>. The header cell holds this caption AND the
    // #vcol-delay-unit value span, so the caption needed its own leaf: a keyed
    // element with element children would have its siblings deleted by
    // applyLabel's textContent write. §6 of ui_frontend_check asserts the split.
    'label.vcol.delay':  { en: { t: 'Delay' },
                           fr: { t: 'Retard', reviewed: true,
                                 termNote: 'loudspeaker alignment delay, not the effect — the glossary names this plugin as the case' },
                           'zh-Hans': { t: '延迟', reviewed: 'bt' } },
    'label.vcol.class':  { en: { t: 'Class' },   fr: { t: 'Classe', reviewed: true },
                                                 'zh-Hans': { t: '类别', reviewed: 'bt' } },

    ...Object.fromEntries([1, 2, 3, 4, 5, 6, 7, 8].flatMap((n) => [
        [`aria.spk${n}.label`, { en: { t: `Speaker ${n} channel label` },
                                 fr: { t: `Libellé de canal du haut-parleur ${n}`, reviewed: true },
                                 'zh-Hans': { t: `扬声器 ${n} 的通道标签`, reviewed: 'bt' } }],
        [`aria.spk${n}.x`,     { en: { t: `Speaker ${n} X metres` },
                                 fr: { t: `Haut-parleur ${n}, X en mètres`, reviewed: true },
                                 'zh-Hans': { t: `扬声器 ${n}，X 坐标（米）`, reviewed: 'bt' } }],
        [`aria.spk${n}.y`,     { en: { t: `Speaker ${n} Y metres` },
                                 fr: { t: `Haut-parleur ${n}, Y en mètres`, reviewed: true },
                                 'zh-Hans': { t: `扬声器 ${n}，Y 坐标（米）`, reviewed: 'bt' } }],
        [`aria.spk${n}.z`,     { en: { t: `Speaker ${n} Z metres` },
                                 fr: { t: `Haut-parleur ${n}, Z en mètres`, reviewed: true },
                                 'zh-Hans': { t: `扬声器 ${n}，Z 坐标（米）`, reviewed: 'bt' } }],
        [`aria.spk${n}.trim`,  { en: { t: `Speaker ${n} trim dB` },
                                 fr: { t: `Haut-parleur ${n}, correction en dB`, reviewed: true },
                                 'zh-Hans': { t: `扬声器 ${n}，微调电平（dB）`, reviewed: 'bt' } }],
        [`aria.spk${n}.delay`, { en: { t: `Speaker ${n} alignment delay` },
                                 fr: { t: `Haut-parleur ${n}, retard d’alignement`, reviewed: true },
                                 'zh-Hans': { t: `扬声器 ${n}，对齐延迟`, reviewed: 'bt' } }],
    ])),

    // ── Venue screen: the rail ──────────────────────────────────────────────
    'aria.rake-front':   { en: { t: 'Rake front metres' },
                           fr: { t: 'Inclinaison, avant en mètres', reviewed: true },
                           'zh-Hans': { t: '坡度，前端米数', reviewed: 'bt' } },
    'aria.rake-rear':    { en: { t: 'Rake rear metres' },
                           fr: { t: 'Inclinaison, arrière en mètres', reviewed: true },
                           'zh-Hans': { t: '坡度，后端米数', reviewed: 'bt' } },
    // The rake row's two keys are Title Case where the scenes row is uppercase,
    // and they are different words in French too, so they are separate keys.
    'label.rake-front':  { en: { t: 'Front' }, fr: { t: 'Avant',   reviewed: true },
                                               'zh-Hans': { t: '前', reviewed: 'bt' } },
    'label.rake-rear':   { en: { t: 'Rear' },  fr: { t: 'Arrière', reviewed: true },
                                               'zh-Hans': { t: '后', reviewed: 'bt' } },
    // The tip title is the full "Alignment delay"; the rail caption is short.
    'label.delay':       { en: { t: 'Delay' },
                           fr: { t: 'Retard', reviewed: true,
                                 termNote: 'loudspeaker alignment delay, not the effect — the glossary names this plugin as the case' },
                           'zh-Hans': { t: '延迟', reviewed: 'bt' } },
    'label.derive':      { en: { t: 'Derive' }, fr: { t: 'Calculer', reviewed: true },
                                                'zh-Hans': { t: '计算', reviewed: 'bt' } },
    // The tip title is "Output set"; the caption is the one word.
    'label.set':         { en: { t: 'Set' },    fr: { t: 'Jeu', reviewed: true },
                                                'zh-Hans': { t: '输出集', reviewed: 'bt' } },

    'label.group.venue-file':   { en: { t: 'Venue file' },
                                  fr: { t: 'Fichier de lieu', reviewed: true },
                                  'zh-Hans': { t: '场地文件', reviewed: 'bt' } },
    'label.group.preset':       { en: { t: 'Preset' },  fr: { t: 'Préréglage', reviewed: true },
                                                        'zh-Hans': { t: '预设', reviewed: 'bt' } },
    'label.group.output-order': { en: { t: 'Output order' },
                                  fr: { t: 'Ordre des sorties', reviewed: true },
                                  'zh-Hans': { t: '输出顺序', reviewed: 'bt' } },
    'label.group.ping':         { en: { t: 'Ping' },
                                  fr: { t: 'Ping', sameAsEn: true, reviewed: true },
                                  'zh-Hans': { t: '激励', reviewed: 'bt' } },
    'label.group.monitor':      { en: { t: 'Monitor' }, fr: { t: 'Contrôle', reviewed: true },
                                                        'zh-Hans': { t: '监听', reviewed: 'bt' } },

    // RE-MEASURED at Stage N, and the v1.9.0 defence above it did not hold. The
    // venue and preset rows are 278 px, each .vbtn is 133 px border-box with a
    // 121 px content box, and "Enregistrer" is 72.83 px in it — 48 px clear.
    // "Charger" is 46.34. Both ROOT terms fit, so both are used: the caption is
    // now literally contained in its own tip title ("Enregistrer le lieu",
    // "Charger un préréglage"), which "Enreg." and "Ouvrir" were not.
    // Three sibling plugins still ship the abbreviations; converging them is a
    // suite decision, recorded in the Stage N report rather than taken here.
    'label.save':        { en: { t: 'Save' },   fr: { t: 'Enregistrer', reviewed: true },
                                                'zh-Hans': { t: '保存', reviewed: 'bt' } },
    'label.load':        { en: { t: 'Load' },   fr: { t: 'Charger', reviewed: true },
                                                'zh-Hans': { t: '载入', reviewed: 'bt' } },
    'label.auto':        { en: { t: 'Auto' },   fr: { t: 'Auto', sameAsEn: true, reviewed: true },
                                                'zh-Hans': { t: '自动', reviewed: 'bt' } },
    'label.headphones':  { en: { t: 'Headphones' }, fr: { t: 'Casque', reviewed: true },
                                                    'zh-Hans': { t: '耳机', reviewed: 'bt' } },

    // The output-order advisory line, written by venue.js on the completion of
    // applyOutputOrderPreset. Localized through window.__setLabel for the same
    // reason the monitor line is: an English literal here is stranded English.
    'oo.direct':         { en: { t: 'direct 1–8' }, fr: { t: 'direct 1–8', sameAsEn: true, reviewed: true },
                                                    'zh-Hans': { t: '直达 1–8', reviewed: 'bt' } },
    'oo.roles':          { en: { t: 'roles' },   fr: { t: 'rôles', reviewed: true },
                                                 'zh-Hans': { t: '角色', reviewed: 'bt' } },
    'room.placeholder':  { en: { t: 'default venue loaded' },
                           fr: { t: 'lieu par défaut chargé', reviewed: false },
                           'zh-Hans': { t: '已载入默认场地', reviewed: 'mt' } },
    'room.ring':         { en: { t: 'flat ring loaded' },
                           fr: { t: 'anneau plat chargé', reviewed: false },
                           'zh-Hans': { t: '已载入平面环形', reviewed: 'mt' } },

    // v1.13.2 (B7) — the Venue file rail's result line, written by venue.js on
    // the completion of saveVenue / loadVenue (and, for the two failure codes,
    // by its refusal ladder wherever a .venue code can arrive). SHORT BY
    // CONSTRUCTION: the rail is 300 px of 11 px mono, about 40 characters before
    // the line wraps. Through v1.13.1 all of these outcomes were silent.
    'vfile.saved':       { en: { t: 'saved' },   fr: { t: 'enregistré', reviewed: false },
                                                 'zh-Hans': { t: '已保存', reviewed: 'bt' } },
    'vfile.loaded':      { en: { t: 'loaded' },  fr: { t: 'chargé', reviewed: false },
                                                 'zh-Hans': { t: '已载入', reviewed: 'bt' } },
    'vfile.forward':     { en: { t: 'loaded — newer format, check values' },
                           fr: { t: 'chargé — format plus récent, à vérifier', reviewed: false },
                           'zh-Hans': { t: '已载入——格式较新，请检查数值', reviewed: 'bt' } },
    'vfile.malformed':   { en: { t: 'invalid venue file — nothing changed' },
                           fr: { t: 'fichier invalide — lieu inchangé', reviewed: false },
                           'zh-Hans': { t: '无效的场地文件——未作更改', reviewed: 'bt' } },
    'vfile.unreadable':  { en: { t: 'could not read the file' },
                           fr: { t: 'lecture du fichier impossible', reviewed: false },
                           'zh-Hans': { t: '无法读取文件', reviewed: 'bt' } },
    'vfile.writeFailed': { en: { t: 'could not write the file' },
                           fr: { t: 'écriture du fichier impossible', reviewed: false },
                           'zh-Hans': { t: '无法写入文件', reviewed: 'bt' } },

    // v1.14.0 (B3/U4) — the preset rail. "Save as" writes the NAME FIELD; the
    // result line (#vpreset-state) is written by venue.js through setLabel, ONE
    // line, ellipsized, so the rail never grows. The group captions and the
    // placeholder are hidden data-i18n spans copied onto the <optgroup>/<option>.
    // zh-Hans at 'mt': drafted with the glossary (出厂 / 用户 / 预设), not yet
    // through an independent reverse pass.
    'label.saveAs':      { en: { t: 'Save as' }, fr: { t: 'Enregistrer sous', reviewed: false },
                                                 'zh-Hans': { t: '另存为', reviewed: 'mt' } },
    'preset.namePlaceholder': { en: { t: 'name' }, fr: { t: 'nom', reviewed: false },
                                                   'zh-Hans': { t: '名称', reviewed: 'mt' } },
    'preset.group.factory': { en: { t: 'Factory' }, fr: { t: 'Usine', reviewed: false },
                                                    'zh-Hans': { t: '出厂', reviewed: 'mt' } },
    'preset.group.user':    { en: { t: 'User' }, fr: { t: 'Utilisateur', reviewed: false },
                                                 'zh-Hans': { t: '用户', reviewed: 'mt' } },
    'preset.unsaved':    { en: { t: '— unsaved —' }, fr: { t: '— non enregistré —', reviewed: false },
                                                     'zh-Hans': { t: '——未保存——', reviewed: 'mt' } },
    'preset.idle':       { en: { t: '—' }, fr: { t: '—', sameAsEn: true, reviewed: false },
                                           'zh-Hans': { t: '—', reviewed: 'mt' } },
    'preset.saved':      { en: { t: 'saved' },  fr: { t: 'enregistré', reviewed: false },
                                                'zh-Hans': { t: '已保存', reviewed: 'mt' } },
    'preset.loaded':     { en: { t: 'loaded' }, fr: { t: 'chargé', reviewed: false },
                                                'zh-Hans': { t: '已载入', reviewed: 'mt' } },
    'preset.readOnly':   { en: { t: 'factory presets are read-only' },
                           fr: { t: 'préréglages d’usine en lecture seule', reviewed: false },
                           'zh-Hans': { t: '出厂预设为只读', reviewed: 'mt' } },
    'preset.replaces':   { en: { t: 'replaces the user preset' },
                           fr: { t: 'remplace le préréglage utilisateur', reviewed: false },
                           'zh-Hans': { t: '将替换该用户预设', reviewed: 'mt' } },
    'preset.factoryName': { en: { t: 'factory name — choose a new one' },
                            fr: { t: 'nom d’usine — choisissez-en un autre', reviewed: false },
                            'zh-Hans': { t: '这是出厂预设名——请另取名称', reviewed: 'mt' } },
    'preset.emptyName':  { en: { t: 'type a name first' },
                           fr: { t: 'saisissez d’abord un nom', reviewed: false },
                           'zh-Hans': { t: '请先输入名称', reviewed: 'mt' } },
    'preset.writeFailed': { en: { t: 'could not write the preset' },
                            fr: { t: 'écriture du préréglage impossible', reviewed: false },
                            'zh-Hans': { t: '无法写入预设', reviewed: 'mt' } },
    'preset.notFound':   { en: { t: 'preset not found' },
                           fr: { t: 'préréglage introuvable', reviewed: false },
                           'zh-Hans': { t: '找不到预设', reviewed: 'mt' } },
});

// ============================================================================
// I18N_EXEMPT — reasoned exclusions, never silence
//
// Every visible string the coverage scan finds must be a [data-i18n] element, a
// setLabel() call, or an entry HERE WITH A REASON. A bare skip list would let a
// missed label hide as a deliberate one, which is the failure this plugin's own
// §6 whitelist was already guarding against in a different form.
// ============================================================================

export const I18N_EXEMPT = [
    // The product name, split across the <h1>'s own text node and the italic
    // .title-accent span, so both halves need an entry. The markup authors HAIR
    // SPACES around the en dash (&#8202;), but the scanner collapses every
    // whitespace run to one U+0020 before it classifies, so these entries carry
    // ORDINARY spaces — exempting the as-authored form would silently fail to
    // match and report the product name as an unlocalized label.
    ['O – Octa', 'half of the product name O–Octagon — a product name is never translated'],
    ['gon',      'the italic half of the product name O–Octagon, in .title-accent'],

    // Unit symbols. D-03: a readout and its unit are language-neutral, and the
    // ms/m pair is a TOGGLE whose two faces are the symbols themselves.
    ['ms', 'unit symbol, language-neutral (D-03) — the Delay column head and the ms/m toggle'],
    ['m',  'unit symbol, language-neutral (D-03) — the metres face of the ms/m toggle'],

    // Endonyms.
    ['English',  'endonym — a language name is never translated'],
    ['Français', 'endonym — a language name is never translated'],
    // DECODED, not as authored. index.html writes this option as the numeric
    // references &#31616;&#20307;&#20013;&#25991; (this file's charset
    // declaration sits at BYTE 2926, past the 1024-byte prescan window), and
    // the coverage scanner resolves references before it classifies — so an
    // entry carrying the entity form would silently fail to match and would
    // report the endonym as an unlocalized label.
    ['简体中文', 'endonym — a language name is never translated'],
];

export const TIP_BINDINGS = [
    ['#tab-room',              'tab-room'],
    ['#tab-venue',             'tab-venue'],

    ['#gear-btn',              'settings'],
    ['#lang-select',           'lang-select'],
    ['#tips-toggle',           'tips-toggle'],

    ['#safe-banner',           'safe-banner'],
    ['#map-banner',            'map-banner'],
    ['#monitor-banner',        'monitor-banner'],
    ['#monitor-toggle',        'monitor-toggle'],

    ['#puck',                  'puck'],

    // The ten column controls. The tip belongs on the whole `.cell`, so the
    // label and the value readout raise it too, not just the slider track.
    ['#ctl-srcX',              'srcX',        '.cell'],
    ['#ctl-srcY',              'srcY',        '.cell'],
    ['#ctl-srcZ',              'srcZ',        '.cell'],
    ['#ctl-width',             'width',       '.cell'],
    ['#ctl-decorr',            'decorr',      '.cell'],

    // v1.8.0 — the Position | Motion tab pair and the ten motion controls.
    ['#gtab-position',         'gtab-position'],
    ['#gtab-motion',           'gtab-motion'],
    ['#ctl-motionOn',          'motionOn',     '.cell'],
    ['#ctl-motionPath',        'motionPath',   '.cell'],
    ['#ctl-motionSync',        'motionSync',   '.cell'],
    ['#ctl-motionRate',        'motionRate',   '.cell'],
    ['#ctl-motionSize',        'motionSize',   '.cell'],
    ['#ctl-motionRatio',       'motionRatio',  '.cell'],
    ['#ctl-motionAngle',       'motionAngle',  '.cell'],
    ['#ctl-motionHeight',      'motionHeight', '.cell'],
    ['#ctl-motionPhase',       'motionPhase',  '.cell'],
    ['#ctl-motionSeed',        'motionSeed',   '.cell'],
    ['#ctl-rolloff',           'rolloff',     '.cell'],
    ['#ctl-blur',              'blur',        '.cell'],
    ['#ctl-hullAtten',         'hullAtten',   '.cell'],
    ['#ctl-airAmount',         'airAmount',   '.cell'],
    ['#ctl-outputGain',        'outputGain',  '.cell'],

    ['#btn-scene-store',       'scene-store'],
    ['#scene-ALL',             'scene-all'],
    ['#scene-FRONT',           'scene-front'],
    ['#scene-REAR',            'scene-rear'],
    ['#scene-LEFT',            'scene-left'],
    ['#scene-RIGHT',           'scene-right'],
    ['#scene-SIDES',           'scene-sides'],

    ['#elev-stage',            'elevation'],

    ['.venue-rake',            'rake'],
    ['.venue-delay',           'delay'],
    ['.vunit-group',           'delay-unit'],
    ['#btn-delay-derive',      'delay-derive'],
    ['.rail-line',             'output-set'],
    ['#btn-venue-save',        'venue-save'],
    ['#btn-venue-load',        'venue-load'],
    ['#preset-list',           'preset-list'],
    ['#btn-preset-save',       'preset-save'],
    ['#preset-name',           'preset-name'],
    ['#btn-preset-load',       'preset-load'],
    ['#btn-oo-direct',         'oo-direct'],
    ['#btn-oo-roles',          'oo-roles'],
    ['#btn-oo-bounce',         'oo-bounce'],
    ['#btn-room-placeholder',  'room-placeholder'],
    ['#btn-room-ring',         'room-ring'],
    ['.ping-grid',             'ping-grid'],
    ['#btn-ping-auto',         'ping-auto'],
    ['#btn-ping-stop',         'ping-stop'],

    ['#readout-label-source',   'readout-source'],
    ['#readout-label-envelope', 'readout-envelope'],

    // The eight weight cells and the four user-scene slots, expanded from one
    // parameterised entry each rather than transcribed twelve times.
    ...[1, 2, 3, 4, 5, 6, 7, 8].map(n => ['#wcell-' + n, 'weight', null, { n: String(n) }]),
    ...[1, 2, 3, 4].map(n => ['#scene-slot' + n, 'scene-slot', null, { n: String(n) }]),
];

export function tr(key, lang, vars) {
    const entry = I18N[key];
    if (!entry) { console.warn(`i18n: missing key ${key}`); return { t: key, b: '' }; }
    const s = entry[lang] || entry.en;

    // A var VALUE that is itself an I18N key resolves to that key's localized
    // title; anything else is used literally. O-Octagon only needs the literal
    // arm today, but the resolving arm is what lets a plugin compose a
    // localized name into a tip without pinning TIP_BINDINGS — which is static
    // data evaluated once — to the load-time language.
    const resolve = (v) => {
        const nested = I18N[v];
        return nested ? String((nested[lang] || nested.en).t) : String(v);
    };

    const sub = (v) => vars
        ? String(v).replace(/\{(\w+)\}/g, (m, n) => (n in vars ? resolve(vars[n]) : m))
        : String(v);

    return { t: sub(s.t), b: sub(s.b) };
}
