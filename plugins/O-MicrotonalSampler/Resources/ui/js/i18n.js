/*
   This file is part of O-MicrotonalSampler, an Ouaricon Audio plugin.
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
// i18n.js — O-MicrotonalSampler UI copy, English + French + Simplified Chinese
//            (v1.27.0, canon v2)
//
// ── v1.27.0: SIMPLIFIED CHINESE (zh-Hans rollout Stage 3, 2026-09-04) ───────
// 275 entries / 296 back-translation rows — the LARGEST table in the suite.
// LANGUAGES gains 'zh-Hans'; the endonym ships as numeric character references
// so this file and index.html stay pure ASCII on disk.
//
// THE SHIP BAR IS reviewed: 'bt'. 'bt' asserts that a SECOND, INDEPENDENT pass
// — one that never saw the English — rendered the Chinese back into English and
// the drift was read against the original. 'native' stays OPEN and is NOT a
// blocker: THIS PROJECT HAS NO NATIVE CHINESE READER. That is a disclosed
// quality level, not a hidden one.
//
// ── THE REVIEW THAT ACTUALLY HAPPENED: TWO ROUNDS, 297 TRIPLES ──────────────
// Round 1: all 296 rows emitted blinded (opaque 12-hex ids, per-batch salt, the
// English and the key names withheld) and read by a blind claude-sonnet-5
// subagent given the batch file and nothing else — no manifest, no repo access.
// 296 joined, 0 REFUSED, 0 unjoinable. ALL 296 TRIPLES WERE READ with
// --verbose; the default output truncates to twelve, which is 4% of this batch,
// and across the two prior tasks of this stage ZERO of eight real findings
// ranked inside the twelve. The score is a SORT KEY, not a verdict.
//
// ONE ROW WAS RE-AUTHORED, and it is the defect class THIS FILE's own v1.25.1
// header already records in French (N1 correction 11: two French names for one
// control). The Vel-XF knob caption read 力度渐变 — "velocity FADE" — while its
// own tooltip title read 力度交叉渐变, "velocity crossfade". English "Vel-XF" is
// a true abbreviation of "Velocity Crossfade"; 力度渐变 was not an abbreviation
// of anything, it was a second and competing name for one control. Now 力度交叉,
// a literal prefix of its own title, at identical width (4 Han either way).
//
// Round 2 read that one row under a FRESH per-batch salt (no id shared with
// round 1, so the reader could not correlate which row had been rejected) and a
// FRESH agent with no round-1 exposure — both matter, and they guard different
// things: the salt stops correlation, the fresh agent stops it agreeing with
// its own earlier answer. It returned "Dynamics Crossover".
//
// THAT WAS ACCEPTED, on the collision discriminator rather than the drift
// distance. 交叉 occurs in exactly TWO strings in this whole table — this
// caption and its own tooltip title — so it collides with nothing. 力度 is
// velocity everywhere on this page (力度层, MIDI 力度) while Dynamics has its
// own separate rendering 动态 (动态/动态模式/动态范围), so the two never share a
// string; "Dynamics" was the contextless reader's gloss of 力度, not a page
// ambiguity. And there is no crossover control here to confuse it with — a
// filter crossover would be 分频, which appears nowhere. THE QUESTION IS NOT
// HOW FAR en' DRIFTED. It is whether a reader ON THE PAGE can confuse this
// string with another control on the same page.
//
// ONE CANDIDATE CORRECTION WAS REVERSED, and the reason belongs here because it
// is the boundary of this executor's authority. label.genRank2 (二阶音律) came
// back "Second-order tuning", and in regular-temperament theory "rank" is the
// number of independent generators — 秩 in Chinese mathematics, not 阶. I
// changed it to 秩 2 音律 and Z5 fired: 二阶音律 IS THE GLOSSARY'S OWN ROOT.
// Unlike label.genDivisions, which earned its termNote on an objective PAGE
// COLLISION, this is a pure terminology preference with no collision and no
// native reader to adjudicate it. Reverted to the root, and the concern is
// recorded for the glossary owners instead of settled unilaterally in one
// plugin's table.
//
// ACCEPTED SYNONYMS, each read and each kept: 圆周 (Circle -> "Circumference"),
// 木管 (Winds -> "Woodwinds" — Dorico's Winds family IS the woodwinds),
// 真实键位, 历史音律 / 世界音律, 极坐标, 终止泛音 — all glossary roots;
// 浏览… / 自动检测 / 全部重置, which mirror decisions this file's French already
// settled; and the large set of number- and part-of-speech-only rows Chinese
// cannot mark at all. One deserves a native reader's eye when there is one:
// label.tkHint's root 按住 2 个以上音符 came back "more than 2 notes", where the
// English is "2+". 以上 is INCLUSIVE by the GB/T convention, so the root is
// right and the English gloss is loose — but it is the one row where a wrong
// reading would cost a user a working feature.
//
// ── THE GLOSSARY-ROOT COLLISION, AND WHY IT IS NOT THE DITHER/JITTER SHAPE ──
// Screening this page's English against the 552-term glossary BEFORE authoring
// (the Task-2 procedure) found three English pairs sharing one Chinese root:
//
//   out / output   -> 输出   BENIGN. Two spellings of ONE control: the knob
//                            caption is "Out Gain" and its own tooltip title is
//                            "Output Gain". Chinese needs no abbreviation, so
//                            both render 输出增益 and that is correct.
//   technique/tech -> 技法   BENIGN. Abbreviation pair, one concept. The table
//                            header "tech" is 4 Latin characters against 2 Han,
//                            so Chinese is NARROWER and no cell is at risk.
//   division(s)    -> 分割   A REAL ONE, and it is Task 2's `Mains` shape: the
//                            root renders the OTHER sense. 分割 is the generic
//                            "cutting a thing apart". This field is the COUNT of
//                            equal divisions of the period, and it sits two
//                            cells from label.catEdo, whose English "Equal
//                            Divisions" takes the SEPARATE glossary root 等分 —
//                            and from label.genEdo, whose root is 等分八度
//                            (EDO). Shipping 分割 would have put two renderings
//                            of one concept in one generator panel.
//                            RESOLVED: 等分数, recorded as a termNote at the
//                            entry. Z5 is exact-match, so the termNote is the
//                            instrument the lint provides for exactly this.
//
// The discriminator for re-author vs accept is COLLISION ON THE PAGE, not drift
// distance (Task 2, finding 18).
//
// ── THE CJK FONT TAIL: FIVE MEASURED STACKS, AND A THIRD STRUCTURAL SHAPE ───
// Type here is NOT tokenised. O-Octagon resolved through 2 custom properties
// and O-Bitrot through 1; this plugin declares 7 literal stacks across TWO
// external stylesheets, and index.html declares none at all. Grep index.html
// for font-family and you get zero hits on a plugin that needs 23 edits.
//
// The set was MEASURED, not reasoned: serve the page, switch to Chinese, read
// getComputedStyle(node).fontFamily on every node that HOLDS or CAN RECEIVE a
// Han codepoint (own text, data-tip, data-tip-title, aria-label), across BOTH
// screens and every state in tests/i18n-states.json. Five stacks came back:
//
//   Garamond / Times New Roman / serif        87 node shapes   TAIL ADDED
//   -apple-system … Segoe UI, sans-serif       3 node shapes   TAIL ADDED
//   -apple-system … sans-serif (tuning panel) 11 node shapes   TAIL ADDED
//   ui-monospace, SF Mono, Menlo, monospace    2 node shapes   TAIL ADDED
//   bare Arial (Chromium's UA default)        16 node shapes   SPLIT — below
//
// THE ARIAL SPLIT IS WHERE THIS PLUGIN DIVERGES FROM O-Octagon. There the bare
// Arial stack was reached ONLY through aria-label on sliders and was correctly
// left alone — an accessible name is never rendered text, it is spoken, and
// there is no glyph to fall back for. Here ELEVEN of the sixteen carry VISIBLE
// Chinese on <button> and <option> elements that declare no font-family. Those
// eleven took the tail with Arial kept FIRST, so Latin metrics are unchanged;
// the five aria-label-only sliders are still left alone, for O-Octagon's
// reason. Both halves are recorded because a wave that appends the tail to
// everything it measured can no longer tell a needed tail from a decorative one.
//
// NOT TAILED, each for a measured reason: .missing-folder-path (absolute file
// paths), .diagnostic-pre (a machine dump) and .tk-cents (a numeric readout,
// D-03) resolve through three further monospace stacks that no Han node ever
// reaches.
//
// ── GEOMETRY: 646 MOVED ELEMENTS, THREE CAUSES, ALL CLOSED ──────────────────
// check-ui-labels [7] went 160 FAIL -> 0. The causes, in the order they were
// found, and all three are documented at the foot of the two stylesheets:
//
//   1. line-height: normal inheritance (504 of the movers). Han faces carry
//      taller metrics. Thirteen leaf families pinned UNITLESS at their measured
//      EN line box. No global rule — a global line-height moves ENGLISH.
//      HALF OF THEM LIVE IN DIALOGS, A CONTEXT MENU AND A POPOVER, none of
//      which is in the DOM at rest, so the first sweep could not name them.
//      They were found only by driving every state in tests/i18n-states.json.
//      THE GATE CANNOT NAME WHAT NEVER RENDERS.
//   2. Width. Two content-sized buttons SHRANK (#save-preset-btn 89.66 -> 83.02)
//      and pushed #tab-strip 7.3 px — a non-label element moving because of copy
//      that is not in it. Pinned at the widest of all three languages.
//      AND TWO EXISTING FRENCH-ERA min-width PINS WERE SILENTLY EXCEEDED:
//      .drop-zone-text is pinned at 134 and Chinese renders 137.70. min-width is
//      a FLOOR, not a cap. An element that already carries a pin is NOT
//      automatically safe in a third language.
//   3. The un-wrap. Chinese says the same thing in fewer characters, so two
//      dialog paragraphs took ONE FEWER LINE and their dialogs got SHORTER —
//      every report was dh=-20.3 and nothing grew. Pinned with min-height.
//      In the round-robin dialog the paragraph's own box was not enough: three
//      inline <code> tokens sat one line higher because the prose BEFORE them
//      shortened, so the keyed span that precedes them is pinned too.
//
// A FOURTH SHAPE, NEW TO THIS STAGE: HAN WRAPS BETWEEN CHARACTERS, so a Han
// run's MIN-CONTENT width is ONE character where a Latin word's is the whole
// word. In the 13-column rotation table that let 模式 (22.88 px) be squeezed
// BELOW its own two-character width and wrap to two lines — while being
// NARROWER than the "Mode" it replaced. The whole header row followed it.
// "Chinese is narrower so it fits" is false in any auto-sized grid or table.
//
// ── A LINT CONTRADICTION, DIAGNOSED HERE AND FIXED IN THE TOOL ──────────────
// i18n-zh-lint reported EIGHT Z1 findings on this table, and SIX of them were
// BYTE-IDENTICAL TO THE GLOSSARY'S OWN ROOTS: 载入 .scl, 载入 .kbm, 保存 .scl,
// 保存 .kbm (TERMS['load .scl'] etc.) and 否则使用文件名标记 ( .
// Z5 COMPELLED the root and Z1 THEN FLAGGED IT. The two rules disagreed, and
// the strings were not the thing that was wrong.
//
// Cause: ruleZ1's maskLatin() masked ASCII punctuation only BETWEEN two
// alphanumerics (1.5, kHz/ms, 20-40). A LEADING-DOT file extension (.scl) has
// no alphanumeric before the dot, so the dot survived masking and read as
// Han-prose punctuation. The unbalanced "(" was the second gap: maskLatin
// masked only BALANCED parens, and this string is deliberately split around
// markup. The remaining two findings (aria.savePreset / aria.loadPreset,
// ".omspreset") are the same extension shape, following the house style the
// glossary sets.
// Left as authored, because the TOOL was the thing that was wrong — the
// Task-1 precedent for Z3's 像 false positive. maskLatin was fixed in
// scripts/i18n-zh-lint.js under quick task 260904-q4j, each of the two gaps
// with a control observed RED before the fix landed, and the repo-wide Z1
// count went 8 -> 0 without one character of this table changing.
//
// ── DOMAIN VOCABULARY SETTLED HERE (for the Stage-4 synth and tuning plugins)
// The glossary already carried 65 of this page's terms, including several the
// pre-check caught me getting wrong: stretch is 延展 not 拉伸, circle is 圆周,
// True Keys is 真实键位, End Harmonic is 终止泛音, Generator (c) is 生成元 (C)
// — the group-theory generating element, not an interval. Settled NEW here and
// listed for Stage 4 to promote into TERMS deliberately (adding them here would
// risk putting other plugins retroactively out of Z5 conformance, which is a
// repo-wide change this plan does not own):
//
//   sample 采样 (never 样品, which F1 forbids) · sample map 采样映射
//   velocity layer 力度层 · round-robin 循环轮替 · variant 变体
//   keyswitch 键位切换 (Dorico's own Chinese) · program change 程序变更
//   polyphony 复音数 · dynamic range 动态范围 · dynamics 动态
//   cents 音分 · octave 八度 · harmonic series 泛音列 · period 周期
//   temperament 音律 · Rank-2 Temperament 二阶音律 · tonic 主音
//   one-shot 单次采样 · embed 嵌入 · folder 文件夹 · DAW 宿主
//   loop points 循环点 · total span 总跨度 · scale intervals 音阶音程
//
// Mode names stay ENGLISH inside the bodies: "Velocity" and "CC Crossfade" are
// dynamics_mode AudioParameterChoice options (D-01 arm 1, I18N_EXEMPT), and the
// host automation lane shows those exact words.
//
// ── v1.25.1: FRENCH QA PASS (Stage N, 2026-08-31) ───────────────────────────
// Every fr entry read against its en and against scripts/i18n-fr-glossary.js.
// Changed: 73 values of 290, across 270 entries (28 terminology, 38 typography,
// 2 casing, 5 meaning; 0 grammar — the drafts were sound on agreement).
// sameAsEn: kept 9, added 4, translated 0. termNote exemptions: 5 (listed).
// Lint 74 -> 1, --strict NOT 0: the one residual is a glossary gap, below.
// Left as drafted: the other 217 values. reviewed: false throughout — no
// native speaker yet.
//
// THE DECISIONS THE NEXT READER NEEDS, each measured on THIS page at 900 x 640
// with Range.selectNodeContents on the real node in its own computed font,
// never inherited from a header:
//
//   THE CONTROL STRIP'S TWO VERDICTS GO OPPOSITE WAYS. The .ouaricon-knob cell
//   is 58.39-58.41 px and shrink-to-fit; Maintien at 55.69 is the tightest
//   survivor, as the v1.25.0 header said. DÉCLIN FITS AND CHUTE WAS WRONG:
//   Déclin measures 41.64 px against Chute's 38.78 — 16.75 px of clearance —
//   and Chute was drawing both a G1 and an F1 while the tip beside it already
//   said Déclin, which is two French names for one control (N1 correction 11).
//   RELÂCHEMENT DOES NOT: 83.84 px in a 58.41 px cell wraps to two lines, so
//   Relâch. (48.95) stays, and that half of the v1.25.0 header is CONFIRMED by
//   measurement rather than inherited. Dyn Rng had THREE French names — Ét.
//   dyn. on the knob, Plage dynamique in the tip, Amplitude dynamique in the
//   aria-label. Settled on Plage dynamique, and the caption moved to Pl. dyn.
//   (48.98, +0.64 px over Ét. dyn., 6.71 px inside Maintien) so the caption
//   stems from the accessible name. Label-in-name (WCAG 2.5.3) still does not
//   close on it — but it does not close in ENGLISH either (Dyn Rng is not a
//   substring of Dynamic Range), so no caption was invented to force it.
//
//   THE TUNING PANEL CONVERGES ON THE SETTLED FORMS, and three of them are
//   NARROWER than what shipped: Accord 41.20 vs Gamme 44.33, Rotation 33.53 vs
//   Rotations 38.03, Non octaviantes 71.72 vs Non-octaviantes 72.27. Also
//   applied: Intervalles de la gamme (104.16 in a 300 px block), Bibliothèque
//   de gammes (152.50 with 25.76 px of clearance to .library-toggle), RÉF. A4
//   (33.88), Tenir 2 notes ou plus… (234.61, 5.02 px NARROWER than the
//   imperative Tenez it replaces). Rotation is byte-equal to its English and
//   now carries sameAsEn: true, the same declaration O-Bells, O-IntonationPad,
//   O-Lyrica and O-Prism carry on the same string.
//
//   TWO TUNING-PANEL ROOTS DO NOT FIT, and the abbreviation the glossary lists
//   is the answer, not a CSS edit. Générateur (c) is 70.56 px and Harmonique de
//   fin is 88.81 px; both sit in the generator row, which already overhangs its
//   offsetParent in ENGLISH (genGenerator 36.3 px), and at those widths
//   check-ui-labels [8b] reports each of them intersecting .dynamics-mode-control
//   — a control they clear in English. Génér. (c) (48.00) and Harm. de fin
//   (59.33) ship. Harmonique de départ stays the root beside its abbreviated
//   twin because it fits: the asymmetry is measured, not an oversight.
//
//   ÉCART TOTAL IS 0.72 px TOO WIDE AND IS THE ONE LINT FINDING LEFT. The True
//   Keys total row is `justify-content: space-between` and its caption sits in
//   a `flex: 0 1 auto` <span> pinned at 53.00 px. Total span (en) is 52.91 and
//   Étendue is 42.22, so both sit inside the pin; Écart total is 53.72 and
//   forces the wrapper to 53.72, which check-ui-labels [7] reports as a
//   non-label element moved. Nothing else moves — .tk-cents stays at x=316.72
//   and the row height stays 23.39 in all three — but the baseline was 0 moved
//   and this stage does not spend it. The glossary lists no abbreviation for
//   `total span` and inventing a third form is forbidden, so Étendue ships and
//   the measurement is reported so the list can grow (Écart tot. would be 48.23
//   and fits, if the glossary chooses to accept it).
//
//   THE INTERVAL COUNT KEEPS ITS ABBREVIATION and the v1.25.0 header's REASON
//   is right while its NUMBER is stale: it says 114.45 px, the caption measures
//   119.67, and the full Intervalles · notes : {n} is 150.86 in the 142 px
//   column — so it would still wrap and still push the interval list 14 px.
//
//   CC N° / PC N° follow the English casing (C1). CC# and PC# carry no
//   lowercase letter, so the lint reads them as all-caps captions and the
//   French symbol word follows. Nothing on this page uppercases with CSS.
//
//   FIVE termNote EXEMPTIONS, and none of them is width hiding behind meaning:
//   label.ksLow / label.ksHigh and label.thLow / label.thHigh are the two ENDS
//   of a range read off a pair of number fields — MIDI note numbers in the
//   keyswitch row, controller VALUES 0-127 in the CC trigger table. Grave and
//   Aigu name a timbral register, which neither pair holds. On the keyswitch
//   pair the width agrees (Grave 30.00 in a 26.00 px box whose only clearance
//   is the 4.00 px gap to its own input); in the table it does NOT (grave fits
//   at 33.13 in a 104.66 px th), which is how you can tell the reason is the
//   meaning. aria.dynamicsMode keeps « après mixage » because that is the
//   mixing PROCESS the velocity layers are summed by — the post-mix trim of
//   the English — and there is no Mix control anywhere on this page.
//
//   VIDER BECAME EFFACER IN ALL EIGHT PLACES, not just the one the lint named.
//   `clear` roots on effacer; leaving Vider on the seven siblings would have
//   left one English verb with two French faces on one page (N2 correction 23).
//
//   sameAsEn ADDED to four straight copies the lint's fr === en condition
//   surfaced: tech. / tech. / Expr. are French abbreviations of technique and
//   expression, and Rotation is French. All four are declarations that a reader
//   looked, not gaps.
//
//   FOUR STRINGS SAID plugiciel, WHICH IS NOW FORBIDDEN IN PROSE — but the lint
//   did not report one of them. FORBIDDEN_IN_PROSE is scanned on `body` rows
//   only, and all four live in a LABELS `t:` (two missing-folder dialog
//   messages, two preset aria-labels), so they are prose that no prose check
//   reaches. Fixed here; reported to the orchestrator as a lint gap.
//
//   KEPT AS DRAFTED, deliberately: Détection auto for "Reset to auto-detect"
//   and Parcourir… for "Browse for folder…" (standard French button faces that
//   say what the button does); Valeurs par défaut for "Reset to defaults" (a
//   French UI noun phrase, and 89.08 px against the English's 82.56 in a
//   caption that already overhangs 32.2 px in English); the arrow form of
//   trimHint, because the fuller "Double-clic sur un curseur pour revenir à
//   0 dB" is 207.95 px against the English's 162.42 in a caption that already
//   overhangs its offsetParent by 214.7 px in ENGLISH, so it would spill MORE
//   in French; and STAN for DAW, which is the only French rendering in the
//   suite (2 occurrences, 0 for DAW).
//
//   THE ONE MEANING RESTORATION THE GEOMETRY REFUSED: rrBodyAfter's "explicit"
//   and "filenames" (463.03 px against the shipped 343.69) put a third line
//   into the round-robin dialog paragraph, moved 11 non-label elements by
//   20.3 px and made the caption intersect the three <code> filename tokens it
//   wraps. "couche de vélocité" in rrBodyBefore fits in the same two lines and
//   ships; "explicites … noms de fichiers" does not.
//
// LABELS AND HOVER-HELP. v1.24.0 shipped labels only: this plugin had no
// data-tip renderer and no tooltip copy, only native title= attributes — five
// in the markup and ELEVEN written from JS — which contract §4 deletes rather
// than localizes. v1.25.0 (Stage M) adds the hover-help this file's v1.24.0
// header deferred: 20 bodied `tip.*` entries and 21 TIP_BINDINGS rows, plus the
// renderer that paints them (setupTooltips in js/sampler-app.js, ported from
// O-simpleFM) and the gate that sees them (tests/ui_tip_render_check.js).
//
// THE 51 EMPTY-BODY ENTRIES BELOW ARE UNCHANGED AND ARE NOT TOOLTIPS. They are
// toasts, dialog copy and composed accessible names reached through trLabel(),
// and the K4 decision put them in I18N with `b: ''` precisely so they would not
// demand a binding. Adding a body to one, or binding one, would make it a
// hover-help entry it is not.
//
// AND THAT DECISION NOW COSTS SOMETHING VISIBLE. check-i18n assertion 2 reads
// "0 tips bound is a state, not a gap" only while NO I18N entry carries a body.
// The first `tip.*` body below flips it: from here on every bodied entry must
// appear in TIP_BINDINGS or it fails as ORPHANED. So the orphan check now runs
// against a table where 51 entries are legitimately body-less — they pass
// because `b: ''` is empty, not because anything special was said about them.
// An entry that gains a body by accident, in either language, becomes an orphan
// on the next run.
//
// An ES module that EXPORTS ONLY. It must never self-execute: a bare top-level
// statement here throws out of module evaluation and takes every later
// initializer on the page with it (pattern_module_toplevel_init_tdz).
// Assertion 7 enforces it.
//
// SERVED ROOT IS Resources/ui, read from CMakeLists.txt before a byte was
// written here. Source/ui/public/ exists in this plugin but holds ONLY the
// shared drop-streaming module copy and is NOT embedded — CMakeLists.txt:66
// says so in as many words. Nothing here goes there.
//
// FOUR PLACES, ONE COMMIT: this file on disk, the SOURCES list in
// CMakeLists.txt, a getResource() branch in PluginEditor.cpp, and the import in
// js/sampler-app.js. Miss one and the page 404s at runtime and presents as a
// dead panel with no other symptom (assertion 8).
//
// FILENAME: no hyphen. juce_add_binary_data STRIPS hyphens rather than
// converting them to underscores (critical_binary_data_strips_hyphens), so a
// second file named i18n-fr.js would have to be reached as i18nfr_js. One
// combined file for both languages sidesteps the question.
//
// NO MARKUP. This table is data, never HTML. Assertion 9 rejects any innerHTML
// reference here and any string literal containing an opening angle bracket.
//
// ── THE TWO TABLES, AND WHY A STRING IS IN ONE RATHER THAN THE OTHER ───────
//
// LABELS holds every key a gate can SEE being referenced: a markup attribute,
// a plain-literal setLabel() call, a literal `.dataset.i18n* =` write, or a key
// declared inside markup a module injects with innerHTML. Assertion 15 sweeps
// LABELS for dead keys against exactly those four shapes.
//
// I18N holds every key reached ONLY through a trLabel() call — the toasts, the
// confirmation-dialog arguments, and the composed accessible names the grid and
// the technique strip build per element. A trLabel() call is none of the four
// shapes, so a LABELS key used that way reports DEAD while being read on every
// language change. I18N keys sit outside that sweep and, carrying no body, do
// not demand a TIP_BINDINGS entry either. This is O-Comp's shape from Stage K3,
// adopted as the standard by the K4 addendum for canvas strings; the same
// argument applies verbatim to a composed aria-label.
//
// ── WHERE THE COPY COMES FROM ─────────────────────────────────────────────
//
// 146 LABEL rows from scripts/i18n-extract.js over index.html, plus ~34 hand-
// enumerated strings from js/tuning-panel.js — which the extractor drops BY
// FILENAME (i18n-extract.js:442) with no ownership test. That skip is right for
// O-Wind, which consumes the module file by reference; it is wrong here.
// CMakeLists.txt embeds Resources/ui/js/tuning-panel.js, this plugin's own
// 317-line-diverged copy, and there is no dependencies.json listing the module,
// so /module-upgrade will not revert the edit. modules/ is untouched.
//
// ALL FRENCH IS MACHINE-DRAFTED AND FLAGGED `reviewed: false`. No native
// speaker has read it. `node scripts/check-i18n.js` prints the worklist.
//
// The tuning-panel French is taken VERBATIM from O-Bells v4.2.0 and
// O-IntonationPad v2.9.0 wherever the string is the same, because two
// hand-copies of one panel disagreeing about the French would be worse than
// either translation alone.
// ============================================================================

export const LANGUAGES = ['en', 'fr', 'zh-Hans'];

// ── I18N — composed and JS-written strings, EMPTY BODIES ───────────────────
//
// Every entry here is reached through trLabel() from sampler-app.js. `b` is ''
// on both languages: these are not tooltips, and assertion 2 reads a non-empty
// body as an orphaned hover-help entry.
//
// CONTRACT §6 IS WHAT SHAPES THE COUNTED ONES. v1.23.10 carried the repo's only
// inline English pluralization — six sites spelling `file${n === 1 ? '' : 's'}`,
// `sample${...}`, `cell${...}` and `1 variant` / `${n} variants`. French
// pluralizes 0 as SINGULAR where English pluralizes it, so a mechanical port of
// the ternary is wrong at n=0 before it is wrong anywhere else. None of them is
// ported. The copy is authored around the inflection instead: the count sits
// after a colon, beside a noun phrase held in its plural form as a category
// header, which reads correctly at 0, 1 and n in both languages. No plural
// engine, and nothing for assertion 13 to reject.
export const I18N = Object.freeze({

    // ── toasts ────────────────────────────────────────────────────────────
    'toast.filesSkipped': {
        en: { t: 'Files skipped: {n}', b: '' },
        fr: { t: 'Fichiers ignorés : {n}', b: '', reviewed: true },
        'zh-Hans': { t: '已跳过文件：{n}', b: '', reviewed: 'bt' }
    },
    'toast.nothingToDelete': {
        en: { t: 'Nothing to delete on that cell.', b: '' },
        fr: { t: 'Rien à supprimer dans cette case.', b: '', reviewed: true },
        'zh-Hans': { t: '该格没有可删除的内容。', b: '', reviewed: 'bt' }
    },
    'toast.layerCleared': {
        en: { t: 'Layer {mark} · samples removed: {n}', b: '' },
        fr: { t: 'Couche {mark} · échantillons supprimés : {n}', b: '', reviewed: true },
        'zh-Hans': { t: '层 {mark} · 已移除采样：{n}', b: '', reviewed: 'bt' }
    },
    'toast.layerAlreadyEmpty': {
        en: { t: 'Layer {mark} was already empty.', b: '' },
        fr: { t: 'La couche {mark} était déjà vide.', b: '', reviewed: true },
        'zh-Hans': { t: '层 {mark} 本来就是空的。', b: '', reviewed: 'bt' }
    },
    'toast.loopPointsApplied': {
        en: { t: 'Loop points applied · samples updated: {n}', b: '' },
        fr: { t: 'Points de boucle appliqués · échantillons mis à jour : {n}', b: '', reviewed: true },
        'zh-Hans': { t: '循环点已应用 · 已更新采样：{n}', b: '', reviewed: 'bt' }
    },
    'toast.noLoopableSamples': {
        en: { t: 'No loopable samples to update.', b: '' },
        fr: { t: 'Aucun échantillon bouclable à mettre à jour.', b: '', reviewed: true },
        'zh-Hans': { t: '没有可循环的采样需要更新。', b: '', reviewed: 'bt' }
    },
    'toast.loopApplyNote': {
        en: { t: 'New loop points apply to next note-on.', b: '' },
        fr: { t: 'Les nouveaux points de boucle prennent effet à la prochaine note.', b: '', reviewed: true },
        'zh-Hans': { t: '新的循环点将在下一个音符触发时生效。', b: '', reviewed: 'bt' }
    },
    'toast.resizeWider': {
        en: { t: 'Resize wider to use the loop editor.', b: '' },
        fr: { t: 'Élargissez la fenêtre pour utiliser l’éditeur de boucle.', b: '', reviewed: true },
        'zh-Hans': { t: '把窗口调宽才能使用循环编辑器。', b: '', reviewed: 'bt' }
    },
    'toast.folderLoadFailed': {
        en: { t: 'Folder load failed', b: '' },
        fr: { t: 'Échec du chargement du dossier', b: '', reviewed: true },
        'zh-Hans': { t: '文件夹载入失败', b: '', reviewed: 'bt' }
    },
    'toast.waveformUnavailable': {
        en: { t: 'Unable to load waveform for this cell.', b: '' },
        fr: { t: 'Impossible de charger la forme d’onde de cette case.', b: '', reviewed: true },
        'zh-Hans': { t: '无法载入该格的波形。', b: '', reviewed: 'bt' }
    },
    'toast.presetSaved': {
        en: { t: 'Preset saved', b: '' },
        fr: { t: 'Préréglage enregistré', b: '', reviewed: true },
        'zh-Hans': { t: '预设已保存', b: '', reviewed: 'bt' }
    },
    'toast.presetSaveFailed': {
        en: { t: 'Save preset failed', b: '' },
        fr: { t: 'Échec de l’enregistrement du préréglage', b: '', reviewed: true },
        'zh-Hans': { t: '预设保存失败', b: '', reviewed: 'bt' }
    },
    'toast.presetLoaded': {
        en: { t: 'Preset loaded', b: '' },
        fr: { t: 'Préréglage chargé', b: '', reviewed: true },
        'zh-Hans': { t: '预设已载入', b: '', reviewed: 'bt' }
    },
    'toast.presetLoadFailed': {
        en: { t: 'Load preset failed', b: '' },
        fr: { t: 'Échec du chargement du préréglage', b: '', reviewed: true },
        'zh-Hans': { t: '预设载入失败', b: '', reviewed: 'bt' }
    },
    'toast.folderLocated': {
        en: { t: 'Folder located — loading…', b: '' },
        fr: { t: 'Dossier localisé — chargement…', b: '', reviewed: true },
        'zh-Hans': { t: '已定位文件夹——正在载入…', b: '', reviewed: 'bt' }
    },
    'toast.fileLocated': {
        en: { t: 'File located — loading…', b: '' },
        fr: { t: 'Fichier localisé — chargement…', b: '', reviewed: false },
        'zh-Hans': { t: '已定位文件——正在载入…', b: '', reviewed: 'mt' }
    },
    'toast.locateFileFailed': {
        en: { t: 'Locate file failed', b: '' },
        fr: { t: 'Échec de la localisation du fichier', b: '', reviewed: false },
        'zh-Hans': { t: '文件定位失败', b: '', reviewed: 'mt' }
    },
    'toast.locateFolderFailed': {
        en: { t: 'Locate folder failed', b: '' },
        fr: { t: 'Échec de la localisation du dossier', b: '', reviewed: true },
        'zh-Hans': { t: '文件夹定位失败', b: '', reviewed: 'bt' }
    },
    'toast.embedDialogMissing': {
        en: { t: 'Internal UI error: confirmation dialog unavailable — embed cancelled.', b: '' },
        fr: { t: 'Erreur interne : boîte de confirmation indisponible — intégration annulée.', b: '', reviewed: true },
        'zh-Hans': { t: '内部界面错误：确认对话框不可用——嵌入已取消。', b: '', reviewed: 'bt' }
    },
    'toast.rrDialogMissing': {
        en: { t: 'Internal UI error: round-robin confirmation dialog unavailable — load cancelled.', b: '' },
        fr: { t: 'Erreur interne : boîte de confirmation round-robin indisponible — chargement annulé.', b: '', reviewed: true },
        'zh-Hans': { t: '内部界面错误：循环轮替确认对话框不可用——载入已取消。', b: '', reviewed: 'bt' }
    },
    'toast.techniquePresetApplied': {
        en: { t: 'Applied {family} technique names', b: '' },
        fr: { t: 'Noms de techniques « {family} » appliqués', b: '', reviewed: true },
        'zh-Hans': { t: '已应用 {family} 技法名称', b: '', reviewed: 'bt' }
    },

    // ── confirmation-dialog arguments ─────────────────────────────────────
    // showConfirmDialog() takes finished strings, not keys, so these resolve
    // through trLabel() at the call site.
    'msg.deleteSampleTitle': {
        en: { t: 'Delete this sample?', b: '' },
        fr: { t: 'Supprimer cet échantillon ?', b: '', reviewed: true },
        'zh-Hans': { t: '删除这个采样吗？', b: '', reviewed: 'bt' }
    },
    'msg.deleteSampleBody': {
        en: { t: 'Remove the sample on {note}, velocity layer {mark}{tech}.', b: '' },
        fr: { t: 'Retirer l’échantillon sur {note}, couche de vélocité {mark}{tech}.', b: '', reviewed: true },
        'zh-Hans': { t: '移除 {note} 上、力度层 {mark}{tech} 的采样。', b: '', reviewed: 'bt' }
    },
    'msg.deleteBtn': {
        en: { t: 'Delete', b: '' },
        fr: { t: 'Supprimer', b: '', reviewed: true },
        'zh-Hans': { t: '删除', b: '', reviewed: 'bt' }
    },
    'msg.clearLayerTitle': {
        en: { t: 'Clear velocity layer {mark}?', b: '' },
        fr: { t: 'Effacer la couche de vélocité {mark} ?', b: '', reviewed: true },
        'zh-Hans': { t: '清除力度层 {mark} 吗？', b: '', reviewed: 'bt' }
    },
    'msg.clearLayerBody': {
        en: { t: 'Remove every sample in velocity layer {mark}, across all techniques. This cannot be undone.', b: '' },
        fr: { t: 'Retirer tous les échantillons de la couche de vélocité {mark}, pour toutes les techniques. Action irréversible.', b: '', reviewed: true },
        'zh-Hans': { t: '移除力度层 {mark} 中所有技法下的每一个采样。此操作无法撤销。', b: '', reviewed: 'bt' }
    },
    'msg.clearLayerBtn': {
        en: { t: 'Clear layer', b: '' },
        fr: { t: 'Effacer la couche', b: '', reviewed: true },
        'zh-Hans': { t: '清除该层', b: '', reviewed: 'bt' }
    },
    'msg.clearAllTitle': {
        en: { t: 'Clear all samples?', b: '' },
        fr: { t: 'Effacer tous les échantillons ?', b: '', reviewed: true },
        'zh-Hans': { t: '清除全部采样吗？', b: '', reviewed: 'bt' }
    },
    'msg.clearAllBody': {
        en: { t: 'All loaded samples will be removed from the sample map. Active notes will finish playing, but new note-ons will produce silence until samples are loaded again. This cannot be undone.', b: '' },
        fr: { t: 'Tous les échantillons chargés seront retirés de la carte d’échantillons. Les notes en cours iront à leur terme, mais les nouvelles notes resteront silencieuses jusqu’au prochain chargement. Action irréversible.', b: '', reviewed: true },
        'zh-Hans': { t: '所有已载入的采样都会从采样映射中移除。正在发声的音符会播放完，但在重新载入采样之前，新的音符触发只会产生静音。此操作无法撤销。', b: '', reviewed: 'bt' }
    },
    'msg.clearBtn': {
        en: { t: 'Clear', b: '' },
        fr: { t: 'Effacer', b: '', reviewed: true },
        'zh-Hans': { t: '清除', b: '', reviewed: 'bt' }
    },

    // The folder-load explain line: EIGHT keyed faces, not four ternaries.
    // The key is the branch, so nothing inflects inside a string.
    'msg.floAppendForced': {
        en: { t: 'Add samples to {layer}, ignoring filename velocity tokens.', b: '' },
        fr: { t: 'Ajouter les échantillons à {layer}, en ignorant les jetons de vélocité du nom de fichier.', b: '', reviewed: true },
        'zh-Hans': { t: '把采样添加到 {layer}，忽略文件名中的力度标记。', b: '', reviewed: 'bt' }
    },
    'msg.floAppendTokens': {
        en: { t: 'Add samples; filename tokens (v1–v4, p/mp/mf/f) decide layer.', b: '' },
        fr: { t: 'Ajouter les échantillons ; les jetons du nom de fichier (v1–v4, p/mp/mf/f) décident de la couche.', b: '', reviewed: true },
        'zh-Hans': { t: '添加采样；由文件名标记（v1–v4、p/mp/mf/f）决定所在层。', b: '', reviewed: 'bt' }
    },
    'msg.floReplaceLayerForced': {
        en: { t: 'Clear {layer} and add the new samples there.', b: '' },
        fr: { t: 'Effacer {layer} et y ajouter les nouveaux échantillons.', b: '', reviewed: true },
        'zh-Hans': { t: '清除 {layer} 并把新采样添加到那里。', b: '', reviewed: 'bt' }
    },
    'msg.floReplaceLayerTokens': {
        en: { t: 'Clear {layer}; filename tokens decide where new samples land.', b: '' },
        fr: { t: 'Effacer {layer} ; les jetons du nom de fichier décident où atterrissent les nouveaux échantillons.', b: '', reviewed: true },
        'zh-Hans': { t: '清除 {layer}；由文件名标记决定新采样的落点。', b: '', reviewed: 'bt' }
    },
    'msg.floReplaceAllForced': {
        en: { t: 'Replace existing samples; new ones land on {layer}.', b: '' },
        fr: { t: 'Remplacer les échantillons existants ; les nouveaux atterrissent sur {layer}.', b: '', reviewed: true },
        'zh-Hans': { t: '替换现有采样；新的采样落在 {layer}。', b: '', reviewed: 'bt' }
    },
    'msg.floReplaceAllTokens': {
        en: { t: 'Replace existing samples; filename tokens decide layer.', b: '' },
        fr: { t: 'Remplacer les échantillons existants ; les jetons du nom de fichier décident de la couche.', b: '', reviewed: true },
        'zh-Hans': { t: '替换现有采样；由文件名标记决定所在层。', b: '', reviewed: 'bt' }
    },
    'msg.floMergeRrForced': {
        en: { t: 'Layer onto {layer}: collisions become round-robin variants (cap 64 per cell).', b: '' },
        fr: { t: 'Superposer sur {layer} : les collisions deviennent des variantes round-robin (max. 64 par case).', b: '', reviewed: true },
        'zh-Hans': { t: '叠加到 {layer}：冲突的采样成为循环轮替变体（每格上限 64 个）。', b: '', reviewed: 'bt' }
    },
    'msg.floMergeRrTokens': {
        en: { t: 'Layer existing notes: collisions become round-robin variants. Filename tokens decide layer.', b: '' },
        fr: { t: 'Superposer les notes existantes : les collisions deviennent des variantes round-robin. Les jetons du nom de fichier décident de la couche.', b: '', reviewed: true },
        'zh-Hans': { t: '叠加到现有音符：冲突的采样成为循环轮替变体。由文件名标记决定所在层。', b: '', reviewed: 'bt' }
    },
    'msg.floTechniqueForced': {
        en: { t: 'Technique forced to "{name}".', b: '' },
        fr: { t: 'Technique forcée sur « {name} ».', b: '', reviewed: true },
        'zh-Hans': { t: '技法已强制为“{name}”。', b: '', reviewed: 'bt' }
    },
    // v1.29.4: the not-forced face. The dropdown now decides where files
    // with no technique token land, so the line says so.
    'msg.floTechniqueUntokened': {
        en: { t: 'Files without a technique token go to "{name}".', b: '' },
        fr: { t: 'Les fichiers sans jeton de technique vont sur « {name} ».', b: '', reviewed: false },
        'zh-Hans': { t: '没有技法标记的文件进入“{name}”。', b: '', reviewed: 'mt' }
    },

    // ── composed ACCESSIBLE NAMES ─────────────────────────────────────────
    //
    // Every one of these replaces a native title= that v1.23.10 wrote from JS
    // and contract §4 deletes. They are composed from per-element data, and
    // applyI18nAttributes() resolves a data-i18n-aria key with NO vars, so a
    // keyed attribute cannot express them: they are built by their own
    // renderer and re-built by refreshComposedUi() on a language change, which
    // is the single re-render path §3 asks for.
    'aria.cellVel': {
        en: { t: 'Vel {mark} ({range})', b: '' },
        fr: { t: 'Vél. {mark} ({range})', b: '', reviewed: true },
        'zh-Hans': { t: '力度 {mark}（{range}）', b: '', reviewed: 'bt' }
    },
    'aria.cellTech': {
        en: { t: 'tech: {name}', b: '' },
        fr: { t: 'technique : {name}', b: '', reviewed: true },
        'zh-Hans': { t: '技法：{name}', b: '', reviewed: 'bt' }
    },
    'aria.cellVariants': {
        en: { t: 'variants: {n}', b: '' },
        fr: { t: 'variantes : {n}', b: '', reviewed: true },
        'zh-Hans': { t: '变体：{n}', b: '', reviewed: 'bt' }
    },
    'aria.velLabel': {
        en: { t: 'Dynamic {mark} (layer {layer}): MIDI velocity {range} — right-click to clear this layer', b: '' },
        fr: { t: 'Nuance {mark} (couche {layer}) : vélocité MIDI {range} — clic droit pour effacer cette couche', b: '', reviewed: true },
        'zh-Hans': { t: '力度记号 {mark}（第 {layer} 层）：MIDI 力度 {range}——右键单击可清除该层', b: '', reviewed: 'bt' }
    },
    'aria.switchToVariant': {
        en: { t: 'Switch to variant {n}', b: '' },
        fr: { t: 'Passer à la variante {n}', b: '', reviewed: true },
        'zh-Hans': { t: '切换到变体 {n}', b: '', reviewed: 'bt' }
    },
    'aria.techTabLoaded': {
        en: { t: 'Technique {i}: {name} — cells loaded: {n}  (right-click to rename)', b: '' },
        fr: { t: 'Technique {i} : {name} — cases chargées : {n}  (clic droit pour renommer)', b: '', reviewed: true },
        'zh-Hans': { t: '技法 {i}：{name}——已载入格子：{n}（右键单击可重命名）', b: '', reviewed: 'bt' }
    },
    'aria.techTabEmpty': {
        en: { t: 'Technique {i}: {name} — empty  (right-click to rename)', b: '' },
        fr: { t: 'Technique {i} : {name} — vide  (clic droit pour renommer)', b: '', reviewed: true },
        'zh-Hans': { t: '技法 {i}：{name}——空（右键单击可重命名）', b: '', reviewed: 'bt' }
    },
    'aria.trimWholeTechnique': {
        en: { t: 'Trim the whole "{name}" technique (all layers)', b: '' },
        fr: { t: 'Ajuster toute la technique « {name} » (toutes les couches)', b: '', reviewed: true },
        'zh-Hans': { t: '微调整个“{name}”技法（所有层）', b: '', reviewed: 'bt' }
    },
    'aria.slotN': {
        en: { t: 'slot {n}', b: '' },
        fr: { t: 'emplacement {n}', b: '', reviewed: true },
        'zh-Hans': { t: '插槽 {n}', b: '', reviewed: 'bt' }
    },
    'aria.midiN': {
        en: { t: 'MIDI {n}', b: '' },
        fr: { t: 'MIDI {n}', b: '', reviewed: true, sameAsEn: true },
        'zh-Hans': { t: 'MIDI {n}', b: '', reviewed: 'bt', sameAsEn: true }
    },
    'aria.loaded': {
        en: { t: 'Loaded', b: '' },
        fr: { t: 'Chargé', b: '', reviewed: true },
        'zh-Hans': { t: '已载入', b: '', reviewed: 'bt' }
    },
    'aria.unnamed': {
        en: { t: '(unnamed)', b: '' },
        fr: { t: '(sans nom)', b: '', reviewed: true },
        'zh-Hans': { t: '（未命名）', b: '', reviewed: 'bt' }
    },
    'aria.unknown': {
        en: { t: '(unknown)', b: '' },
        fr: { t: '(inconnu)', b: '', reviewed: true },
        'zh-Hans': { t: '（未知）', b: '', reviewed: 'bt' }
    },
    'aria.emptyPath': {
        en: { t: '(empty path)', b: '' },
        fr: { t: '(chemin vide)', b: '', reviewed: true },
        'zh-Hans': { t: '（空路径）', b: '', reviewed: 'bt' }
    },

    // ── HOVER-HELP, v1.25.0 (Stage M) — THE ONLY BODIED ENTRIES IN THIS FILE ──
    //
    // 18 parameter tips + 2 chrome tips = 20. Each is bound in TIP_BINDINGS at
    // the foot of this file; an unbound bodied entry fails assertion 2 as an
    // ORPHAN, which is the check that makes "the copy exists" mean "the copy is
    // reachable".
    //
    // THE PARAMETER INVENTORY IS .planning/params.tsv — a RUNTIME walk of
    // AudioProcessor::getParameters(), not a regex over createParameterLayout().
    // 19 parameters. EIGHTEEN get a tip. `rr_mode` (Round-Robin Mode: Cycle /
    // Random No-Repeat / Random) HAS NO CONTROL ON THIS PAGE in any version —
    // it is automatable and host-reachable and page-unreachable, so a body for
    // it could not be bound and would fail as an orphan. A control was NOT added
    // to satisfy the count: that is a feature change with a geometry cost on a
    // control strip whose knobs are already flex: 1 1 0 at min-width 56px.
    //
    // TITLES ARE THE PARAMETER'S FULL NAME, NOT THE PAGE'S CAPTION, and this is
    // a deliberate departure from the Stage M brief's "the caption wins" rule.
    // That rule is for a caption that DISAGREES with the parameter name. Here
    // five captions — Poly, Vel-XF, Expr, Dyn Rng, Out Gain — are truncations
    // forced by a 56px column, and expanding a truncation the user cannot read
    // is the single most useful thing a 260px tooltip can do. Where the caption
    // and the name agree (Attack, Decay, Sustain, Release) nothing changes.
    //
    // RANGES. Ten parameters carry a real `label` in the dump (s, %, dB) and are
    // quoted as dumped. Three do not — sustain, polyphony and velocity_crossfade
    // — and their ranges are phrased from the page's OWN formatter, KNOB_FORMATS
    // in js/sampler-app.js: sustain at :504-505 and velocity_crossfade at
    // :510-511 render `v.toFixed(2)` with an EMPTY suffix, so the range is a bare
    // 0.00 to 1.00 and no unit is invented; polyphony at :508-509 renders
    // `Math.round(v)` with an empty suffix, so "voices" is the page's own word
    // for what it counts, taken from the caption Poly rather than from a unit
    // string. The six technique / keyswitch / CC / PC parameters have empty
    // labels too, and their ranges are the min/max attributes on their own
    // number inputs in index.html plus the option words from the dump's
    // textAtMin / textAtMax.
    //
    // OPTION STRINGS INSIDE A BODY. `Velocity` and `CC Crossfade` are
    // dynamics_mode AudioParameterChoice options, byte-identical, and are
    // I18N_EXEMPT on the page under D-01 arm 1 so the segmented toggle and the
    // host automation lane keep saying the same word. They appear UNTRANSLATED
    // inside the French bodies as well, deliberately: the sentence around them
    // is French, but the word the reader has to go and find on screen is the
    // word that is on screen. The two rules do not conflict — the option is
    // data, the sentence is prose.
    //
    // D-03 AND THE DECIMAL SEPARATOR. A tooltip body is PROSE and takes French
    // convention: decimal COMMA, a space before %, U+2212 for the minus. The
    // READOUT keeps its point, because D-03 exempts the readout NODE and that
    // has not moved. They differ on purpose — the readout is a machine-formatted
    // value, the body is a sentence. Settled by the developer 2026-08-30 after
    // M1 split on it three ways.
    //
    // NOTE NAMES stay in letter notation in both languages, the same verdict the
    // tuning panel's twelve note names carry above: the C++ TuningEngine, the
    // .scl / .kbm formats and the exported HTML all speak the letter system.

    'tip.attack': {
        en: { t: 'Attack',
              b: 'Fade-in time from note-on to full level. Raise it to soften a percussive sample onset; leave it near zero to keep the recording’s own transient. 0 to 10 s.' },
        fr: { t: 'Attaque',
              b: 'Temps de montée entre l’enfoncement de la note et le niveau maximal. Augmentez-le pour adoucir l’attaque percussive d’un échantillon ; laissez-le près de zéro pour conserver le transitoire de l’enregistrement. 0 à 10 s.',
              reviewed: true },
        'zh-Hans': { t: '起音', b: '从音符触发到达到满电平的淡入时间。调高它可以柔化打击性采样的起始；保持接近零则保留录音本身的瞬态。0 至 10 s。', reviewed: 'bt' }
    },
    'tip.decay': {
        en: { t: 'Decay',
              b: 'Time to fall from the peak to the sustain level, once the attack has finished. It only bites when Sustain sits below 1.00. 0 to 10 s.' },
        fr: { t: 'Déclin',
              b: 'Temps de descente du sommet vers le niveau de maintien, une fois l’attaque terminée. Il n’agit que si le maintien est inférieur à 1,00. 0 à 10 s.',
              reviewed: true },
        'zh-Hans': { t: '衰减', b: '起音结束后，从峰值下降到延音电平所需的时间。只有当延音低于 1.00 时它才起作用。0 至 10 s。', reviewed: 'bt' }
    },
    'tip.sustain': {
        en: { t: 'Sustain',
              b: 'Level a held note settles at after the decay, as a fraction of the sample’s own level. At 1.00 the sample plays untouched and Decay does nothing. 0.00 to 1.00.' },
        fr: { t: 'Maintien',
              b: 'Niveau auquel se stabilise une note tenue après le déclin, en fraction du niveau propre de l’échantillon. À 1,00 l’échantillon est joué tel quel et le déclin n’a aucun effet. 0,00 à 1,00.',
              reviewed: true },
        'zh-Hans': { t: '延音', b: '衰减之后，持续按住的音符稳定下来的电平，以采样自身电平的比例表示。在 1.00 时采样原样播放，衰减不起任何作用。0.00 至 1.00。', reviewed: 'bt' }
    },
    'tip.release': {
        en: { t: 'Release',
              b: 'Fade-out time after note-off. A long value lets a hall tail ring on; a short one cuts the note clean. 0 to 10 s.' },
        fr: { t: 'Relâchement',
              b: 'Temps de descente après le relâchement de la note. Une valeur longue laisse la queue de salle résonner ; une valeur courte coupe la note net. 0 à 10 s.',
              reviewed: true },
        'zh-Hans': { t: '释音', b: '松开音符之后的淡出时间。较长的值让厅堂尾音继续延续；较短的值则干净地切断音符。0 至 10 s。', reviewed: 'bt' }
    },
    'tip.polyphony': {
        en: { t: 'Polyphony',
              b: 'Greatest number of notes that may sound at once. Lower it to cap CPU on a large library; past the limit the oldest voice is stolen. 1 to 16 voices.' },
        fr: { t: 'Polyphonie',
              b: 'Nombre maximal de notes pouvant sonner en même temps. Abaissez-le pour limiter le processeur sur une grande banque ; au-delà de la limite, la voix la plus ancienne est remplacée. 1 à 16 voix.',
              reviewed: true },
        'zh-Hans': { t: '复音数', b: '允许同时发声的最大音符数。在大型音色库上调低它可以限制 CPU 占用；超出上限时最旧的声部会被抢占。1 至 16 个声部。', reviewed: 'bt' }
    },
    'tip.velocityCrossfade': {
        en: { t: 'Velocity Crossfade',
              b: 'How far neighbouring velocity layers blend into one another instead of switching abruptly. At 0.00 each layer starts exactly where the one below it stops. 0.00 to 1.00.' },
        fr: { t: 'Fondu de vélocité',
              b: 'Degré de fondu entre couches de vélocité voisines, au lieu d’un basculement net. À 0,00 chaque couche commence exactement là où s’arrête la précédente. 0,00 à 1,00.',
              reviewed: true },
        'zh-Hans': { t: '力度交叉渐变', b: '相邻力度层相互融合而不是突然切换的程度。在 0.00 时每一层正好从下一层结束的地方开始。0.00 至 1.00。', reviewed: 'bt' }
    },
    'tip.expression': {
        en: { t: 'Expression',
              b: 'Overall playing level, driven live by MIDI CC 11. What it does depends on the Dynamics mode: a post-mix volume trim under Velocity, a layer morph under CC Crossfade. 0 to 100 %.' },
        fr: { t: 'Expression',
              b: 'Niveau de jeu global, piloté en direct par le CC MIDI 11. Son effet dépend du mode de dynamique : un simple réglage de volume après mixage en Velocity, un fondu entre couches en CC Crossfade. 0 à 100 %.',
              reviewed: true },
        'zh-Hans': { t: '表情', b: '整体演奏电平，由 MIDI CC 11 实时驱动。它的作用取决于动态模式：在 Velocity 下是混合之后的音量微调，在 CC Crossfade 下则是层间渐变。0 至 100 %。', reviewed: 'bt' }
    },
    'tip.dynamicsMode': {
        en: { t: 'Dynamics Mode',
              b: 'Chooses what MIDI CC 11 controls. Velocity: note-on velocity picks the layer and CC 11 is only a volume trim. CC Crossfade: CC 11 morphs across every velocity layer mid-note, changing timbre as well as loudness.' },
        fr: { t: 'Mode de dynamique',
              b: 'Détermine ce que pilote le CC MIDI 11. Velocity : la vélocité choisit la couche et le CC 11 n’est qu’un réglage de volume. CC Crossfade : le CC 11 fond toutes les couches de vélocité en cours de note, changeant le timbre autant que l’intensité.',
              reviewed: true },
        'zh-Hans': { t: '动态模式', b: '选择 MIDI CC 11 控制什么。Velocity：音符触发力度挑选力度层，CC 11 只是一个音量微调。CC Crossfade：CC 11 在音符持续期间在所有力度层之间渐变，既改变音色也改变响度。', reviewed: 'bt' }
    },
    'tip.dynamicRange': {
        en: { t: 'Dynamic Range',
              b: 'How much quieter the softest layer sits below the loudest under CC Crossfade. Widen it for an exposed orchestral line, narrow it for a mix that must stay present throughout. 0.0 to 40.0 dB.' },
        fr: { t: 'Plage dynamique',
              b: 'Différence de niveau entre la couche la plus douce et la plus forte, en mode CC Crossfade. Élargissez-la pour une ligne orchestrale exposée, resserrez-la pour un mixage qui doit rester présent de bout en bout. 0,0 à 40,0 dB.',
              reviewed: true },
        'zh-Hans': { t: '动态范围', b: '在 CC Crossfade 下，最轻的一层比最响的一层低多少。为暴露的管弦声部把它加宽，为必须始终保持存在感的混音把它收窄。0.0 至 40.0 dB。', reviewed: 'bt' }
    },
    'tip.outputGain': {
        en: { t: 'Output Gain',
              b: 'Final level of the whole instrument, applied after every technique and layer trim. Use it to seat this instance against the rest of the mix. −24 to +24 dB.' },
        fr: { t: 'Gain de sortie',
              b: 'Niveau final de tout l’instrument, appliqué après chaque ajustement de technique et de couche. Utilisez-le pour caler cette instance sur le reste du mixage. −24 à +24 dB.',
              reviewed: true },
        'zh-Hans': { t: '输出增益', b: '整件乐器的最终电平，在所有技法微调和层微调之后施加。用它把这个实例安放在混音的其余部分之中。−24 至 +24 dB。', reviewed: 'bt' }
    },
    'tip.techniqueCount': {
        en: { t: 'Technique Count',
              b: 'How many playing-technique slots this instrument exposes. Add one for each articulation you have samples for; removing a slot hides its cells rather than deleting them. 1 to 8 slots.' },
        fr: { t: 'Nombre de techniques',
              b: 'Nombre d’emplacements de technique de jeu proposés par l’instrument. Ajoutez-en un par articulation dont vous avez des échantillons ; en retirer un masque ses cases sans les supprimer. 1 à 8 emplacements.',
              reviewed: true },
        'zh-Hans': { t: '技法数量', b: '这件乐器开放多少个演奏技法插槽。为每一种你有采样的演奏法添加一个；移除插槽只是隐藏它的格子，并不删除它们。1 至 8 个插槽。', reviewed: 'bt' }
    },
    'tip.techniqueSelect': {
        en: { t: 'Technique Select',
              b: 'The technique slot currently sounding, and the one the sample map and the trims are editing. Click a tab to switch, right-click a tab to rename it. Slots 1 to 8.' },
        fr: { t: 'Technique active',
              b: 'L’emplacement de technique en cours de lecture, celui que la carte d’échantillons et les ajustements modifient. Cliquez sur un onglet pour changer, clic droit pour le renommer. Emplacements 1 à 8.',
              reviewed: true },
        'zh-Hans': { t: '技法选择', b: '当前发声的技法插槽，也是采样映射和微调正在编辑的那一个。单击标签可切换，右键单击标签可重命名。插槽 1 至 8。', reviewed: 'bt' }
    },
    'tip.ksEnabled': {
        en: { t: 'Keyswitch Enabled',
              b: 'Turns keyswitching on: a note-on inside the range beside it selects a technique instead of sounding. It is off by default, so no note is ever swallowed until you ask for it. Off or On.' },
        fr: { t: 'Commutation par touche',
              b: 'Active la commutation par touche : une note jouée dans la plage voisine choisit une technique au lieu de sonner. Elle est désactivée par défaut, afin qu’aucune note ne soit absorbée sans votre accord. Arrêt ou Marche.',
              reviewed: true },
        'zh-Hans': { t: '启用键位切换', b: '打开键位切换：落在旁边范围内的音符会选择一个技法，而不发声。它默认关闭，因此在你主动要求之前不会有任何音符被吞掉。关或开。', reviewed: 'bt' }
    },
    'tip.ksLowNote': {
        en: { t: 'Keyswitch Low Note',
              b: 'Bottom of the keyswitch range, as a MIDI note number. Keep it below the register you actually play — the default, MIDI 0, is well out of the way. 0 to 127.' },
        fr: { t: 'Note basse de commutation',
              b: 'Limite inférieure de la plage de commutation, en numéro de note MIDI. Gardez-la sous le registre que vous jouez réellement ; la valeur par défaut, MIDI 0, est largement à l’écart. 0 à 127.',
              reviewed: true },
        'zh-Hans': { t: '键位切换最低音', b: '键位切换范围的下端，以 MIDI 音符号表示。把它保持在你实际演奏的音区之下——默认值 MIDI 0 远离演奏区域。0 至 127。', reviewed: 'bt' }
    },
    'tip.ksHighNote': {
        en: { t: 'Keyswitch High Note',
              b: 'Top of the keyswitch range. Leave one semitone per slot above the low note, or two keys collapse onto the same technique. 0 to 127.' },
        fr: { t: 'Note haute de commutation',
              b: 'Limite supérieure de la plage de commutation. Laissez un demi-ton par emplacement au-dessus de la note basse, sans quoi deux touches visent la même technique. 0 à 127.',
              reviewed: true },
        'zh-Hans': { t: '键位切换最高音', b: '键位切换范围的上端。在最低音之上为每个插槽留出一个半音，否则两个琴键会落到同一个技法上。0 至 127。', reviewed: 'bt' }
    },
    'tip.ccSelectEnabled': {
        en: { t: 'CC Select Enabled',
              b: 'Lets a MIDI controller choose the technique from its value, through the table below. Keyswitching still takes precedence wherever both are active. Off or On.' },
        fr: { t: 'Sélection par CC',
              b: 'Permet à un contrôleur MIDI de choisir la technique selon sa valeur, d’après le tableau ci-dessous. La commutation par touche reste prioritaire là où les deux sont actives. Arrêt ou Marche.',
              reviewed: true },
        'zh-Hans': { t: '启用 CC 选择', b: '让某个 MIDI 控制器根据它的值、通过下方的表格来选择技法。两者同时启用时，键位切换仍然优先。关或开。', reviewed: 'bt' }
    },
    'tip.ccNumber': {
        en: { t: 'CC Number',
              b: 'Which MIDI controller drives technique selection. CC 32 is the default; avoid CC 11, which Expression already listens to. 0 to 119.' },
        fr: { t: 'Numéro de CC',
              b: 'Contrôleur MIDI qui pilote la sélection de technique. Le CC 32 est la valeur par défaut ; évitez le CC 11, déjà écouté par Expression. 0 à 119.',
              reviewed: true },
        'zh-Hans': { t: 'CC 号', b: '哪一个 MIDI 控制器驱动技法选择。默认是 CC 32；避开 CC 11，表情已经在监听它。0 至 119。', reviewed: 'bt' }
    },
    'tip.pcEnabled': {
        en: { t: 'Program Change Enabled',
              b: 'Lets a MIDI program change select the technique, through the table below. It comes last in precedence, after keyswitching and CC. Off or On.' },
        fr: { t: 'Changement de programme',
              b: 'Permet à un changement de programme MIDI de choisir la technique, d’après le tableau ci-dessous. Il vient en dernier, après la commutation par touche et le CC. Arrêt ou Marche.',
              reviewed: true },
        'zh-Hans': { t: '启用程序变更', b: '让 MIDI 程序变更通过下方的表格选择技法。它的优先级最低，排在键位切换和 CC 之后。关或开。', reviewed: 'bt' }
    },

    // ── the two chrome tips ────────────────────────────────────────────────
    // The gear tip is what tells a user hover-help exists at all, so it must
    // describe ONLY what this popover actually holds. It holds the language
    // selector and nothing else — no hover-help toggle, which O-Tapestop's
    // wording promises and this plugin does not have. A tip that lies is worse
    // than no tip.
    'tip.gear': {
        en: { t: 'Settings',
              b: 'Opens the settings panel. It holds the interface language and nothing else. Hover any control on this page for the same kind of help you are reading now.' },
        fr: { t: 'Réglages',
              b: 'Ouvre le panneau de réglages. Il contient la langue de l’interface, et rien d’autre. Survolez n’importe quelle commande de cette page pour obtenir la même aide que celle-ci.',
              reviewed: true },
        'zh-Hans': { t: '设置', b: '打开设置面板。它只包含界面语言，没有别的。把指针停在本页任何一个控件上，都会得到你正在读的这种帮助。', reviewed: 'bt' }
    },
    'tip.langSelect': {
        en: { t: 'Language',
              // v1.27.0. The enumeration ("… between English and French") is
              // REMOVED, not extended. It counted the selector's own options and
              // went false the moment a third landed — the same shipped defect
              // O-Octagon, O-Bitrot and O-Chorus each carried into this rollout.
              // Naming all three instead would put Han inside the en and fr
              // bodies, which moves the English tooltip's own geometry and drags
              // the CJK font tail onto the very baseline every gate measures
              // against. The selector already lists the languages in their own
              // endonyms — the one form a reader recognises without knowing the
              // page language — so a body that counts them duplicates the
              // control it describes and goes stale again at the next language.
              b: 'Switches every caption, button and hover-help on this page. Value readouts, tuning names, note names and preset filenames stay exactly as they are.' },
        fr: { t: 'Langue',
              b: 'Change la langue de toutes les légendes, de tous les boutons et de toutes les infobulles de cette page. Les valeurs affichées, les noms de systèmes d’accord, les noms de notes et les noms de fichiers de préréglages restent inchangés.',
              reviewed: true },
        'zh-Hans': { t: '语言', b: '切换本页每一个标题、按钮和悬停帮助的语言。数值读数、调音名称、音名和预设文件名保持原样。', reviewed: 'bt' }
    },
    // v1.26.0 — the switch that reaches this whole layer.
    'tip.tipsToggle': {
        en: { t: 'Hover Help',
              b: 'Turns this hover help on and off. With it off, only the gear and this '
               + 'switch keep explaining themselves.' },
        fr: { t: 'Infobulles',
              b: 'Active ou désactive ces infobulles. Une fois désactivées, seuls '
               + 'l’engrenage et ce commutateur continuent de s’expliquer.',
              reviewed: true },
        'zh-Hans': { t: '悬停帮助', b: '打开或关闭这个悬停帮助。关闭之后，只有齿轮和这个开关还会继续解释自己。', reviewed: 'bt' }
    },
});

// ── LABELS — one string, no body ───────────────────────────────────────────
export const LABELS = Object.freeze({

    // ── Header ────────────────────────────────────────────────────────────
    // The <h1> is NOT keyed: "O-MicrotonalSampler" is the product name and is
    // I18N_EXEMPT below. #tuning-readout holds the active tuning's name, which
    // is data from the C++ engine.
    'label.tabSampleMap':  { en: { t: 'Sample Map' },   fr: { t: 'Échantillons',  reviewed: true },
        'zh-Hans': { t: '采样映射', reviewed: 'bt' }
    },
    'label.tabTuning':     { en: { t: 'Tuning' },       fr: { t: 'Accord',         reviewed: true },
        'zh-Hans': { t: '调音', reviewed: 'bt' }
    },
    'label.tabAbout':      { en: { t: 'About' },        fr: { t: 'À propos',      reviewed: true },
        'zh-Hans': { t: '关于', reviewed: 'bt' }
    },
    'label.savePreset':    { en: { t: 'Save Preset…' }, fr: { t: 'Enreg. prér.…', reviewed: true },
        'zh-Hans': { t: '保存预设…', reviewed: 'bt' }
    },
    'label.loadPreset':    { en: { t: 'Load Preset…' }, fr: { t: 'Ouvrir prér.…', reviewed: true },
        'zh-Hans': { t: '载入预设…', reviewed: 'bt' }
    },
    'label.language':      { en: { t: 'Language' },     fr: { t: 'Langue',        reviewed: true },
        'zh-Hans': { t: '语言', reviewed: 'bt' }
    },

    // v1.26.0. All four renderings below are settled glossary ROOTS, copied
    // rather than authored: scripts/i18n-fr-glossary.js carries them as the
    // roots for 'hover help', 'on', 'off' and 'toggle hover help'. They take
    // the same review mark this file's other roots carry, and for the same
    // reason — they are not new machine output.
    'label.hoverHelp': { en: { t: 'Hover help' }, fr: { t: 'Infobulles', reviewed: true },
        'zh-Hans': { t: '悬停帮助', reviewed: 'bt' }
    },
    'ui.on':           { en: { t: 'On' },         fr: { t: 'Marche', reviewed: true },
        'zh-Hans': { t: '开', reviewed: 'bt' }
    },
    'ui.off':          { en: { t: 'Off' },        fr: { t: 'Arrêt',  reviewed: true },
        'zh-Hans': { t: '关', reviewed: 'bt' }
    },

    // ── Folder drop zone ──────────────────────────────────────────────────
    'label.dropFolderHere': { en: { t: 'Drop folder here' }, fr: { t: 'Déposer un dossier ici', reviewed: true },
        'zh-Hans': { t: '将文件夹拖放到此处', reviewed: 'bt' }
    },
    'label.or':             { en: { t: 'or' },              fr: { t: 'ou',                     reviewed: true },
        'zh-Hans': { t: '或', reviewed: 'bt' }
    },
    'label.loadFolder':     { en: { t: 'Load Folder…' },    fr: { t: 'Charger dossier…',       reviewed: true },
        'zh-Hans': { t: '载入文件夹…', reviewed: 'bt' }
    },
    'label.batchLoop':      { en: { t: 'Batch loop…' },     fr: { t: 'Boucles en lot…',        reviewed: true },
        'zh-Hans': { t: '批量循环…', reviewed: 'bt' }
    },
    'label.clearSamples':   { en: { t: 'Clear samples' },   fr: { t: 'Effacer',                  reviewed: true },
        'zh-Hans': { t: '清除采样', reviewed: 'bt' }
    },

    // ── Technique preset row ──────────────────────────────────────────────
    // The four family names are CAPTIONS: the <option> VALUES the code keys on
    // are 'strings' … 'generic' and are untouched, and none of the four is an
    // AudioParameterChoice option or a JSON preset filename. The toast that
    // reports the change reads these same four keys, so the two cannot drift.
    'label.techniquePreset': { en: { t: 'Technique preset' }, fr: { t: 'Préréglage de techniques', reviewed: true },
        'zh-Hans': { t: '技法预设', reviewed: 'bt' }
    },
    'label.chooseFamily':    { en: { t: 'Choose family…' },   fr: { t: 'Choisir une famille…',    reviewed: true },
        'zh-Hans': { t: '选择乐器族…', reviewed: 'bt' }
    },
    'label.familyStrings':   { en: { t: 'Strings' },          fr: { t: 'Cordes',                  reviewed: true },
        'zh-Hans': { t: '弦乐', reviewed: 'bt' }
    },
    'label.familyWinds':     { en: { t: 'Winds' },            fr: { t: 'Bois',                    reviewed: true },
        'zh-Hans': { t: '木管', reviewed: 'bt' }
    },
    'label.familyBrass':     { en: { t: 'Brass' },            fr: { t: 'Cuivres',                 reviewed: true },
        'zh-Hans': { t: '铜管', reviewed: 'bt' }
    },
    'label.familyGeneric':   { en: { t: 'Generic' },          fr: { t: 'Générique',               reviewed: true },
        'zh-Hans': { t: '通用', reviewed: 'bt' }
    },

    // ── Keyswitch controls ────────────────────────────────────────────────
    // KS is the standard abbreviation for a keyswitch in both languages, and
    // Dorico's own French UI keeps it; sameAsEn is a decision, not a gap.
    'label.ks':     { en: { t: 'KS' },   fr: { t: 'KS',   reviewed: true, sameAsEn: true },
        'zh-Hans': { t: 'KS', reviewed: 'bt', sameAsEn: true }
    },
    'label.ksLow':  { en: { t: 'low' },  fr: { t: 'min',  reviewed: true,
                                                termNote: 'the two BOUNDS of a MIDI note-number range, read off the pair of number fields beside them — Grave/Aigu name a timbral register, not a range end. Width says the same: Grave is 30.00 px in a 26.00 px box whose only clearance is the 4.00 px gap to its own input' },
        'zh-Hans': { t: '低', reviewed: 'bt' }
    },
    'label.ksHigh': { en: { t: 'high' }, fr: { t: 'max',  reviewed: true,
                                                termNote: 'the two BOUNDS of a MIDI note-number range, read off the pair of number fields beside them — Grave/Aigu name a timbral register, not a range end. Width says the same: Grave is 30.00 px in a 26.00 px box whose only clearance is the 4.00 px gap to its own input' },
        'zh-Hans': { t: '高', reviewed: 'bt' }
    },

    // ── Trigger panel ─────────────────────────────────────────────────────
    'label.triggersHeading':   { en: { t: 'Triggers (CC + PC)' },            fr: { t: 'Déclencheurs (CC + PC)',        reviewed: true },
        'zh-Hans': { t: '触发（CC + PC）', reviewed: 'bt' }
    },
    'label.triggerPrecedence': { en: { t: 'KS > CC > PC > history' },        fr: { t: 'KS > CC > PC > historique',     reviewed: true },
        'zh-Hans': { t: 'KS > CC > PC > 历史', reviewed: 'bt' }
    },
    'label.ccTrigger':         { en: { t: 'CC trigger' },                    fr: { t: 'Déclencheur CC',                reviewed: true },
        'zh-Hans': { t: 'CC 触发', reviewed: 'bt' }
    },
    'label.ccNumber':          { en: { t: 'CC#' },                           fr: { t: 'CC N°',                         reviewed: true },
        'zh-Hans': { t: 'CC 号', reviewed: 'bt' }
    },
    'label.ccHint':            { en: { t: 'value 0–127 → technique slot' },  fr: { t: 'valeur 0–127 → emplacement',    reviewed: true },
        'zh-Hans': { t: '值 0–127 → 技法插槽', reviewed: 'bt' }
    },
    'label.pcTrigger':         { en: { t: 'PC trigger' },                    fr: { t: 'Déclencheur PC',                reviewed: true },
        'zh-Hans': { t: 'PC 触发', reviewed: 'bt' }
    },
    'label.pcHint':            { en: { t: 'program # → technique slot' },    fr: { t: 'n° de programme → emplacement', reviewed: true },
        'zh-Hans': { t: '程序号 → 技法插槽', reviewed: 'bt' }
    },
    // The two tables have IDENTICAL headers, and a key is owned by ONE
    // element: two <th>slot</th> nodes need two keys or the second is never
    // swept. Hence the `2` suffixes rather than a shared key.
    'label.thSlot':  { en: { t: 'slot' }, fr: { t: 'empl.', reviewed: true },
        'zh-Hans': { t: '插槽', reviewed: 'bt' }
    },
    'label.thLow':   { en: { t: 'low' },  fr: { t: 'min',   reviewed: true,
                                                 termNote: 'in the CC-trigger table, low/high are controller VALUES 0-127, not pitches; Grave/Aigu would name a register this column never holds (it fits at 33.13 px in a 104.66 px th, so this is meaning, not width)' },
        'zh-Hans': { t: '低', reviewed: 'bt' }
    },
    'label.thHigh':  { en: { t: 'high' }, fr: { t: 'max',   reviewed: true,
                                                 termNote: 'in the CC-trigger table, low/high are controller VALUES 0-127, not pitches; Grave/Aigu would name a register this column never holds (it fits at 33.13 px in a 104.66 px th, so this is meaning, not width)' },
        'zh-Hans': { t: '高', reviewed: 'bt' }
    },
    'label.thTech':  { en: { t: 'tech' }, fr: { t: 'tech.', reviewed: true, sameAsEn: true },
        'zh-Hans': { t: '技法', reviewed: 'bt' }
    },
    'label.thSlot2': { en: { t: 'slot' }, fr: { t: 'empl.', reviewed: true },
        'zh-Hans': { t: '插槽', reviewed: 'bt' }
    },
    'label.thPc':    { en: { t: 'PC#' },  fr: { t: 'PC N°', reviewed: true },
        'zh-Hans': { t: 'PC 号', reviewed: 'bt' }
    },
    'label.thTech2': { en: { t: 'tech' }, fr: { t: 'tech.', reviewed: true, sameAsEn: true },
        'zh-Hans': { t: '技法', reviewed: 'bt' }
    },
    'label.resetDefaults': { en: { t: 'Reset to defaults' }, fr: { t: 'Valeurs par défaut', reviewed: true },
        'zh-Hans': { t: '恢复默认值', reviewed: 'bt' }
    },

    // ── Trim panel ────────────────────────────────────────────────────────
    // #trim-active-tech is NOT keyed: it holds a technique NAME the user can
    // rename, so it is a readout node (D-01 arm 3) and its placeholder "ord" is
    // I18N_EXEMPT. The four layer captions p / mp / mf / f are dynamic markings
    // — Italian musical notation, not English — and are exempt too.
    'label.trimsHeading':   { en: { t: 'Trims (loudness)' },                       fr: { t: 'Ajustements (niveau)',                       reviewed: true },
        'zh-Hans': { t: '微调（响度）', reviewed: 'bt' }
    },
    'label.trimTechnique':  { en: { t: 'Technique' },                              fr: { t: 'Technique',                                  reviewed: true, sameAsEn: true },
        'zh-Hans': { t: '技法', reviewed: 'bt' }
    },
    // quick 261019-gk9: the reset moved to Alt/Option-click; double-click now
    // opens value entry. Kept near the old caption's length (the caption
    // already overhangs its offsetParent — see the note above).
    'label.trimHint':       { en: { t: 'Alt-click → 0 dB · double-click to type' }, fr: { t: 'Alt-clic → 0 dB · double-clic pour saisir', reviewed: false },
        'zh-Hans': { t: 'Alt 点击 → 0 dB · 双击输入数值', reviewed: 'mt' }
    },
    'label.resetAllTrims':  { en: { t: 'Reset all trims' },                        fr: { t: 'Tout réinitialiser',                         reviewed: true },
        'zh-Hans': { t: '全部重置', reviewed: 'bt' }
    },

    // ── Grid context menu + issues ────────────────────────────────────────
    'label.ctxReplace':        { en: { t: 'Replace…' },         fr: { t: 'Remplacer…',             reviewed: true },
        'zh-Hans': { t: '替换…', reviewed: 'bt' }
    },
    'label.ctxOpenLoopEditor': { en: { t: 'Open Loop Editor' }, fr: { t: 'Ouvrir l’éditeur de boucle', reviewed: true },
        'zh-Hans': { t: '打开循环编辑器', reviewed: 'bt' }
    },
    'label.ctxDeleteSample':   { en: { t: 'Delete sample' },    fr: { t: 'Supprimer l’échantillon', reviewed: true },
        'zh-Hans': { t: '删除采样', reviewed: 'bt' }
    },
    'label.issues':            { en: { t: 'Issues' },           fr: { t: 'Problèmes',              reviewed: true },
        'zh-Hans': { t: '问题', reviewed: 'bt' }
    },
    // §6 — the count sits after a colon beside an invariant plural noun
    // phrase, so nothing inflects at 0, 1 or n in either language.
    'label.issuesSummary':     { en: { t: 'Issues · files skipped: {n}' },
                                 fr: { t: 'Problèmes · fichiers ignorés : {n}', reviewed: true },
        'zh-Hans': { t: '问题 · 已跳过文件：{n}', reviewed: 'bt' }
    },

    // ── Loop editor ───────────────────────────────────────────────────────
    'label.loopPlaceholder': { en: { t: 'Select a loaded sample slot to edit loop points' },
                               fr: { t: 'Sélectionnez une case chargée pour modifier ses points de boucle', reviewed: true },
        'zh-Hans': { t: '选择一个已载入的采样格以编辑循环点', reviewed: 'bt' }
    },
    'label.loopStartCap':    { en: { t: 'Loop start:' },          fr: { t: 'Début de boucle :',   reviewed: true },
        'zh-Hans': { t: '循环起点：', reviewed: 'bt' }
    },
    'label.loopEndCap':      { en: { t: 'Loop end:' },            fr: { t: 'Fin de boucle :',     reviewed: true },
        'zh-Hans': { t: '循环终点：', reviewed: 'bt' }
    },
    'label.loopModeCap':     { en: { t: 'Mode:' },                fr: { t: 'Mode :',              reviewed: true },
        'zh-Hans': { t: '模式：', reviewed: 'bt' }
    },
    'label.loopReset':       { en: { t: 'Reset to auto-detect' }, fr: { t: 'Détection auto',      reviewed: true },
        'zh-Hans': { t: '自动检测', reviewed: 'bt' }
    },
    'label.loopCancel':      { en: { t: 'Cancel' },               fr: { t: 'Annuler',             reviewed: true },
        'zh-Hans': { t: '取消', reviewed: 'bt' }
    },
    'label.loopApply':       { en: { t: 'Apply' },                fr: { t: 'Appliquer',           reviewed: true },
        'zh-Hans': { t: '应用', reviewed: 'bt' }
    },
    'label.variantOf':       { en: { t: 'Variant {i} of {n}' },   fr: { t: 'Variante {i} sur {n}', reviewed: true },
        'zh-Hans': { t: '变体 {i} / {n}', reviewed: 'bt' }
    },

    // ── Generic confirmation dialog ───────────────────────────────────────
    // EVERY dialog's Cancel button carries its OWN key. A key is owned by one
    // element (contract §1) and applyI18n sweeps per element, so seven dialogs
    // sharing one 'label.cancel' would leave six of them unswept.
    'label.areYouSure': { en: { t: 'Are you sure?' }, fr: { t: 'Êtes-vous sûr ?', reviewed: true },
        'zh-Hans': { t: '确定吗？', reviewed: 'bt' }
    },
    'label.cancel':     { en: { t: 'Cancel' },        fr: { t: 'Annuler',         reviewed: true },
        'zh-Hans': { t: '取消', reviewed: 'bt' }
    },
    'label.confirm':    { en: { t: 'Confirm' },       fr: { t: 'Confirmer',       reviewed: true },
        'zh-Hans': { t: '确认', reviewed: 'bt' }
    },

    // ── Batch loop dialog ─────────────────────────────────────────────────
    'label.batchLoopTitle':  { en: { t: 'Batch loop points' }, fr: { t: 'Points de boucle en lot', reviewed: true },
        'zh-Hans': { t: '批量循环点', reviewed: 'bt' }
    },
    'label.batchLoopBlurb':  { en: { t: 'Apply one loop region to every loaded sample at once. One-shot samples (too short to loop) are left untouched.' },
                               fr: { t: 'Applique une même région de boucle à tous les échantillons chargés. Les one-shot (trop courts pour boucler) restent intacts.', reviewed: true },
        'zh-Hans': { t: '一次为所有已载入的采样应用同一个循环区间。单次采样（太短，无法循环）保持不变。', reviewed: 'bt' }
    },
    'label.blUnits':         { en: { t: 'Units' },             fr: { t: 'Unités',           reviewed: true },
        'zh-Hans': { t: '单位', reviewed: 'bt' }
    },
    'label.blProportional':  { en: { t: 'Proportional (%)' },  fr: { t: 'Proportionnel (%)', reviewed: true },
        'zh-Hans': { t: '比例（%）', reviewed: 'bt' }
    },
    'label.blMilliseconds':  { en: { t: 'Milliseconds' },      fr: { t: 'Millisecondes',    reviewed: true },
        'zh-Hans': { t: '毫秒', reviewed: 'bt' }
    },
    'label.blLoopStart':     { en: { t: 'Loop start' },        fr: { t: 'Début de boucle',  reviewed: true },
        'zh-Hans': { t: '循环起点', reviewed: 'bt' }
    },
    'label.blLoopEnd':       { en: { t: 'Loop end' },          fr: { t: 'Fin de boucle',    reviewed: true },
        'zh-Hans': { t: '循环终点', reviewed: 'bt' }
    },
    'label.cancelBl':        { en: { t: 'Cancel' },            fr: { t: 'Annuler',          reviewed: true },
        'zh-Hans': { t: '取消', reviewed: 'bt' }
    },
    'label.blApplyAll':      { en: { t: 'Apply to all' },      fr: { t: 'Tout appliquer',   reviewed: true },
        'zh-Hans': { t: '全部应用', reviewed: 'bt' }
    },
    'label.blErrPercent':    { en: { t: 'Start and end must be 0–100 %, with end greater than start.' },
                               fr: { t: 'Début et fin doivent être entre 0 et 100 %, la fin après le début.', reviewed: true },
        'zh-Hans': { t: '起点与终点必须在 0 至 100 % 之间，且终点大于起点。', reviewed: 'bt' }
    },
    'label.blErrMs':         { en: { t: 'Start and end must be in ms, with end greater than start.' },
                               fr: { t: 'Début et fin doivent être en ms, la fin après le début.', reviewed: true },
        'zh-Hans': { t: '起点与终点必须以毫秒为单位，且终点大于起点。', reviewed: 'bt' }
    },

    // ── Diagnostic dialog ─────────────────────────────────────────────────
    'label.diagnostic':      { en: { t: 'Diagnostic' },  fr: { t: 'Diagnostic', reviewed: true, sameAsEn: true },
        'zh-Hans': { t: '诊断', reviewed: 'bt' }
    },
    'label.diagnosticHint':  { en: { t: 'Auto-copied to clipboard. Select the text below and ⌘C if it wasn\'t.' },
                               fr: { t: 'Copié automatiquement dans le presse-papiers. Sinon, sélectionnez le texte ci-dessous puis ⌘C.', reviewed: true },
        'zh-Hans': { t: '已自动复制到剪贴板。若未复制，请选中下方文本并按 ⌘C。', reviewed: 'bt' }
    },
    'label.diagCopied':      { en: { t: 'Auto-copied to clipboard. (Select below + ⌘C if you need it again.)' },
                               fr: { t: 'Copié automatiquement dans le presse-papiers. (Sélectionnez ci-dessous + ⌘C si besoin.)', reviewed: true },
        'zh-Hans': { t: '已自动复制到剪贴板。（如需再次复制，请选中下方文本并按 ⌘C。）', reviewed: 'bt' }
    },
    'label.diagCopyBlocked': { en: { t: 'Clipboard write blocked — select the text below and ⌘C to copy.' },
                               fr: { t: 'Écriture dans le presse-papiers bloquée — sélectionnez le texte ci-dessous puis ⌘C.', reviewed: true },
        'zh-Hans': { t: '剪贴板写入被阻止——请选中下方文本并按 ⌘C 复制。', reviewed: 'bt' }
    },
    'label.copyAgain':       { en: { t: 'Copy again' },  fr: { t: 'Copier à nouveau', reviewed: true },
        'zh-Hans': { t: '再次复制', reviewed: 'bt' }
    },
    'label.copied':          { en: { t: 'Copied ✓' },    fr: { t: 'Copié ✓',          reviewed: true },
        'zh-Hans': { t: '已复制 ✓', reviewed: 'bt' }
    },
    'label.copyFailed':      { en: { t: 'Copy failed' }, fr: { t: 'Échec de la copie', reviewed: true },
        'zh-Hans': { t: '复制失败', reviewed: 'bt' }
    },
    'label.close':           { en: { t: 'Close' },       fr: { t: 'Fermer',           reviewed: true },
        'zh-Hans': { t: '关闭', reviewed: 'bt' }
    },

    // ── Missing-folder dialog ─────────────────────────────────────────────
    // The highest-value strings on this page: they are what a French user reads
    // when a reopened session cannot find its samples. Each face is keyed
    // separately rather than interpolated, so neither reads as a sentence with
    // a hole in it.
    'label.folderNotFound':            { en: { t: 'Sample folder not found' }, fr: { t: 'Dossier d’échantillons introuvable', reviewed: true },
        'zh-Hans': { t: '找不到采样文件夹', reviewed: 'bt' }
    },
    'label.folderNotFoundMsgNamed':    { en: { t: 'The sample folder "{name}" was not found at its saved location. Locate it now, or skip and load samples manually.' },
                                         fr: { t: 'Le dossier d’échantillons « {name} » est introuvable à son emplacement enregistré. Localisez-le maintenant, ou passez et chargez les échantillons manuellement.', reviewed: true },
        'zh-Hans': { t: '在保存的位置找不到采样文件夹“{name}”。现在定位它，或跳过并手动载入采样。', reviewed: 'bt' }
    },
    'label.folderNotFoundMsgUnnamed':  { en: { t: 'The saved sample folder was not found. Locate it now, or skip and load samples manually.' },
                                         fr: { t: 'Le dossier d’échantillons enregistré est introuvable. Localisez-le maintenant, ou passez et chargez les échantillons manuellement.', reviewed: true },
        'zh-Hans': { t: '找不到已保存的采样文件夹。现在定位它，或跳过并手动载入采样。', reviewed: 'bt' }
    },
    'label.dragDropNotEmbedded':       { en: { t: 'Drag-dropped samples not embedded' }, fr: { t: 'Échantillons déposés non intégrés', reviewed: true },
        'zh-Hans': { t: '拖放的采样未嵌入', reviewed: 'bt' }
    },
    'label.dragDropMsgNamed':          { en: { t: 'Samples were drag-dropped from "{name}" without "Embed audio" enabled, so they could not be re-loaded automatically. Re-drag the folder onto the plugin, or browse to its current location.' },
                                         fr: { t: 'Les échantillons ont été déposés depuis « {name} » sans « Intégrer l’audio », ils n’ont donc pas pu être rechargés automatiquement. Redéposez le dossier sur le plugin, ou parcourez jusqu’à son emplacement actuel.', reviewed: true },
        'zh-Hans': { t: '采样是从“{name}”拖放进来的，且未启用“嵌入音频”，因此无法自动重新载入。请把文件夹重新拖到插件上，或浏览到它当前的位置。', reviewed: 'bt' }
    },
    'label.dragDropMsgUnnamed':        { en: { t: 'Samples were drag-dropped without "Embed audio" enabled, so they could not be re-loaded automatically. Re-drag the folder onto the plugin, or browse to its current location.' },
                                         fr: { t: 'Les échantillons ont été déposés sans « Intégrer l’audio », ils n’ont donc pas pu être rechargés automatiquement. Redéposez le dossier sur le plugin, ou parcourez jusqu’à son emplacement actuel.', reviewed: true },
        'zh-Hans': { t: '采样是拖放进来的，且未启用“嵌入音频”，因此无法自动重新载入。请把文件夹重新拖到插件上，或浏览到它当前的位置。', reviewed: 'bt' }
    },
    'label.skip':                      { en: { t: 'Skip' },              fr: { t: 'Passer',             reviewed: true },
        'zh-Hans': { t: '跳过', reviewed: 'bt' }
    },
    'label.locateFolder':              { en: { t: 'Locate folder…' },    fr: { t: 'Localiser le dossier…', reviewed: true },
        'zh-Hans': { t: '定位文件夹…', reviewed: 'bt' }
    },
    'label.browseForFolder':           { en: { t: 'Browse for folder…' }, fr: { t: 'Parcourir…',        reviewed: true },
        'zh-Hans': { t: '浏览…', reviewed: 'bt' }
    },
    // v1.29.0: kind="file" face — a restored single-cell sample whose file is
    // gone. Locate picks a FILE and reloads only that cell.
    'label.fileNotFound':              { en: { t: 'Sample file not found' }, fr: { t: 'Fichier d’échantillon introuvable', reviewed: false },
        'zh-Hans': { t: '找不到采样文件', reviewed: 'mt' }
    },
    'label.fileNotFoundMsgNamed':      { en: { t: 'The sample file "{name}" was not found at its saved location. Locate it now to reload its cell, or skip and load it manually.' },
                                         fr: { t: 'Le fichier d’échantillon « {name} » est introuvable à son emplacement enregistré. Localisez-le maintenant pour recharger sa case, ou passez et chargez-le manuellement.', reviewed: false },
        'zh-Hans': { t: '在保存的位置找不到采样文件“{name}”。现在定位它以重新载入其单元格，或跳过并手动载入。', reviewed: 'mt' }
    },
    'label.fileNotFoundMsgUnnamed':    { en: { t: 'A saved sample file was not found. Locate it now to reload its cell, or skip and load it manually.' },
                                         fr: { t: 'Un fichier d’échantillon enregistré est introuvable. Localisez-le maintenant pour recharger sa case, ou passez et chargez-le manuellement.', reviewed: false },
        'zh-Hans': { t: '找不到一个已保存的采样文件。现在定位它以重新载入其单元格，或跳过并手动载入。', reviewed: 'mt' }
    },
    'label.locateFile':                { en: { t: 'Locate file…' },      fr: { t: 'Localiser le fichier…', reviewed: false },
        'zh-Hans': { t: '定位文件…', reviewed: 'mt' }
    },

    // ── Round-robin confirmation ──────────────────────────────────────────
    // SPLIT per §5: the paragraph wraps three <code> filename tokens, which are
    // literals the C++ FilenameParser matches and must not be translated.
    'label.rrTitle':      { en: { t: 'Multiple samples for the same note' }, fr: { t: 'Plusieurs échantillons pour la même note', reviewed: true },
        'zh-Hans': { t: '同一音符有多个采样', reviewed: 'bt' }
    },
    'label.rrBodyBefore': { en: { t: 'The folder contains more than one sample for the same note and velocity layer, without explicit' },
                            fr: { t: 'Le dossier contient plusieurs échantillons pour la même note et la même couche de vélocité, sans jetons', reviewed: true },
        'zh-Hans': { t: '该文件夹中同一音符、同一力度层有多个采样，文件名中没有明确的', reviewed: 'bt' }
    },
    'label.rrBodyAfter':  { en: { t: 'tokens in the filenames. Treat them as round-robin variants?' },
                            fr: { t: 'dans les noms. Les traiter comme des variantes round-robin ?', reviewed: true },
        'zh-Hans': { t: '标记。要把它们当作循环轮替变体吗？', reviewed: 'bt' }
    },
    'label.rrCancel':     { en: { t: 'Cancel load' },       fr: { t: 'Annuler le chargement', reviewed: true },
        'zh-Hans': { t: '取消载入', reviewed: 'bt' }
    },
    'label.rrAccept':     { en: { t: 'Treat as variants' }, fr: { t: 'Traiter en variantes',  reviewed: true },
        'zh-Hans': { t: '当作变体', reviewed: 'bt' }
    },
    'label.rrCellHead':   { en: { t: 'MIDI {n} · {mark}' }, fr: { t: 'MIDI {n} · {mark}',     reviewed: true, sameAsEn: true },
        'zh-Hans': { t: 'MIDI {n} · {mark}', reviewed: 'bt', sameAsEn: true }
    },

    // ── Folder-load options dialog ────────────────────────────────────────
    'label.floTitle':            { en: { t: 'Load samples' },          fr: { t: 'Charger des échantillons', reviewed: true },
        'zh-Hans': { t: '载入采样', reviewed: 'bt' }
    },
    'label.floLayer':            { en: { t: 'Layer' },                 fr: { t: 'Couche',                   reviewed: true },
        'zh-Hans': { t: '层', reviewed: 'bt' }
    },
    'label.floTechnique':        { en: { t: 'Technique' },             fr: { t: 'Technique', reviewed: true, sameAsEn: true },
        'zh-Hans': { t: '技法', reviewed: 'bt' }
    },
    'label.floWhenLoading':      { en: { t: 'When loading' },          fr: { t: 'Au chargement',            reviewed: true },
        'zh-Hans': { t: '载入时', reviewed: 'bt' }
    },
    'label.floAddToLayer':       { en: { t: 'Add to layer' },          fr: { t: 'Ajouter à la couche',      reviewed: true },
        'zh-Hans': { t: '添加到该层', reviewed: 'bt' }
    },
    'label.floReplaceLayer':     { en: { t: 'Replace this layer' },    fr: { t: 'Remplacer cette couche',   reviewed: true },
        'zh-Hans': { t: '替换该层', reviewed: 'bt' }
    },
    'label.floReplaceAll':       { en: { t: 'Replace all samples' },   fr: { t: 'Remplacer tout',           reviewed: true },
        'zh-Hans': { t: '替换全部采样', reviewed: 'bt' }
    },
    'label.floMergeRr':          { en: { t: 'Layer as round-robin' },  fr: { t: 'Superposer en round-robin', reviewed: true },
        'zh-Hans': { t: '叠加为循环轮替', reviewed: 'bt' }
    },
    'label.floForceLayer':       { en: { t: 'Force all samples onto this layer' },     fr: { t: 'Forcer tous les échantillons sur cette couche',    reviewed: true },
        'zh-Hans': { t: '强制所有采样进入该层', reviewed: 'bt' }
    },
    'label.floForceTechnique':   { en: { t: 'Force all samples onto this technique' }, fr: { t: 'Forcer tous les échantillons sur cette technique', reviewed: true },
        'zh-Hans': { t: '强制所有采样进入该技法', reviewed: 'bt' }
    },
    // SPLIT per §5 around the <code> filename tokens. Two keys per half,
    // because the same English opens both lines and each <span> is its own
    // element with its own key.
    'label.floTokensBefore':     { en: { t: 'Otherwise filename tokens (' }, fr: { t: 'Sinon les jetons du fichier (', reviewed: true },
        'zh-Hans': { t: '否则使用文件名标记 (', reviewed: 'bt' }
    },
    'label.floTokensBefore2':    { en: { t: 'Otherwise filename tokens (' }, fr: { t: 'Sinon les jetons du fichier (', reviewed: true },
        'zh-Hans': { t: '否则使用文件名标记 (', reviewed: 'bt' }
    },
    'label.floTokensAfterLayer': { en: { t: ', etc.) decide the layer' },     fr: { t: ', etc.) décident de la couche',        reviewed: true },
        'zh-Hans': { t: '等）决定所在层', reviewed: 'bt' }
    },
    'label.floTokensAfterTech':  { en: { t: ', etc.) decide the technique' }, fr: { t: ', etc.) décident de la technique',     reviewed: true },
        'zh-Hans': { t: '等）决定所用技法', reviewed: 'bt' }
    },
    'label.floEmbed':            { en: { t: 'Embed audio in project state' }, fr: { t: 'Intégrer l’audio dans le projet', reviewed: true },
        'zh-Hans': { t: '将音频嵌入工程状态', reviewed: 'bt' }
    },
    'label.floEmbedSize':        { en: { t: 'Project state will grow by ~{size}.' },
                                   fr: { t: 'L’état du projet augmentera d’environ {size}.', reviewed: true },
        'zh-Hans': { t: '工程状态将增大约 {size}。', reviewed: 'bt' }
    },
    'label.floEmbedSizePending': { en: { t: 'Size will be confirmed after folder selection.' },
                                   fr: { t: 'La taille sera confirmée après le choix du dossier.', reviewed: true },
        'zh-Hans': { t: '选定文件夹后将确认大小。', reviewed: 'bt' }
    },
    'label.cancelFlo':           { en: { t: 'Cancel' }, fr: { t: 'Annuler', reviewed: true },
        'zh-Hans': { t: '取消', reviewed: 'bt' }
    },
    'label.floLoad':             { en: { t: 'Load…' },  fr: { t: 'Charger…', reviewed: true },
        'zh-Hans': { t: '载入…', reviewed: 'bt' }
    },

    // ── Embed-size confirmation ───────────────────────────────────────────
    'label.embedTitle':      { en: { t: 'Embed audio in project?' }, fr: { t: 'Intégrer l’audio au projet ?', reviewed: true },
        'zh-Hans': { t: '将音频嵌入工程吗？', reviewed: 'bt' }
    },
    'label.embedDetail':     { en: { t: 'The audio data will be written into your DAW project file. Project saves and reopens will be slower for large libraries, but the samples will travel with the project across folders and machines.' },
                               fr: { t: 'Les données audio seront écrites dans le fichier de projet de votre STAN. Les enregistrements et réouvertures seront plus lents pour les grandes bibliothèques, mais les échantillons suivront le projet d’un dossier ou d’une machine à l’autre.', reviewed: true },
        'zh-Hans': { t: '音频数据将写入你的宿主工程文件。对大型音色库来说，工程的保存与重新打开会变慢，但采样会随工程在不同文件夹和不同机器之间一同迁移。', reviewed: 'bt' }
    },
    'label.embedMsgNamed':   { en: { t: 'Embedding folder "{name}" will add ~{size} to your project state.' },
                               fr: { t: 'Intégrer le dossier « {name} » ajoutera environ {size} à l’état du projet.', reviewed: true },
        'zh-Hans': { t: '嵌入文件夹“{name}”将为工程状态增加约 {size}。', reviewed: 'bt' }
    },
    'label.embedMsgUnnamed': { en: { t: 'Embedding this folder will add ~{size} to your project state.' },
                               fr: { t: 'Intégrer ce dossier ajoutera environ {size} à l’état du projet.', reviewed: true },
        'zh-Hans': { t: '嵌入该文件夹将为工程状态增加约 {size}。', reviewed: 'bt' }
    },
    'label.cancelEmbed':     { en: { t: 'Cancel' },         fr: { t: 'Annuler',           reviewed: true },
        'zh-Hans': { t: '取消', reviewed: 'bt' }
    },
    'label.embedAndLoad':    { en: { t: 'Embed and load' }, fr: { t: 'Intégrer et charger', reviewed: true },
        'zh-Hans': { t: '嵌入并载入', reviewed: 'bt' }
    },

    // ── Per-cell merge dialog ─────────────────────────────────────────────
    // §6: v1.23.10 built `1 variant` / `${n} variants` with a ternary and then
    // interpolated it mid-sentence. Both faces now carry the count after a
    // colon instead, so neither inflects.
    'label.mergeTitle':        { en: { t: 'Cell already has samples' }, fr: { t: 'La case contient déjà des échantillons', reviewed: true },
        'zh-Hans': { t: '该格已有采样', reviewed: 'bt' }
    },
    'label.mergeMsgCapped':    { en: { t: '{note} layer {mark} is at the maximum · variants held: {n}. Replace the cell, or cancel.' },
                                 fr: { t: '{note} couche {mark} est au maximum · variantes présentes : {n}. Remplacez la case, ou annulez.', reviewed: true },
        'zh-Hans': { t: '{note} 力度层 {mark} 已达上限 · 现有变体：{n}。请替换该格，或取消。', reviewed: 'bt' }
    },
    'label.mergeMsgAdd':       { en: { t: '{note} layer {mark} · variants held: {n}. Add this sample as round-robin variant {next}, or replace the cell?' },
                                 fr: { t: '{note} couche {mark} · variantes présentes : {n}. Ajouter cet échantillon comme variante round-robin {next}, ou remplacer la case ?', reviewed: true },
        'zh-Hans': { t: '{note} 力度层 {mark} · 现有变体：{n}。把这个采样添加为循环轮替变体 {next}，还是替换该格？', reviewed: 'bt' }
    },
    'label.cancelMerge':       { en: { t: 'Cancel' },             fr: { t: 'Annuler',            reviewed: true },
        'zh-Hans': { t: '取消', reviewed: 'bt' }
    },
    'label.mergeReplaceCell':  { en: { t: 'Replace cell' },       fr: { t: 'Remplacer la case',  reviewed: true },
        'zh-Hans': { t: '替换该格', reviewed: 'bt' }
    },
    'label.mergeAddRr':        { en: { t: 'Add as round-robin' }, fr: { t: 'Ajouter en round-robin', reviewed: true },
        'zh-Hans': { t: '添加为循环轮替', reviewed: 'bt' }
    },

    // ── Technique rename dialog ───────────────────────────────────────────
    // SPLIT per §5: the paragraph wraps the live slot number.
    'label.renameTitle':  { en: { t: 'Rename technique' }, fr: { t: 'Renommer la technique', reviewed: true },
        'zh-Hans': { t: '重命名技法', reviewed: 'bt' }
    },
    'label.renameSlot':   { en: { t: 'Slot' },             fr: { t: 'Empl.',                 reviewed: true },
        'zh-Hans': { t: '插槽', reviewed: 'bt' }
    },
    'label.renameBody':   { en: { t: ': enter a new name. Names appear in the tab strip and Dorico expression maps.' },
                            fr: { t: ' : saisissez un nouveau nom. Il apparaît dans la barre d’onglets et les cartes d’expression Dorico.', reviewed: true },
        'zh-Hans': { t: '：输入一个新名称。名称会出现在标签栏和 Dorico 表情映射中。', reviewed: 'bt' }
    },
    'label.cancelRename': { en: { t: 'Cancel' }, fr: { t: 'Annuler',   reviewed: true },
        'zh-Hans': { t: '取消', reviewed: 'bt' }
    },
    'label.renameSave':   { en: { t: 'Save' },   fr: { t: 'Enregistrer', reviewed: true },
        'zh-Hans': { t: '保存', reviewed: 'bt' }
    },

    // ── About ─────────────────────────────────────────────────────────────
    // The two headings are the product name and the company name — exempt.
    'label.aboutTagline': { en: { t: 'Microtonal sample engine for Dorico microtonal playback.' },
                            fr: { t: 'Moteur d’échantillonnage microtonal pour la lecture microtonale de Dorico.', reviewed: true },
        'zh-Hans': { t: '用于 Dorico 微分音回放的微分音采样引擎。', reviewed: 'bt' }
    },
    'label.aboutBlurb':   { en: { t: 'Per-key, per-velocity-layer sample mapping with offline loop auto-detection, manual loop editing, and the Ouaricon tuning-system family. Built on JUCE 8.' },
                            fr: { t: 'Mappage par touche et par couche de vélocité, détection automatique des boucles, édition manuelle, et les systèmes d’accord Ouaricon. Bâti sur JUCE 8.', reviewed: true },
        'zh-Hans': { t: '按键、按力度层的采样映射，带离线循环自动检测、手动循环编辑，以及 Ouaricon 调音体系族。基于 JUCE 8 构建。', reviewed: 'bt' }
    },   // 2 lines, measured; the fuller draft was 3 and grew the About card 20.14px
    'label.madeBy':       { en: { t: 'Made by' }, fr: { t: 'Réalisé par', reviewed: true },
        'zh-Hans': { t: '制作', reviewed: 'bt' }
    },

    // ── Control strip ─────────────────────────────────────────────────────
    // The nine captions live in SLIDER_BINDINGS and are interpolated into an
    // innerHTML template, so nine LITERAL setLabel() call sites key them —
    // see labelControlStrip().
    //
    // THE TIGHTEST BOX ON THE PAGE, AND MEASURED RATHER THAN GUESSED. Each
    // .ouaricon-knob is `flex: 1 1 0; min-width: 56px` in a 900px strip that
    // also carries a 182px non-shrinking Dynamics control, so the caption gets
    // 58.39px and there is no slack to widen it into. English's longest,
    // "Out Gain", measures 55.38px; the wrap threshold sits between that and
    // 65.83. Three French drafts crossed it — Fondu-Vél, Ampl. dyn. and Gain
    // sortie each wrapped to TWO lines, growing #control-strip 113px -> 127px
    // and pushing the flex:1 #tab-bodies down by exactly 14px in every state.
    // They were re-drafted to Vél-XF (39.97), Ét. dyn. (48.34) and Sortie
    // (41.22), each measured IN this element so letter-spacing and the real
    // font are in play. Maintien is the tightest survivor at 55.69px.
    'label.knobAttack':   { en: { t: 'Attack' },   fr: { t: 'Attaque',  reviewed: true },
        'zh-Hans': { t: '起音', reviewed: 'bt' }
    },
    'label.knobDecay':    { en: { t: 'Decay' },    fr: { t: 'Déclin',    reviewed: true },
        'zh-Hans': { t: '衰减', reviewed: 'bt' }
    },
    'label.knobSustain':  { en: { t: 'Sustain' },  fr: { t: 'Maintien', reviewed: true },
        'zh-Hans': { t: '延音', reviewed: 'bt' }
    },
    'label.knobRelease':  { en: { t: 'Release' },  fr: { t: 'Relâch.',  reviewed: true },
        'zh-Hans': { t: '释音', reviewed: 'bt' }
    },
    'label.knobPoly':     { en: { t: 'Poly' },     fr: { t: 'Polyph.',  reviewed: true },
        'zh-Hans': { t: '复音数', reviewed: 'bt' }
    },
    'label.knobVelXf':    { en: { t: 'Vel-XF' },   fr: { t: 'Vél-XF',   reviewed: true },
        'zh-Hans': { t: '力度交叉', reviewed: 'bt' }
    },
    'label.knobExpr':     { en: { t: 'Expr' },     fr: { t: 'Expr.',    reviewed: true, sameAsEn: true },
        'zh-Hans': { t: '表情', reviewed: 'bt' }
    },
    'label.knobDynRng':   { en: { t: 'Dyn Rng' },  fr: { t: 'Pl. dyn.', reviewed: true },
        'zh-Hans': { t: '动态范围', reviewed: 'bt' }
    },
    'label.knobOutGain':  { en: { t: 'Out Gain' }, fr: { t: 'Sortie',   reviewed: true },
        'zh-Hans': { t: '输出增益', reviewed: 'bt' }
    },
    'label.dynamics':     { en: { t: 'Dynamics' }, fr: { t: 'Dynamique', reviewed: true },
        'zh-Hans': { t: '动态', reviewed: 'bt' }
    },

    // ── Tuning panel (js/tuning-panel.js) ─────────────────────────────────
    // Plugin-owned copy, in scope, keyed by hand. The twelve note names, the
    // interval-quality abbreviations and the generated scale names are NOT
    // keyed — see the note above I18N_EXEMPT.
    'label.vizCircle':      { en: { t: 'Circle' },     fr: { t: 'Cercle',   reviewed: true },
        'zh-Hans': { t: '圆周', reviewed: 'bt' }
    },
    'label.vizPolar':       { en: { t: 'Polar' },      fr: { t: 'Polaire',  reviewed: true },
        'zh-Hans': { t: '极坐标', reviewed: 'bt' }
    },
    'label.vizMatrix':      { en: { t: 'Matrix' },     fr: { t: 'Matrice',  reviewed: true },
        'zh-Hans': { t: '矩阵', reviewed: 'bt' }
    },
    'label.vizTrueKeys':    { en: { t: 'True Keys' },  fr: { t: 'Touches',  reviewed: true },
        'zh-Hans': { t: '真实键位', reviewed: 'bt' }
    },
    'label.vizRotation':    { en: { t: 'Rotation' },   fr: { t: 'Rotation', reviewed: true, sameAsEn: true },
        'zh-Hans': { t: '旋转', reviewed: 'bt' }
    },
    'label.scaleIntervals': { en: { t: 'Scale Intervals' }, fr: { t: 'Intervalles de la gamme', reviewed: true },
        'zh-Hans': { t: '音阶音程', reviewed: 'bt' }
    },
    'label.tkHint':         { en: { t: 'Hold 2+ notes to see intervals' }, fr: { t: 'Tenir 2 notes ou plus pour voir les intervalles', reviewed: true },
        'zh-Hans': { t: '按住 2 个以上音符可查看音程', reviewed: 'bt' }
    },
    'label.totalSpan':      { en: { t: 'Total span' }, fr: { t: 'Étendue',        reviewed: true },
        'zh-Hans': { t: '总跨度', reviewed: 'bt' }
    },
    'label.rotationMode':   { en: { t: 'Mode' },       fr: { t: 'Mode', reviewed: true, sameAsEn: true },
        'zh-Hans': { t: '模式', reviewed: 'bt' }
    },
    'label.intervalsCount': { en: { t: 'Intervals · notes: {n}' },
                              fr: { t: 'Interv. · notes : {n}', reviewed: true },
        'zh-Hans': { t: '音程 · 音符：{n}', reviewed: 'bt' }
    },   // 114.45px in a
                              // 142px column, measured. The fuller 'Intervalles · notes : {n}'
                              // is 2 lines and pushes the whole interval list down 14px; the
                              // one-line alternative 'Intervalles · {n} notes' fits at 138.44
                              // but inflects wrongly at n=1, so per contract §6 the count stays
                              // after the colon beside an invariant noun instead.
    'label.tonic':          { en: { t: 'Tonic' },      fr: { t: 'Tonique',  reviewed: true },
        'zh-Hans': { t: '主音', reviewed: 'bt' }
    },
    'label.tuningLibrary':  { en: { t: 'Tuning Library' }, fr: { t: 'Bibliothèque de gammes', reviewed: true },
        'zh-Hans': { t: '调音库', reviewed: 'bt' }
    },
    'label.catAll':         { en: { t: 'All Categories' },  fr: { t: 'Toutes catégories', reviewed: true },
        'zh-Hans': { t: '全部类别', reviewed: 'bt' }
    },
    'label.catHistorical':  { en: { t: 'Historical' },      fr: { t: 'Historiques',       reviewed: true },
        'zh-Hans': { t: '历史音律', reviewed: 'bt' }
    },
    'label.catJust':        { en: { t: 'Just Intonation' }, fr: { t: 'Intonation juste',  reviewed: true },
        'zh-Hans': { t: '纯律', reviewed: 'bt' }
    },
    'label.catEdo':         { en: { t: 'Equal Divisions' }, fr: { t: 'Divisions égales',  reviewed: true },
        'zh-Hans': { t: '等分', reviewed: 'bt' }
    },
    'label.catNonOctave':   { en: { t: 'Non-Octave' },      fr: { t: 'Non octaviantes',   reviewed: true },
        'zh-Hans': { t: '非八度', reviewed: 'bt' }
    },
    'label.catWorld':       { en: { t: 'World' },           fr: { t: 'Du monde',          reviewed: true },
        'zh-Hans': { t: '世界音律', reviewed: 'bt' }
    },
    'label.noteCount':      { en: { t: 'notes: {n}' },      fr: { t: 'notes : {n}',       reviewed: true },
        'zh-Hans': { t: '音符：{n}', reviewed: 'bt' }
    },
    // A4 stays A4: it is letter pitch notation, which the C++ TuningEngine and
    // the .scl/.kbm formats also speak. Only REF is a word.
    'label.a4Ref':          { en: { t: 'A4 REF' },  fr: { t: 'RÉF. A4',    reviewed: true },
        'zh-Hans': { t: 'A4 基准', reviewed: 'bt' }
    },
    'label.stretch':        { en: { t: 'Stretch' }, fr: { t: 'Étirement', reviewed: true },
        'zh-Hans': { t: '延展', reviewed: 'bt' }
    },
    'label.loadScl':        { en: { t: 'Load .SCL' },   fr: { t: 'Ouvrir .SCL',   reviewed: true },
        'zh-Hans': { t: '载入 .scl', reviewed: 'bt' }
    },
    'label.loadKbm':        { en: { t: 'Load .KBM' },   fr: { t: 'Ouvrir .KBM',   reviewed: true },
        'zh-Hans': { t: '载入 .kbm', reviewed: 'bt' }
    },
    'label.saveScl':        { en: { t: 'Save .SCL' },   fr: { t: 'Enreg. .SCL',   reviewed: true },
        'zh-Hans': { t: '保存 .scl', reviewed: 'bt' }
    },
    'label.saveKbm':        { en: { t: 'Save .KBM' },   fr: { t: 'Enreg. .KBM',   reviewed: true },
        'zh-Hans': { t: '保存 .kbm', reviewed: 'bt' }
    },
    'label.exportHtml':     { en: { t: 'Export HTML' }, fr: { t: 'Exporter HTML', reviewed: true },
        'zh-Hans': { t: '导出 HTML', reviewed: 'bt' }
    },
    'label.generateScale':  { en: { t: 'Generate Scale' },      fr: { t: 'Générer une gamme', reviewed: true },
        'zh-Hans': { t: '生成音阶', reviewed: 'bt' }
    },
    'label.genEdo':         { en: { t: 'EDO (Equal Division)' }, fr: { t: 'EDO (division égale)', reviewed: true },
        'zh-Hans': { t: '等分八度 (EDO)', reviewed: 'bt' }
    },
    'label.genHarmonic':    { en: { t: 'Harmonic Series' },      fr: { t: 'Série harmonique',     reviewed: true },
        'zh-Hans': { t: '泛音列', reviewed: 'bt' }
    },
    'label.genRank2':       { en: { t: 'Rank-2 Temperament' },   fr: { t: 'Tempérament de rang 2', reviewed: true },
        'zh-Hans': { t: '二阶音律', reviewed: 'bt' }
    },
    // Two Period (c) labels: one in the EDO row, one in the Rank-2 row. Each
    // <label> is its own element and so needs its own key.
    'label.genDivisions':     { en: { t: 'Divisions' },      fr: { t: 'Divisions', reviewed: true, sameAsEn: true },
        'zh-Hans': { t: '等分数', reviewed: 'bt',
                     termNote: 'the glossary root for `divisions` is the GENERIC 分割 (cutting a thing apart), and this field is not that. It is the COUNT of equal divisions of the period, and it sits two cells from label.catEdo, whose English "Equal Divisions" takes the glossary root 等分. Shipping 分割 here would put two renderings of one concept in one generator panel — the collision Task 2 hit on Dither/Jitter, arriving through a root that renders the OTHER sense. 等分数 is 等分 plus the count morpheme, so the two cells now read as one vocabulary' }
    },
    'label.genPeriod':        { en: { t: 'Period (c)' },     fr: { t: 'Période (c)', reviewed: true },
        'zh-Hans': { t: '周期 (C)', reviewed: 'bt' }
    },
    'label.genStartHarmonic': { en: { t: 'Start Harmonic' }, fr: { t: 'Harmonique de départ', reviewed: true },
        'zh-Hans': { t: '起始泛音', reviewed: 'bt' }
    },
    'label.genEndHarmonic':   { en: { t: 'End Harmonic' },   fr: { t: 'Harm. de fin',         reviewed: true },
        'zh-Hans': { t: '终止泛音', reviewed: 'bt' }
    },
    'label.genGenerator':     { en: { t: 'Generator (c)' },  fr: { t: 'Génér. (c)',           reviewed: true },
        'zh-Hans': { t: '生成元 (C)', reviewed: 'bt' }
    },
    'label.genR2Period':      { en: { t: 'Period (c)' },     fr: { t: 'Période (c)',          reviewed: true },
        'zh-Hans': { t: '周期 (C)', reviewed: 'bt' }
    },
    'label.genNotes':         { en: { t: 'Notes' },          fr: { t: 'Notes', reviewed: true, sameAsEn: true },
        'zh-Hans': { t: '音符', reviewed: 'bt' }
    },
    'label.generate':         { en: { t: 'Generate' },       fr: { t: 'Générer', reviewed: true },
        'zh-Hans': { t: '生成', reviewed: 'bt' }
    },
    'label.tuningPanelUnavailable': { en: { t: 'Tuning panel unavailable.' },
                                      fr: { t: 'Panneau d’accord indisponible.', reviewed: true },
        'zh-Hans': { t: '调音面板不可用。', reviewed: 'bt' }
    },

    // ── ACCESSIBLE NAMES declared in markup or by a literal dataset write ──
    //
    // Nine were already aria-labels at v1.23.10. The rest are the FIVE markup
    // native title= attributes and THREE of the JS-written ones, moved here
    // per contract §4 with their own v1.23.10 wording, VERBATIM. No new prose
    // is invented: Stage M authors hover-help, this rule does not.
    'aria.savePreset':       { en: { t: 'Save plugin state to .omspreset' },   fr: { t: 'Enregistrer l’état du plugin dans un .omspreset', reviewed: true },
        'zh-Hans': { t: '将插件状态保存为 .omspreset', reviewed: 'bt' }
    },
    'aria.loadPreset':       { en: { t: 'Load plugin state from .omspreset' }, fr: { t: 'Charger l’état du plugin depuis un .omspreset',  reviewed: true },
        'zh-Hans': { t: '从 .omspreset 载入插件状态', reviewed: 'bt' }
    },
    'aria.settings':         { en: { t: 'Settings' },           fr: { t: 'Réglages',            reviewed: true },
        'zh-Hans': { t: '设置', reviewed: 'bt' }
    },
    'aria.langSelect':       { en: { t: 'Interface language' }, fr: { t: 'Langue de l’interface', reviewed: true },
        'zh-Hans': { t: '界面语言', reviewed: 'bt' }
    },
    'aria.helpToggle': { en: { t: 'Toggle hover help' }, fr: { t: 'Activer ou désactiver les infobulles', reviewed: true },
        'zh-Hans': { t: '开关悬停帮助', reviewed: 'bt' }
    },
    'aria.techniquePreset':  { en: { t: 'Rename all technique slots to match a Dorico instrument family (slot order matches the keyswitch order in the O-MicrotonalSampler expression maps)' },
                               fr: { t: 'Renommer tous les emplacements de technique selon une famille d’instruments Dorico (l’ordre des emplacements suit celui des commutations par touche dans les cartes d’expression O-MicrotonalSampler)', reviewed: true },
        'zh-Hans': { t: '把所有技法插槽重命名为某个 Dorico 乐器族（插槽顺序与 O-MicrotonalSampler 表情映射中的键位切换顺序一致）', reviewed: 'bt' }
    },
    'aria.playingTechniques': { en: { t: 'Playing techniques' },     fr: { t: 'Techniques de jeu',          reviewed: true },
        'zh-Hans': { t: '演奏技法', reviewed: 'bt' }
    },
    'aria.addTechnique':      { en: { t: 'Add technique slot' },     fr: { t: 'Ajouter un emplacement de technique', reviewed: true },
        'zh-Hans': { t: '添加技法插槽', reviewed: 'bt' }
    },
    'aria.removeTechnique':   { en: { t: 'Remove last technique slot' }, fr: { t: 'Retirer le dernier emplacement de technique', reviewed: true },
        'zh-Hans': { t: '移除最后一个技法插槽', reviewed: 'bt' }
    },
    'aria.trimTech':          { en: { t: 'Technique master trim (dB)' }, fr: { t: 'Ajustement général de la technique (dB)', reviewed: true },
        'zh-Hans': { t: '技法总微调（dB）', reviewed: 'bt' }
    },
    'aria.trimLayer0':        { en: { t: 'Layer p trim (dB)' },  fr: { t: 'Ajustement de la couche p (dB)',  reviewed: true },
        'zh-Hans': { t: 'p 层微调（dB）', reviewed: 'bt' }
    },
    'aria.trimLayer1':        { en: { t: 'Layer mp trim (dB)' }, fr: { t: 'Ajustement de la couche mp (dB)', reviewed: true },
        'zh-Hans': { t: 'mp 层微调（dB）', reviewed: 'bt' }
    },
    'aria.trimLayer2':        { en: { t: 'Layer mf trim (dB)' }, fr: { t: 'Ajustement de la couche mf (dB)', reviewed: true },
        'zh-Hans': { t: 'mf 层微调（dB）', reviewed: 'bt' }
    },
    'aria.trimLayer3':        { en: { t: 'Layer f trim (dB)' },  fr: { t: 'Ajustement de la couche f (dB)',  reviewed: true },
        'zh-Hans': { t: 'f 层微调（dB）', reviewed: 'bt' }
    },
    'aria.closeLoopEditor':   { en: { t: 'Close loop editor' },  fr: { t: 'Fermer l’éditeur de boucle', reviewed: true },
        'zh-Hans': { t: '关闭循环编辑器', reviewed: 'bt' }
    },
    'aria.floLayer':          { en: { t: 'Target velocity layer' }, fr: { t: 'Couche de vélocité cible',   reviewed: true },
        'zh-Hans': { t: '目标力度层', reviewed: 'bt' }
    },
    'aria.floTechnique':      { en: { t: 'Target technique slot' }, fr: { t: 'Emplacement de technique cible', reviewed: true },
        'zh-Hans': { t: '目标技法插槽', reviewed: 'bt' }
    },
    'aria.renameInput':       { en: { t: 'New technique name' },    fr: { t: 'Nouveau nom de technique',   reviewed: true },
        'zh-Hans': { t: '新的技法名称', reviewed: 'bt' }
    },
    'aria.dynamicsMode':      { en: { t: 'Dynamics Mode — how MIDI CC 11 shapes dynamics. Velocity: note-on velocity picks the layer, CC 11 is a post-mix volume trim (v1.20 behaviour). CC Crossfade: CC 11 morphs across all velocity layers mid-note (timbre + loudness, like pro sustain patches).' },
                                fr: { t: 'Mode de dynamique — comment le CC MIDI 11 façonne la dynamique. Velocity : la vélocité de la note choisit la couche, le CC 11 sert d’ajustement de volume après mixage (comportement v1.20). CC Crossfade : le CC 11 fond toutes les couches de vélocité au cours de la note (timbre + niveau, comme les patches professionnels de notes tenues).', reviewed: true,
                                  termNote: '« après mixage » is the mixing PROCESS the layers are summed by — the post-mix trim of the English — not the Mix control the forbidden entry targets. There is no Mix control on this page' },
        'zh-Hans': { t: '动态模式——MIDI CC 11 如何塑造动态。Velocity：音符触发力度挑选力度层，CC 11 是混合之后的音量微调（v1.20 的行为）。CC Crossfade：CC 11 在音符持续期间在所有力度层之间渐变（音色加响度，与专业长音音色一样）。', reviewed: 'bt' }
    },
    'aria.dynamicsModeShort': { en: { t: 'Dynamics Mode' }, fr: { t: 'Mode de dynamique', reviewed: true },
        'zh-Hans': { t: '动态模式', reviewed: 'bt' }
    },
    'aria.knobExpr':          { en: { t: 'Expression (MIDI CC 11) — dynamics control, independent of velocity layer' },
                                fr: { t: 'Expression (CC MIDI 11) — contrôle de la dynamique, indépendant de la couche de vélocité', reviewed: true },
        'zh-Hans': { t: '表情（MIDI CC 11）——独立于力度层的动态控制', reviewed: 'bt' }
    },
    'aria.knobDynRng':        { en: { t: 'Dynamic Range (CC Crossfade only) — dB span between pp and ff. 0 dB = flat; higher = louder ff / quieter pp. Fixes "forte too soft, piano too loud" in Dorico.' },
                                fr: { t: 'Plage dynamique (CC Crossfade uniquement) — différence en dB entre pp et ff. 0 dB = plat ; plus haut = ff plus fort / pp plus doux. Corrige le « forte trop faible, piano trop fort » dans Dorico.', reviewed: true },
        'zh-Hans': { t: '动态范围（仅 CC Crossfade）——pp 与 ff 之间的 dB 差值。0 dB = 平坦；数值越高，ff 越响、pp 越轻。修正 Dorico 中“强奏太弱、弱奏太响”的问题。', reviewed: 'bt' }
    },
    'aria.loopResetOneShot':  { en: { t: 'Sample is one-shot — no loop region detected.' },
                                fr: { t: 'Échantillon one-shot — aucune région de boucle détectée.', reviewed: true },
        'zh-Hans': { t: '该采样为单次采样——未检测到循环区间。', reviewed: 'bt' }
    },
});

// ============================================================================
// I18N_EXEMPT — reasoned exclusions, never silence
//
// An entry is [text, reason] or [text, reason, scope]. The scope is a
// comma-separated list of `tag`, `.class` or `#id` matched against the node's
// own parent and its ancestors, and it is REQUIRED wherever the same string is
// also KEYED on this page — the one state in which the gate cannot tell a
// deliberate skip from a label somebody forgot.
//
// ── LETTER PITCH NOTATION AND FILENAME TOKENS, THE TWO STANDING SETS ───────
//
// The tuning panel's twelve note names (C … B), its interval-quality
// abbreviations (m2 … P8, TT) and the generated scale names (19-EDO, Harmonics
// 8-16, Rank-2 (696.6c, 12 notes)) are NOT localized. French solfège would be
// Do/Ré/Mi and 2m/2M/…/8J, and the C++ TuningEngine, the .scl and .kbm formats
// and the exported HTML all speak the letter system. Translating the page alone
// desyncs it from the files it reads and writes; translating both is a
// data-format change, not a localization. Same verdict as O-Bells v4.2.0 and
// O-IntonationPad v2.9.0 over the same panel. Most of them classify as READOUT
// and need no entry; the ones that survive the readout filter are listed below.
//
// The filename tokens are the same argument at the other end: rr / take / tk /
// _v1 / _ff / _pizz / _harm are literals Source/FilenameParser.cpp matches
// against a filename on disk. A French user still types _pizz.
// ============================================================================
export const I18N_EXEMPT = [

    // ── product and company ───────────────────────────────────────────────
    ['O-MicrotonalSampler',
     'the product name — the header, the About card and the plugin bundle all say it, and a product name is never translated'],
    ['Ouaricon',
     'the company name — never translated'],

    // ── D-01 arm 1: byte-identical AudioParameterChoice option strings ────
    // dynamics_mode is StringArray { "Velocity", "CC Crossfade" }
    // (PluginProcessor.cpp:209). The page and the host automation lane must
    // agree, so the segmented toggle keeps the host's words.
    ['Velocity',
     'a dynamics_mode AudioParameterChoice option VERBATIM (PluginProcessor.cpp:209) — D-01 arm 1; the host automation lane shows this exact word'],
    ['CC Crossfade',
     'the other dynamics_mode option (PluginProcessor.cpp:209), spelled with a non-breaking space in the markup so it cannot wrap mid-name — D-01 arm 1',
     '.seg-toggle'],

    // ── D-01 arm 3: readout nodes ─────────────────────────────────────────
    ['ord',
     'the #trim-active-tech chip and the technique tab strip both DISPLAY a technique name the user can rename; "ord" is only the seeded default, so the node is a readout and never a [data-i18n] element — D-01 arm 3',
     '#trim-active-tech'],
    ['12-TET Standard',
     'the tuning name the C++ TuningEngine reports through getTuningName(); it is written into .scl files and the exported HTML, so it is data, not copy — D-02',
     '#scale-name-display'],

    // ── musical notation ──────────────────────────────────────────────────
    ['mp',
     'an Italian dynamic marking, the notation every language uses. Its three siblings p, mf and f classify as READOUT and need no entry'],
    ['mf',
     'an Italian dynamic marking, as above'],
    ['TT',
     'the tritone’s interval-quality abbreviation in the True Keys view, beside letter pitch names the C++ engine and the .scl/.kbm formats also use — see the note above. The other eleven (m2, M2, m3, M3, P4, P5, m6, M6, m7, M7, P8) classify as READOUT and need no entry'],

    // ── filename tokens the C++ parser matches literally ──────────────────
    ['rr',   'a round-robin filename token Source/FilenameParser.cpp matches on disk — a French user still types it'],
    ['take', 'a round-robin filename token, as above'],
    ['tk',   'a round-robin filename token, as above'],
    ['_ff',  'a velocity-layer filename token, as above'],
    ['_pizz','a technique filename token, as above'],
    ['_harm','a technique filename token, as above'],

    // ── owned by a shared module under modules/ ────────────────────────────
    // Roughly twenty drag-drop progress and failure toasts live in
    // modules/core/webview-drop-streaming/js/webview-drop-streaming.js, which
    // CMakeLists.txt embeds from ${CMAKE_SOURCE_DIR}/modules/ BY REFERENCE.
    // Editing it here edits every plugin that embeds it, and /module-upgrade
    // would revert a local change. They are pushed through showToast() as
    // finished strings, which is why showToast() still takes text rather than a
    // key. THREE of them are also emitted from PluginEditor.cpp for the
    // non-WKWebView drop path; localizing only the C++ half would make the same
    // message appear in French or English depending on which code path fired,
    // so those three stay English too. Named here rather than left to be
    // rediscovered.
    ['Drop a single file on a cell, or a folder on the top zone.',
     'owned by the shared modules/core/webview-drop-streaming module, and emitted verbatim from PluginEditor.cpp for the non-WKWebView drop path'],
    ['Drop a .wav/.aif on a cell',
     'owned by modules/core/webview-drop-streaming, and emitted verbatim from PluginEditor.cpp'],
    ['Drop a folder, not a file',
     'owned by modules/core/webview-drop-streaming, and emitted verbatim from PluginEditor.cpp'],
    ['File not found — drop from Finder',
     'emitted from PluginEditor.cpp on the non-WKWebView drop path, alongside the three module-owned strings above'],

    // ── Endonyms (v1.27.0) ─────────────────────────────────────────────────
    // A language name is never translated: a French speaker looks for
    // "Français" and a Chinese reader looks for 简体中文, whatever language the
    // rest of the page is in. This is also what keeps #lang-select's own box
    // out of the geometry diff — the three option strings are byte-identical
    // in all three languages, so the control's intrinsic width cannot move.
    ['简体中文',
     'endonym — a language name is never translated. index.html writes it as the numeric references &#31616;&#20307;&#20013;&#25991; so the four characters are the only Han in the markup and the file stays pure ASCII on disk, but the PARSER decodes them before assertion 10 sweeps for uncovered text, so this exemption has to carry the DECODED form'],
];

// ============================================================================
// TIP_BINDINGS — [selector, key] or [selector, key, wrapper]
//
// applyI18n() does `document.querySelector(selector)`, then `closest(wrapper)`
// where a wrapper is given, and writes data-tip-title + data-tip onto whatever
// that lands on. setupTooltips() in js/sampler-app.js then walks UP from the
// pointer's target with closest('[data-tip]'), so a tip is held open by the
// whole subtree of its anchor.
//
// T17 SAYS "BIND TO THE IDS THE UI ALREADY USES." That was false on five M1
// plugins out of five, for a different reason each time, and it is false here
// too — in BOTH halves independently:
//
//   - THE SELECTOR HALF. The nine control-strip knobs carry no id of their own.
//     `#ctrl-attack` is the 1x1px opacity-0 <input type="range"> INSIDE the
//     knob, which is `pointer-events: none` (sampler-shell.css) and therefore
//     cannot be hovered at all — a tip bound to it would be a tip nobody can
//     open, and it would pass every static check. The addressable node is the
//     cell itself, `[data-knob-id="ctrl-attack"]`, which renderControlStrip()
//     writes. The dynamics toggle is the same shape: `.dynamics-mode-control`.
//   - THE WRAPPER HALF. Six anchors ARE ids and still need the walk, because
//     the id'd node is a checkbox or a number field a few px across sitting
//     inside the label that names it. `.ks-range-label` MATCHES TWICE (low and
//     high) and `.trigger-toggle-label` matches twice (CC and PC) — closest()
//     from each input reaches its own, which a bare querySelector on the class
//     would only do by luck for one of the pair (the O-Tremolo trap).
//
// THE CHROME BINDS BARE. #gear-btn and #lang-select share `.settings-cluster`,
// so any wrapper walk would make hovering the selector resolve to the gear's
// tip — O-Comp measured exactly that. Both are bound to themselves.
//
// TWO ROWS SHARE ONE KEY, and that is not the failure mode. `tip.techniqueCount`
// is bound to BOTH `#technique-add` and `#technique-remove`, because one
// parameter is what those two buttons move and neither is more the control than
// the other. The thing that silently breaks is two bindings on the SAME NODE —
// the second setAttribute overwrites the first while check-i18n cheerfully
// reports two bound tips — and tests/ui_tip_render_check.js asserts every
// binding resolves to a DISTINCT node by identity for that reason.
//
// NOT BOUND, deliberately: the preset bar (Save/Load), the tab strip, the drop
// zone and the six dialogs. Those got accessible names from their deleted
// native title= attributes in v1.24.0 and are self-describing; tips there are
// polish, not this stage's scope.
// ============================================================================
export const TIP_BINDINGS = [
    // ── the nine control-strip knobs (the cell, never the hidden input) ────
    ['[data-knob-id="ctrl-attack"]',             'tip.attack'],
    ['[data-knob-id="ctrl-decay"]',              'tip.decay'],
    ['[data-knob-id="ctrl-sustain"]',            'tip.sustain'],
    ['[data-knob-id="ctrl-release"]',            'tip.release'],
    ['[data-knob-id="ctrl-polyphony"]',          'tip.polyphony'],
    ['[data-knob-id="ctrl-velocity-crossfade"]', 'tip.velocityCrossfade'],
    ['[data-knob-id="ctrl-expression"]',         'tip.expression'],
    ['[data-knob-id="ctrl-dynamic-range"]',      'tip.dynamicRange'],
    ['[data-knob-id="ctrl-output-gain"]',        'tip.outputGain'],

    // ── the dynamics segmented toggle ─────────────────────────────────────
    ['.dynamics-mode-control',                   'tip.dynamicsMode'],

    // ── the technique bar ─────────────────────────────────────────────────
    ['#technique-tabs',                          'tip.techniqueSelect'],
    ['#technique-add',                           'tip.techniqueCount'],
    ['#technique-remove',                        'tip.techniqueCount'],
    ['#technique-ks-enabled',                    'tip.ksEnabled',   '.ks-toggle-label'],
    ['#technique-ks-low',                        'tip.ksLowNote',   '.ks-range-label'],
    ['#technique-ks-high',                       'tip.ksHighNote',  '.ks-range-label'],

    // ── the CC + PC trigger panel ─────────────────────────────────────────
    ['#cc-trigger-enabled',                      'tip.ccSelectEnabled', '.trigger-toggle-label'],
    ['#cc-trigger-number',                       'tip.ccNumber',        '.trigger-cc-number-label'],
    ['#pc-trigger-enabled',                      'tip.pcEnabled',       '.trigger-toggle-label'],

    // ── chrome, BARE (see above) ──────────────────────────────────────────
    ['#gear-btn',                                'tip.gear'],
    ['#lang-select',                             'tip.langSelect'],
    ['#tips-toggle',                             'tip.tipsToggle'],
];

// The canon block imports this by name and calls it for every TIP_BINDINGS
// entry. TIP_BINDINGS is empty here, so nothing calls it today — but the canon
// is ONE shape across all 43 plugins and is byte-compared, so the function it
// imports is not trimmed per plugin.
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

    const sub = (v) => vars
        ? String(v).replace(/\{(\w+)\}/g, (m, n) => (n in vars ? resolve(vars[n]) : m))
        : String(v);

    return { t: sub(s.t), b: sub(s.b) };
}
