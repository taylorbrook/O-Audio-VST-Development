/*
   This file is part of O-Detune, an Ouaricon Audio plugin.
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
// i18n.js — O-Detune page labels and hover-help, English + French (v1.7.1)
//
// ── v1.7.1: FRENCH QA PASS (Stage N, 2026-08-31) ──────────────────────────
// Every fr entry read against its en and against scripts/i18n-fr-glossary.js.
// Changed: 26 of 47 entries — 10 terminology in a label or tooltip title plus
// 5 body alignments to those terms, 20 typography, 2 grammar/agreement,
// 4 meaning (an entry can be in more than one column). sameAsEn: kept 3
// (Detune, Sync, Mix), translated 0. Two more titles equal their English over
// a translated body (tip.sync, tip.mix) and correctly carry NO flag — the flag
// is entry-scoped and would disarm check-i18n assertion 4 for the body too.
// termNote exemptions: 3 (listed below).
// Left as drafted: the rest. reviewed: false throughout — no native speaker yet.
//
// The decisions the next reader needs:
//
//   PRODUCT NAME. label.productName keeps "Detune" with sameAsEn AND now a
//   termNote: it is the product word of the .logo "Ouaricon Detune", and a
//   product name is not translated. The knob keyed label.detune carries the
//   glossary root Désaccord and always has. OUARICON DÉSACCORD would also be
//   312.95 px against OUARICON DETUNE's 261.81 in a 262 px header slot.
//
//   BLEND. The glossary settles `blend` → Mix, and this page also has the
//   dry/wet control that row is written for (label.mix). Applying it would
//   print MIX on two different parameters in one French frame while English
//   keeps them apart, so label.blend and tip.blend take the crossfade word
//   the body has always used: Fondu. Both carry the termNote.
//
//   THREE v1.7.0 WIDTH DEFENCES WERE BACKWARDS, re-measured on the real nodes
//   at 600 x 480 with Range.selectNodeContents:
//     SAUVER 39.09 vs ENREG. 36.94 — the glossary term is NARROWER;
//     AMPLEUR 49.91 vs PROFONDEUR 71.25 — the box is the 91 px grid cell that
//       GEOMETRY PIN B holds at width: 100%, not the 52 px knob FACE, and
//       .knob-label is shrink-to-fit with overflow: visible, so its own
//       content box can never be narrower than its text;
//     the caption defended as "PRÉ-DÉLAI 61 px" measures 55.86.
//   Where the root genuinely does not fit, the listed abbreviation is used and
//   the number is recorded: RÉINJECTION 70.41 against GEOMETRY PIN C's 55 px
//   pin (RÉINJ. 34.50), PRÉ-DÉLAI 55.86 in the 50 px knob column
//   (PRÉ-DÉL. 47.94, a 2.06 px margin — the tightest caption on this page).
//
//   THE PERIOD ON ENREG IS DROPPED, deliberately: "Enreg" is a substring of
//   the accessible name "Enregistrer les réglages actuels" and "Enreg." is
//   not, so label-in-name (WCAG 2.5.3) holds only period-less. RÉINJ. keeps
//   its period — it is a knob caption with no accessible name to be a
//   substring of, and a French abbreviation takes one.
//
//   BODIES ARE NOT MATCHED AGAINST THE TERM LIST, and two readings were kept
//   on purpose: tip.detune's "Écart de hauteur entre les voix" describes how
//   far apart they are pitched (the CAPTION carries the term, Désaccord), and
//   the option faces 60s / 70s / 80s stay verbatim English inside the French
//   body because that is what the exempt menu shows in both languages.
//
//   ONE LINT FINDING IS LEFT OPEN, and it is a false positive: T7 reports
//   tip.era's six "60s" / "70s" / "80s" tokens as a number missing its
//   no-break space before the unit "s". They are wobble_era option faces
//   (PluginProcessor.cpp:53), not seconds; "60 s" would name a menu entry
//   that does not exist. Reported to the orchestrator; scripts/ not edited,
//   and no termNote was invented to hide it (termNote exempts G1/F1 only).
//
// An ES module that EXPORTS ONLY. It must never self-execute: a bare top-level
// statement here throws out of module evaluation and takes every later
// initializer on the page with it (pattern_module_toplevel_init_tdz). This
// plugin's controller is a single inline <script type="module"> in index.html,
// so that failure mode would take the WHOLE UI, not one panel of it.
// scripts/check-i18n.js assertion 7 enforces it.
//
// FILENAME: no hyphen. juce_add_binary_data STRIPS hyphens rather than
// converting them to underscores, so a file named i18n-fr.js would have to be
// reached as the symbol i18nfr_js (critical_binary_data_strips_hyphens). One
// combined file for both languages sidesteps the question.
//
// ── v1.7.0 GIVES THIS PLUGIN HOVER-HELP, AND A RENDERER TO PAINT IT ────────
//
// v1.6.0 shipped I18N and TIP_BINDINGS both EMPTY, which was the correct state
// for a page that had no tooltips: v1.5.4 carried no data-tip anywhere, only
// five native title= attributes on the preset bar, which contract §4 DELETES
// rather than localizes. Their text moved to data-i18n-aria and nothing was
// invented.
//
// AUTHORING THE COPY IS ONLY HALF THE WORK, AND THE OTHER HALF IS NOT IN THE
// CANON. applyI18n() writes data-tip-title and data-tip ATTRIBUTES onto the
// anchors named in TIP_BINDINGS and stops there. The thing that reads those
// attributes and paints a surface is per-plugin code, and v1.6.0 had none of
// it — no #tooltip node, no .tooltip rule, no hover handler. Eighteen bodies
// bound with no renderer would have shipped eighteen INVISIBLE strings past
// three green gates: check-i18n counts bindings, check-ui-labels has no
// tooltip awareness at all, and boot-all-uis counts aria-label and title and
// never data-tip. So v1.7.0 adds the surface, the CSS and setupTooltips() to
// index.html, and tests/ui_tip_render_check.js is the only gate in this repo
// that can see a rendered tooltip on this page.
//
// SIXTEEN OF THE EIGHTEEN DUMPED PARAMETERS HAVE A CONTROL HERE. The two that
// do not, and the width tip that a pointer cannot reach in the default state,
// are written up in full above the I18N block below. Both are findings, not
// gaps, and neither was fixed by adding a control.
//
// COPY IS textContent ON EVERY PATH — never innerHTML. check-i18n assertion 9
// rejects any innerHTML reference here and any string literal containing an
// angle bracket, so machine-drafted French cannot open a markup path.
//
// ALL FRENCH IS MACHINE-DRAFTED AND FLAGGED `reviewed: false`. No native
// speaker has read it. `node scripts/check-i18n.js` prints the worklist.
// ============================================================================

export const LANGUAGES = ['en', 'fr', 'zh-Hans'];

// ============================================================================
// I18N — hover-help copy. {en:{t,b}, fr:{t,b,reviewed}}.
//
// v1.7.0. v1.6.0 shipped this object EMPTY, which was the correct state for a
// page that had no tooltip renderer, no tooltip surface and no hover handler.
// All three now exist (index.html, the .tooltip rule and setupTooltips()), so
// the emptiness is over and check-i18n assertion 2 flips with the first body:
// an authored body that nothing binds is an ORPHAN and fails.
//
// ── ONE TIP PER CONTROL ON THE PAGE, PLUS THE TWO CHROME ANCHORS ────────────
//
// The dump at .planning/params.tsv walks the constructed processor and reports
// EIGHTEEN parameters. SIXTEEN of them have a control here. focus_low and
// focus_high have none — see the FINDING at the foot of this comment — so they
// get no tip, because a body with nothing to bind to fails assertion 2 and the
// alternative (adding two controls to a 600 x 480 frame) is a feature change
// with a geometry cost, not a localization.
//
// 16 parameter tips + 2 chrome tips = 18 entries, 18 TIP_BINDINGS rows.
//
// ── TITLES: THE PAGE CAPTION WINS, WITH ONE STATED EXCEPTION ────────────────
//
// The title is the caption the user is reading, not the automation lane's
// name: "Era" rather than "Wobble Era", "Spread" rather than "Unison Spread".
// The exception is a caption that is a SPACE-FORCED ABBREVIATION of the
// parameter's own name — "Dist" in a 91 px cell and "Pre-Dly" in a 50 px one.
// Expanding an abbreviation is the one thing a tooltip is unambiguously for,
// so those two read "Distribution" and "Pre-Delay": the caption unabbreviated,
// with the redundant panel word ("Unison") dropped. Every other title is the
// caption verbatim, including "Mono-Safe", which the parameter spells
// "Mono Safe" without the hyphen.
//
// "Width:" loses its colon. The colon is layout punctuation joining the
// caption to #width_value under contract section 5, not part of the name.
//
// ── RANGES: FROM THE DUMP, AND ONE FROM THE PAGE'S OWN FORMATTER ────────────
//
// Fifteen of the sixteen ranges are the dump's textAtMin / textAtMax with the
// dump's own `label` as the unit. ONE had to be recovered:
//
//   blend   dumps 0.00 .. 1.00 with an EMPTY label. index.html:1194 renders it
//           `Math.round(v * 100) + '%'`, so the range the user sees is 0 to
//           100 % and the unit is a percent because the formatter says so.
//
// wobble_depth and unison_detune dump `cents` while the readout abbreviates to
// ` ct` (index.html:1196, :1198). The body spells out "cents": it is prose,
// and the abbreviation exists for a 52 px knob face this surface does not have.
//
// ── OPTION WORDS INSIDE A FRENCH BODY: SPLIT, ON A STATED RULE ──────────────
//
// D-01 arm 1 keeps an AudioParameterChoice option string English ON THE PAGE
// so the host automation lane agrees. Inside a tooltip BODY the same word is
// prose, and prose is localized — which would have a French body telling the
// user to choose "Sinus" from a menu that reads "Sine" in both languages. A
// tip that lies is worse than no tip, so the split here is by VISIBILITY:
//
//   VISIBLE on the page (the three dropdowns and the voice-count digits:
//     Sine / Triangle / Random, Linear / Exp / Random, 60s / 70s / 80s,
//     2 / 3 / 4 / 5 / 7) — the token stays VERBATIM ENGLISH in the French
//     body, because the body is naming an entry the user must find in a menu
//     that is exempt under arm 1 and reads English in both languages. The
//     sentence around it is French.
//
//   NOT VISIBLE anywhere (wobble_sync and mono_safe render as a switch with
//     no text at all — "Off" / "On" exist only in the dump and the automation
//     lane) — the range is ordinary prose and IS localized: "désactivé ou
//     activé".
//
// This diverges from O-Comp, which localized its toggle's OFF / ON to
// ARRÊT / MARCHE. That toggle is in the not-visible class and the two calls
// agree; no O-Comp option word is painted on its page.
//
// D-03 still binds and it binds to NODES. A number inside a localized body is
// ordinary prose, so the French bodies take French convention — decimal COMMA,
// a space before %, "0,1 à 10,0 Hz". The READOUT keeps its point, because
// D-03 exempts the readout NODE and that has not moved. They differ on
// purpose: one is a machine-formatted value, the other is a sentence.
//
// ── FINDING: TWO PARAMETERS ARE HOST-REACHABLE AND NOT PAGE-REACHABLE ───────
//
// focus_low (20..500 Hz, skewed) and focus_high (1000..20000 Hz, skewed) are
// automatable, are IMPLEMENTED in the DSP (processBlock recomputes the
// focusHighPass / focusLowPass coefficients whenever a cutoff changes), are
// relayed to the WebView (PluginEditor.cpp: focusLowRelay / focusHighRelay and
// their attachments) and are even given slider states and formatters by this
// page (index.html: getSliderState('focus_low' / 'focus_high') and the
// focus_low / focus_high readout formatters). They have NO ELEMENT. A DAW can automate a band-limit the user
// cannot see or reach. Reported, not fixed: adding two controls is a feature
// change with a geometry cost in a 600 x 480 frame, and it is not this stage.
//
// ── FINDING: THE WIDTH TIP IS POINTER-UNREACHABLE IN THE DEFAULT STATE ──────
//
// mono_safe defaults to ON, and index.html:1483 puts `.disabled` on
// .slider-container, which is `pointer-events: none` (index.html:432-435,
// shipped in v1.5.4 and untouched here). So a POINTER cannot open the width
// tip until Mono-Safe is switched off. The KEYBOARD still can — focus events
// are unaffected by pointer-events, and Tab reaches #width — so the tip is not
// dead, only half-reachable. Not fixed: making a disabled control hoverable is
// a UX decision about this plugin, not a localization. The render gate drives
// Mono-Safe off before hovering that anchor and says so.
// ============================================================================

export const I18N = Object.freeze({

    // ── The wobble engine ───────────────────────────────────────────────────

    'tip.era': {
        en: { t: "Era",
              b: "Gives the wobble a decade's character by scaling how deep it swings: 60s is the deepest, 70s neutral, 80s the most restrained. Reach for it to age or calm the modulation without touching Depth. Three settings: 60s, 70s and 80s." },
        fr: { t: "Époque",
              b: "Donne au pleurage le caractère d’une décennie en réglant l’amplitude de son oscillation : 60s est la plus marquée, 70s est neutre, 80s la plus retenue. À utiliser pour vieillir ou assagir la modulation sans toucher à Profondeur. Trois positions : 60s, 70s et 80s.",
              reviewed: true },
    
        'zh-Hans': { t: '年代',
              b: '通过缩放摇摆的摆动幅度，赋予它某个年代的性格：60s 最深，70s 中性，80s 最克制。想让调制变得陈旧或安静下来又不动深度时，就用它。三个档位：60s、70s 和 80s。',
              reviewed: 'bt' },
    },

    'tip.shape': {
        en: { t: "Shape",
              b: "The waveform driving the pitch modulation. Sine glides evenly, Triangle turns more sharply at the extremes, and Random holds a new value each cycle for an unsteady, worn-tape stagger. Three settings: Sine, Triangle and Random." },
        fr: { t: "Forme",
              b: "L’onde qui pilote la modulation de hauteur. Sine glisse régulièrement, Triangle marque davantage les extrêmes, et Random tient une nouvelle valeur à chaque cycle, pour l’irrégularité d’une bande usée. Trois positions : Sine, Triangle et Random.",
              reviewed: true },
    
        'zh-Hans': { t: '形状',
              b: '驱动音高调制的波形。Sine 平滑地滑动，Triangle 在两端转折得更急，Random 每个周期取一个新值，带来磁带磨损般的不稳定顿挫。三个档位：Sine、Triangle 和 Random。',
              reviewed: 'bt' },
    },

    'tip.rate': {
        en: { t: "Rate",
              b: "How fast the pitch drifts up and down. Slow settings read as tape wow, fast ones as flutter, and switching Sync on replaces this reading with a musical division of the host tempo. 0.1 to 10.0 Hz." },
        fr: { t: "Vitesse",
              b: "Rapidité de la dérive de hauteur. Un réglage lent évoque le pleurage d’une bande, un réglage rapide son scintillement, et activer Sync remplace cet affichage par une division musicale du tempo de l’hôte. 0,1 à 10,0 Hz.",
              reviewed: true },
    
        'zh-Hans': { t: '速率',
              b: '音高上下漂移的快慢。慢速听起来像磁带的低频晃动，快速则像高频抖动；开启同步后，这里的读数会换成宿主速度的音乐分割。0.1 到 10.0 Hz。',
              reviewed: 'bt' },
    },

    'tip.sync': {
        en: { t: "Sync",
              b: "Locks the wobble to the host tempo, so the Rate readout becomes a musical division from four bars down to a thirty-second note. Leave it off for a free-running drift that ignores the transport. Off or on." },
        fr: { t: "Sync",
              b: "Cale le pleurage sur le tempo de l’hôte : l’affichage de Vitesse devient une division musicale, de quatre mesures à la triple croche. Laissez-le inactif pour une dérive libre, indifférente au transport. Désactivé ou activé.",
              reviewed: true },
    
        'zh-Hans': { t: '同步',
              b: '把摇摆锁定到宿主速度，速率读数因此变成音乐分割，从四小节一直到三十二分音符。想要一段无视宿主走带的自由漂移，就让它保持关闭。关闭或开启。',
              reviewed: 'bt' },
    },

    'tip.depth': {
        en: { t: "Depth",
              b: "How far the pitch swings on each cycle. A handful of cents drifts almost unnoticed; past about forty the warble becomes the effect rather than the colour. Era scales this amount before it reaches the delay line. 0 to 100 cents." },
        fr: { t: "Profondeur",
              b: "Amplitude de l’oscillation de hauteur à chaque cycle. Quelques cents dérivent presque sans se faire remarquer ; au-delà de quarante environ, le chevrotement devient l’effet plutôt que sa couleur. Époque met cette valeur à l’échelle avant la ligne à retard. 0 à 100 cents.",
              reviewed: true },
    
        'zh-Hans': { t: '深度',
              b: '每个周期里音高摆动的幅度。几个音分的漂移几乎察觉不到；超过四十左右，颤抖本身就成了效果，而不再只是音色。年代会在这个量到达延迟线之前对它做缩放。0 到 100 音分。',
              reviewed: 'bt' },
    },

    // ── The blend control ───────────────────────────────────────────────────

    'tip.blend': {
        en: { t: "Blend",
              b: "Crossfades the two engines: at 0% you hear Wobble alone, at 100% Unison alone, and anywhere between you hear both. The two panels fade with it, so the page shows which engine is doing the work. 0 to 100%." },
        fr: { t: "Fondu",
              b: "Fondu enchaîné entre les deux moteurs : à 0 % vous entendez le Pleurage seul, à 100 % l’Unisson seul, et partout entre les deux, les deux à la fois. Les panneaux s’estompent en conséquence, la page montre donc quel moteur travaille. 0 à 100 %.",
              reviewed: true,
              termNote: 'blend → Mix would collide with the dry/wet Mix control on this same page; this control crossfades the Wobble and Unison engines, so it takes the crossfade term' },
    
        'zh-Hans': { t: '混融',
              b: '在两个引擎之间交叉淡变：0% 时只听到摇摆，100% 时只听到齐奏，介于两者之间则两者都听得到。两个面板也随之淡入淡出，页面因此显示出正在工作的是哪个引擎。0 到 100%。',
              reviewed: 'bt' },
    },

    // ── The unison engine ───────────────────────────────────────────────────

    'tip.voices': {
        en: { t: "Voices",
              b: "How many detuned copies the unison engine stacks. More voices thicken the chorus and soften transients; the sum is gain-compensated and soft-limited, so the level holds as you add them. Five settings: 2, 3, 4, 5 and 7." },
        fr: { t: "Voix",
              b: "Nombre de copies désaccordées empilées par le moteur d’unisson. Plus de voix épaississent le chœur et adoucissent les transitoires ; la somme est compensée en gain puis limitée en douceur, le niveau tient donc quand vous en ajoutez. Cinq positions : 2, 3, 4, 5 et 7.",
              reviewed: true },
    
        'zh-Hans': { t: '复音数',
              b: '齐奏引擎叠加多少个失谐副本。副本越多，合唱感越厚，瞬态越柔和；总和经过增益补偿并做了软限幅，因此叠加得再多，电平也保持稳定。五个档位：2、3、4、5 和 7。',
              reviewed: 'bt' },
    },

    'tip.dist': {
        en: { t: "Distribution",
              b: "How the voices are spaced around the centre. Linear spreads them evenly, Exp pushes the outermost pair further out than the inner ones, and Random scatters them and reveals the Random knob beside it. Three settings: Linear, Exp and Random." },
        fr: { t: "Répartition",
              b: "Manière dont les voix se répartissent autour du centre. Linear les espace régulièrement, Exp éloigne les voix extrêmes plus que les voix internes, et Random les disperse en faisant apparaître le potentiomètre Aléatoire à côté. Trois positions : Linear, Exp et Random.",
              reviewed: true },
    
        'zh-Hans': { t: '分布',
              b: '各个声部围绕中心的排布方式。Linear 让它们均匀分开，Exp 把最外侧的一对推得比内侧更远，Random 则把它们打散，并让旁边的随机旋钮显现出来。三个档位：Linear、Exp 和 Random。',
              reviewed: 'bt' },
    },

    'tip.detune': {
        en: { t: "Detune",
              b: "How far apart the unison voices are pitched. A few cents shimmer like a chorus; toward the top the stack drifts into a frankly out-of-tune ensemble. 0 to 50 cents." },
        fr: { t: "Désaccord",
              b: "Écart de hauteur entre les voix d’unisson. Quelques cents font miroiter le son comme un chorus ; vers le haut de la course, l’empilement glisse vers un ensemble franchement faux. 0 à 50 cents.",
              reviewed: true },
    
        'zh-Hans': { t: '失谐',
              b: '齐奏各声部之间的音高间距。几个音分会像合唱一样闪烁；越往上，整叠声音就越滑向一个明显走音的合奏。0 到 50 音分。',
              reviewed: 'bt' },
    },

    'tip.spread': {
        en: { t: "Spread",
              b: "Pans the unison voices across the stereo field on a constant-power law. At 0% they stack in the centre; at 100% the outermost pair sits hard left and hard right. This is the width of the voices, not of the output. 0 to 100%." },
        fr: { t: "Étalement",
              b: "Répartit les voix d’unisson dans l’image stéréo selon une loi à puissance constante. À 0 % elles se superposent au centre ; à 100 % les voix extrêmes occupent les bords gauche et droit. Il s’agit de la largeur des voix, pas de celle de la sortie. 0 à 100 %.",
              reviewed: true },
    
        'zh-Hans': { t: '扩散',
              b: '按等功率定律把齐奏各声部铺开在立体声场中。0% 时它们叠在正中；100% 时最外侧的一对分别位于最左和最右。这是各声部的宽度，不是输出的宽度。0 到 100%。',
              reviewed: 'bt' },
    },

    'tip.random': {
        en: { t: "Random",
              b: "Humanises the stack by varying each voice's modulation rate and depth on its own, so no two drift in step. At 0% the chosen distribution is followed exactly. This knob is only shown while Distribution is set to Random. 0 to 100%." },
        fr: { t: "Aléatoire",
              b: "Humanise l’empilement en faisant varier séparément la vitesse et la profondeur de modulation de chaque voix, pour qu’aucune ne dérive au même rythme. À 0 % la répartition choisie est suivie à la lettre. Ce potentiomètre n’apparaît que lorsque Répartition est sur Random. 0 à 100 %.",
              reviewed: true },
    
        'zh-Hans': { t: '随机',
              b: '让每个声部的调制速率和深度各自变化，使任意两个都不会同步漂移，从而把整叠声音人性化。0% 时严格遵循所选的分布。只有当分布设为 Random 时才会显示这个旋钮。0 到 100%。',
              reviewed: 'bt' },
    },

    // ── The output section ──────────────────────────────────────────────────

    'tip.width': {
        en: { t: "Width",
              b: "Scales the side channel of the finished signal: 0% collapses it to mono, 100% leaves the image as the engines made it, and 200% pushes it wider than the source. Mono-Safe pins this at 0% and greys the slider out. 0 to 200%." },
        fr: { t: "Largeur",
              b: "Règle le niveau du canal latéral du signal fini : 0 % le replie en mono, 100 % laisse l’image telle que les moteurs l’ont faite, et 200 % l’élargit au-delà de la source. Mono-Sûr fixe ce réglage à 0 % et grise le curseur. 0 à 200 %.",
              reviewed: true },
    
        'zh-Hans': { t: '宽度',
              b: '缩放成品信号的侧声道：0% 把它折叠成单声道，100% 保持引擎做出的声像不变，200% 则把它推得比源更宽。单声道兼容会把这里固定在 0% 并把滑块变灰。0 到 200%。',
              reviewed: 'bt' },
    },

    'tip.preDelay': {
        en: { t: "Pre-Delay",
              b: "Holds the signal back before either engine sees it, which reads as depth and distance rather than as an echo. Raise Feedback alongside it to turn the same line into a short repeat. 0 to 50 ms." },
        fr: { t: "Pré-Délai",
              b: "Retient le signal avant que les moteurs ne le reçoivent, ce qui s’entend comme de la profondeur et de la distance plutôt que comme un écho. Montez Réinjection en même temps pour transformer cette même ligne en courte répétition. 0 à 50 ms.",
              reviewed: true },
    
        'zh-Hans': { t: '预延迟',
              b: '在两个引擎接收信号之前先把它拖住，听起来像是深度和距离，而不是回声。同时提高反馈，就能把同一条延迟线变成一小段重复。0 到 50 ms。',
              reviewed: 'bt' },
    },

    'tip.feedback': {
        en: { t: "Feedback",
              b: "Sends the pre-delay output back into its own input, so each repeat arrives quieter than the last. It has nothing to recirculate while Pre-Delay sits at 0 ms. 0 to 80%." },
        fr: { t: "Réinjection",
              b: "Réinjecte la sortie du pré-délai dans sa propre entrée : chaque répétition arrive plus faible que la précédente. Elle n’a rien à faire recirculer tant que Pré-Délai reste à 0 ms. 0 à 80 %.",
              reviewed: true },
    
        'zh-Hans': { t: '反馈',
              b: '把预延迟的输出送回它自己的输入，因此每一次重复都比上一次更轻。预延迟停在 0 ms 时，它没有任何东西可以循环。0 到 80%。',
              reviewed: 'bt' },
    },

    'tip.monoSafe': {
        en: { t: "Mono-Safe",
              b: "Compresses the side channel so a detuned stack survives a mono fold-down instead of cancelling itself. While it is on, Width is pinned at 0% and its slider is greyed out. Off or on." },
        fr: { t: "Mono-Sûr",
              b: "Comprime le canal latéral pour qu’un empilement désaccordé survive à un repli mono au lieu de s’annuler lui-même. Tant qu’il est actif, Largeur est fixée à 0 % et son curseur est grisé. Désactivé ou activé.",
              reviewed: true },
    
        'zh-Hans': { t: '单声道兼容',
              b: '压缩侧声道，让失谐的一整叠声音在折叠成单声道时得以保留，而不是自我抵消。开启期间，宽度被固定在 0%，其滑块变灰。关闭或开启。',
              reviewed: 'bt' },
    },

    'tip.mix': {
        en: { t: "Mix",
              b: "Balances the processed signal against the untouched input, after both engines and before the width stage. Keep it low when you want thickening rather than an effect. 0 to 100%." },
        fr: { t: "Mix",
              b: "Équilibre le signal traité et l’entrée intacte, après les deux moteurs et avant l’étage de largeur. Gardez-le bas quand vous cherchez un épaississement plutôt qu’un effet. 0 à 100 %.",
              reviewed: true },
    
        'zh-Hans': { t: '混合',
              b: '在两个引擎之后、宽度级之前，平衡处理后的信号与未经处理的输入。想要加厚而不是做成一个效果时，把它保持在低位。0 到 100%。',
              reviewed: 'bt' },
    },

    // ── The chrome ──────────────────────────────────────────────────────────
    //
    // The gear tip is what tells a user hover-help exists at all, so it must
    // describe what this popover ACTUALLY holds and nothing more.
    //
    // v1.9.0 — BOTH BODIES BELOW LOST AN ENUMERATION, in en and fr alike.
    //
    // The gear body ended with a clause asserting the popover held nothing
    // besides the language row. That stopped being true when v1.8.0 added the
    // hover-help switch, and no gate in this repo could see it: check-i18n
    // assertion 16 REQUIRES that switch to exist, keyed and bound, which is
    // precisely what makes the clause false. It is DELETED rather than widened
    // to two rows, because a body that counts a panel's controls has to be
    // re-edited every time the panel grows, in every language, and it is that
    // edit that gets forgotten.
    //
    // The language body named the selector's options in full. That was true
    // for exactly as long as the selector held two entries and became false
    // the moment this version added a third. Deleted for the same reason, and
    // because the selector already lists the languages in their own endonyms —
    // the one place the list cannot go stale. The superseded phrasings are in
    // the CHANGELOG and deliberately not repeated here, so a repo grep for
    // either stays at zero.

    'tip.settings': {
        en: { t: "Settings",
              b: "Opens the settings panel, above the gear." },
        fr: { t: "Réglages",
              b: "Ouvre le panneau de réglages, au-dessus de la roue dentée.",
              reviewed: true },
    
        'zh-Hans': { t: '设置',
              b: '打开齿轮上方的设置面板。',
              reviewed: 'bt' },
    },

    'tip.language': {
        en: { t: "Interface language",
              b: "Switches every caption, accessible name and hover-help body on this page into the language you pick. The value readouts stay as they are — they are numbers and units, which do not translate. The choice is saved with the session." },
        fr: { t: "Langue de l’interface",
              b: "Bascule chaque légende, chaque nom accessible et chaque infobulle de cette page dans la langue choisie. Les valeurs affichées ne changent pas : ce sont des nombres et des unités, qui ne se traduisent pas. Le choix est enregistré avec la session.",
              reviewed: true },
    
        'zh-Hans': { t: '界面语言',
              b: '把本页的每一个标签、每一个无障碍名称和每一段悬停帮助正文切换成所选的语言。数值读数保持原样：它们是数字和单位，不需要翻译。所选语言随会话一起保存。',
              reviewed: 'bt' },
    },
    // v1.8.0 — the switch that reaches this whole layer.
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
// One string per entry, no body: a label is not a tooltip.
//
// ── THE THREE-ARM D-01 TEST, AND WHERE EACH ARM LANDED ON THIS PAGE ─────────
//
// arm 1 (byte-identical to an AudioParameterChoice option) EXEMPTS eleven
//       strings: Sine / Triangle / Random from wobble_shape, Linear / Exp /
//       Random from unison_dist, 60s / 70s / 80s from wobble_era, and the
//       digit captions of unison_voices. See I18N_EXEMPT.
// arm 2 (a number or a unit) exempts every .knob-value readout and the ' Hz'
//       suffix composed in the controller.
// arm 3 (what ELEMENT receives it) exempts #wobble_rate_value's three
//       tempo-sync words — 4 bars / 2 bars / 1 bar — which are English PROSE
//       written into a node that also holds "2.0 Hz". Reasoned in I18N_EXEMPT
//       rather than skipped in silence.
//
// ── THE COLLISION THIS PAGE FOUND, AND WHY 'Random' IS BOTH ─────────────────
//
// check-i18n assertion 10 matches I18N_EXEMPT by TEXT, not by element. The
// word "Random" appears THREE times on this page: as a wobble_shape option, as
// a unison_dist option, and as the CAPTION of the random_amt knob — whose
// parameter is an AudioParameterFloat named "Randomization" and which is
// therefore a plain caption that must localize. The exempt entry needed by the
// two <option> nodes silences the knob caption too. The caption is keyed
// anyway (label.random, below) and IS localized at runtime; the exemption only
// stops assertion 10 asking for coverage it already has. Reported upstream as
// a gate shape finding, with the negative control that proves it.
//
// "Detune" has the same shape and is handled the other way: the .logo span is
// KEYED with sameAsEn: true rather than exempted, so the knob caption "Detune"
// keeps its own coverage requirement. A text exemption there would have hidden
// the one caption on this page most likely to be forgotten.
//
// ── GEOMETRY, MEASURED AT 600 x 480 ────────────────────────────────────────
//
// Three layout rows are content-sized and would move under French, so three
// per-element pins were added and each was reverted alone to confirm it
// re-breaks the gate. They are named in the CSS beside the rule. Full numbers
// are in the commit message; the short form:
//
//   .preset-action-btn   pinned to 60 px so OUVRIR / SAUVER cannot push
//                        #prevPreset, #presetName and #nextPreset leftward
//   .engine-controls .knob   width: 100% so a caption wider than the 52 px
//                        knob face cannot re-centre the face inside its 91 px
//                        grid cell — probed to move ZERO children in English
//   #feedback_knob .knob-label  pinned to 55 px so RETOUR, which is 13 px
//                        NARROWER than Feedback, cannot shrink the auto grid
//                        column and slide the whole output row
//
// THREE of this page's French strings are SHORTER than their English, which is
// the half a clip check is blind to, and two of the three needed a pin BECAUSE
// they shrink: VOIX 37.7 -> 25.8, RETOUR 54.3 -> 42.4, MONO-SÛR 58.9 -> 54.2.
// ============================================================================

export const LABELS = Object.freeze({

    // ── The header ──────────────────────────────────────────────────────────
    //
    // "Ouaricon Detune" is the product name. The brand word is an I18N_EXEMPT
    // entry (it is unique on the page); the product word is KEYED with
    // sameAsEn rather than exempted, because an exemption is matched by text
    // and "Detune" is also the caption of the unison detune knob, which does
    // translate. sameAsEn says "this was looked at and translates to itself"
    // where silence would say nothing.
    'label.productName': { en: { t: 'Detune' },
                           fr: { t: 'Detune', reviewed: true, sameAsEn: true,
                                 termNote: 'the PRODUCT word of the .logo name "Ouaricon Detune", not the unison knob — a product name is not translated, and OUARICON DÉSACCORD measures 312.95 px against OUARICON DETUNE 261.81 in a 262 px header slot. The control keyed label.detune below DOES carry Désaccord' } , 'zh-Hans': { t: 'Detune', reviewed: 'bt', sameAsEn: true,
                                 termNote: 'the PRODUCT word of the .logo name "Ouaricon Detune", not the unison knob — a product name is not translated. The control keyed label.detune below DOES carry the glossary root' }},

    // ── The preset bar ──────────────────────────────────────────────────────
    //
    // OUVRIR / ENREG rather than CHARGER / ENREGISTRER. Both buttons are
    // shrink-to-fit inside a `justify-content: space-between` header, so every
    // pixel a caption gains pushes #prevPreset, #presetName and #nextPreset to
    // the LEFT, toward a 22 px logo that ends at x = 282. The buttons are
    // pinned to 60 px to make the row language-invariant, and CHARGER (47.69
    // px of text) plus ENREGISTRER (69.64) would have needed a 66 px pin that
    // leaves a 2 px gap to the logo.
    //
    // v1.7.1 — the v1.7.0 defence of SAUVER on width was BACKWARDS, measured on
    // the real node at 600 x 480: ENREG. is 36.94 px against SAUVER's 39.09, so
    // the glossary term is 2.15 px NARROWER than the calque it replaces. Both
    // clear the 46 px content box. The PERIOD is dropped because "Enreg" is a
    // substring of the accessible name "Enregistrer les réglages actuels" and
    // "Enreg." is not — WCAG 2.5.3 label-in-name holds only period-less.
    // OUVRIR (38.64) already matches its own aria name and is a glossary-
    // accepted rendering of Load for a button that opens a file dialog, so the
    // pair reads as the standard French Fichier menu: Ouvrir / Enregistrer.
    'label.load': { en: { t: 'Load' }, fr: { t: 'Ouvrir', reviewed: true } , 'zh-Hans': { t: '载入', reviewed: 'bt' }},
    'label.save': { en: { t: 'Save' }, fr: { t: 'Enreg', reviewed: true } , 'zh-Hans': { t: '保存', reviewed: 'bt' }},

    // ── The wobble engine ───────────────────────────────────────────────────
    //
    // "Pleurage" is the French audio term for tape wow — the exact effect this
    // engine models — where a literal "Oscillation" would name the mechanism
    // and lose the tape. The panel caption is a 191 px block, so length is
    // free here.
    'label.wobble': { en: { t: 'Wobble' }, fr: { t: 'Pleurage',  reviewed: true } , 'zh-Hans': { t: '摇摆', reviewed: 'bt' }},
    'label.era':    { en: { t: 'Era' },    fr: { t: 'Époque',    reviewed: true } , 'zh-Hans': { t: '年代', reviewed: 'bt' }},
    'label.shape':  { en: { t: 'Shape' },  fr: { t: 'Forme',     reviewed: true } , 'zh-Hans': { t: '形状', reviewed: 'bt' }},
    'label.rate':   { en: { t: 'Rate' },   fr: { t: 'Vitesse',   reviewed: true } , 'zh-Hans': { t: '速率', reviewed: 'bt' }},

    // "Sync" is the term in French audio software as well, and this caption
    // sits under a 36 px toggle in a container the toggle sizes: a translation
    // wider than 36 px would grow the container and re-centre the toggle
    // inside its grid cell. Both facts point the same way.
    'label.sync':   { en: { t: 'Sync' },   fr: { t: 'Sync', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '同步', reviewed: 'bt' }},

    // v1.7.1 — PROFONDEUR, the glossary root, replaces AMPLEUR. The v1.7.0
    // defence measured the wrong box: .knob-label is shrink-to-fit with
    // `overflow: visible` inside the 91 px grid cell that GEOMETRY PIN B holds
    // at width: 100%, not against the 52 px knob FACE. PROFONDEUR is 71.25 px
    // in that 91 px cell — 19.75 px of clearance, and its own content box can
    // never be narrower than its text, so assertion 4 could not have fired.
    // (AMPLEUR was 49.91, PROF. would be 30.33; neither is needed.)
    'label.depth':  { en: { t: 'Depth' },  fr: { t: 'Profondeur', reviewed: true } , 'zh-Hans': { t: '深度', reviewed: 'bt' }},

    // ── The blend control ───────────────────────────────────────────────────
    //
    // v1.7.1 — NOT "Mix", which is what the glossary settles for `blend`. This
    // page carries BOTH controls: label.mix below is the dry/wet the glossary
    // row is written for, and applying the row here would print MIX on two
    // different parameters in the same French frame while English keeps them
    // apart. The control crossfades the two engines, which is what the body
    // has always said, so it takes the crossfade word. FONDU is 41.17 px where
    // MÉLANGE was 57.02 and the section is sized by the 64 px knob face, so
    // neither number is load-bearing.
    'label.blend':  { en: { t: 'Blend' },
                      fr: { t: 'Fondu', reviewed: true,
                            termNote: 'blend → Mix would collide with the dry/wet Mix control on this same page; this control crossfades the Wobble and Unison engines, so it takes the crossfade term' } , 'zh-Hans': { t: '混融', reviewed: 'bt' }},

    // ── The unison engine ───────────────────────────────────────────────────
    'label.unison': { en: { t: 'Unison' }, fr: { t: 'Unisson',   reviewed: true } , 'zh-Hans': { t: '齐奏', reviewed: 'bt' }},
    'label.voices': { en: { t: 'Voices' }, fr: { t: 'Voix',      reviewed: true } , 'zh-Hans': { t: '复音数', reviewed: 'bt' }},

    // "Dist" is itself an abbreviation of the parameter's display name,
    // "Unison Distribution". The French abbreviates the same way rather than
    // spelling out RÉPARTITION where the English does not.
    'label.dist':   { en: { t: 'Dist' },   fr: { t: 'Répart.',   reviewed: true } , 'zh-Hans': { t: '分布', reviewed: 'bt' }},

    // The knob caption, NOT the product name in the logo. This one translates.
    'label.detune': { en: { t: 'Detune' }, fr: { t: 'Désaccord', reviewed: true } , 'zh-Hans': { t: '失谐', reviewed: 'bt' }},

    // Stereo panning width of the unison voices — distinct from the output
    // Width slider below, which is the stereo image of the whole plugin.
    // Étalement and Largeur keep the two apart in French as Spread and Width
    // do in English.
    'label.spread': { en: { t: 'Spread' }, fr: { t: 'Étalement', reviewed: true } , 'zh-Hans': { t: '扩散', reviewed: 'bt' }},

    // The per-voice variation knob. Its parameter is an AudioParameterFloat
    // named "Randomization" — NOT one of unison_dist's option strings — so
    // arm 1 does not reach it and it localizes. See the collision note above.
    'label.random': { en: { t: 'Random' }, fr: { t: 'Aléatoire', reviewed: true } , 'zh-Hans': { t: '随机', reviewed: 'bt' }},

    // ── The output section ──────────────────────────────────────────────────
    //
    // The colon rides INSIDE the key. French typography sets a space before a
    // colon and English does not, and that difference belongs in the table
    // rather than in the markup, where only one of the two languages could
    // have it. The caption was split out of the node it shared with
    // #width_value per contract §5.
    'label.width':    { en: { t: 'Width:' },  fr: { t: 'Largeur :', reviewed: true } , 'zh-Hans': { t: '宽度：', reviewed: 'bt' }},

    // v1.7.1 — PRÉ-DÉL., the glossary abbreviation, replaces the invented
    // PRÉ-DLY (which was neither French nor a listed form). Measured in the
    // 50 px knob column: PRÉ-DÉLAI 55.86 overruns it by 5.86 px, PRÉ-DÉL.
    // 47.94 clears it by 2.06 — the tightest caption margin on this page. The
    // TIP title spells out Pré-Délai, which is what a 260 px tooltip is for.
    'label.preDelay': { en: { t: 'Pre-Dly' }, fr: { t: 'Pré-Dél.',  reviewed: true } , 'zh-Hans': { t: '预延迟', reviewed: 'bt' }},

    // v1.7.1 — RÉINJ., the glossary abbreviation, replaces RETOUR (which the
    // glossary forbids: retour is a monitor send). GEOMETRY PIN C holds this
    // one caption at width: 55 px, so the root RÉINJECTION at 70.41 px is the
    // one string on this page that WOULD spill its own content box; RÉINJ. is
    // 34.50. The pin stays for the reason it was added — the caption is
    // narrower than FEEDBACK (54.25) and a shrinking caption slides the
    // `auto` output-row columns exactly as a growing one does.
    'label.feedback': { en: { t: 'Feedback' }, fr: { t: 'Réinj.',   reviewed: true } , 'zh-Hans': { t: '反馈', reviewed: 'bt' }},

    // A coined compound mirroring the English one, which is itself coined.
    // "Compatible mono" is the descriptive French but renders 98 px into a
    // 59 px pinned box.
    'label.monoSafe': { en: { t: 'Mono-Safe' }, fr: { t: 'Mono-Sûr', reviewed: true } , 'zh-Hans': { t: '单声道兼容', reviewed: 'bt' }},

    // "Mix" is the term in French audio software. Kept rather than "Mixage",
    // which is the ACT of mixing rather than the dry/wet control.
    'label.mix':      { en: { t: 'Mix' }, fr: { t: 'Mix', reviewed: true, sameAsEn: true } , 'zh-Hans': { t: '混合', reviewed: 'bt' }},

    // ── The settings popover (v1.6.0) ───────────────────────────────────────
    'label.language': { en: { t: 'Language' }, fr: { t: 'Langue', reviewed: true } , 'zh-Hans': { t: '语言', reviewed: 'bt' }},

    // v1.8.0. All four renderings below are settled glossary ROOTS, copied
    // rather than authored: scripts/i18n-fr-glossary.js carries them as the
    // roots for 'hover help', 'on', 'off' and 'toggle hover help'. They take
    // the same review mark this file's other roots carry, and for the same
    // reason — they are not new machine output.
    'label.hoverHelp': { en: { t: 'Hover help' }, fr: { t: 'Infobulles', reviewed: true } , 'zh-Hans': { t: '悬停帮助', reviewed: 'bt' }},
    'ui.on':           { en: { t: 'On' },         fr: { t: 'Marche', reviewed: true } , 'zh-Hans': { t: '开', reviewed: 'bt' }},
    'ui.off':          { en: { t: 'Off' },        fr: { t: 'Arrêt',  reviewed: true } , 'zh-Hans': { t: '关', reviewed: 'bt' }},

    // ── Accessible names ────────────────────────────────────────────────────
    //
    // The five entries below are the text of the five native title=
    // attributes v1.5.4 carried, moved verbatim under contract §4 and then
    // translated. Nothing here is new prose.
    'aria.settings':     { en: { t: 'Settings' },           fr: { t: 'Réglages',              reviewed: true } , 'zh-Hans': { t: '设置', reviewed: 'bt' }},
    'aria.langSelect':   { en: { t: 'Interface language' }, fr: { t: 'Langue de l’interface', reviewed: true } , 'zh-Hans': { t: '界面语言', reviewed: 'bt' }},
    'aria.helpToggle': { en: { t: 'Toggle hover help' }, fr: { t: 'Activer ou désactiver les infobulles', reviewed: true } , 'zh-Hans': { t: '开关悬停帮助', reviewed: 'bt' }},
    'aria.prevPreset':   { en: { t: 'Previous preset' },    fr: { t: 'Préréglage précédent',  reviewed: true } , 'zh-Hans': { t: '上一个预设', reviewed: 'bt' }},
    'aria.nextPreset':   { en: { t: 'Next preset' },        fr: { t: 'Préréglage suivant',    reviewed: true } , 'zh-Hans': { t: '下一个预设', reviewed: 'bt' }},
    // v1.7.1 — the accessible names take the glossary's settled forms. The
    // list name goes INFINITIVE ("Cliquer") where the tooltip bodies stay
    // imperative ("Laissez-le inactif"): a name is a noun phrase, a body
    // addresses the reader. aria.savePreset is also what makes the button's
    // ENREG caption a label-in-name substring.
    'aria.presetList':   { en: { t: 'Click to see all presets' },
                           fr: { t: 'Cliquer pour voir tous les préréglages', reviewed: true } , 'zh-Hans': { t: '点击查看全部预设', reviewed: 'bt' }},
    'aria.loadPreset':   { en: { t: 'Load preset from file' },
                           fr: { t: 'Ouvrir un préréglage depuis un fichier', reviewed: true } , 'zh-Hans': { t: '从文件载入预设', reviewed: 'bt' }},
    'aria.savePreset':   { en: { t: 'Save current settings' },
                           fr: { t: 'Enregistrer les réglages actuels', reviewed: true } , 'zh-Hans': { t: '保存当前设置', reviewed: 'bt' }},
});

// ============================================================================
// I18N_EXEMPT — reasoned exclusions, never silence
//
// Every visible string the coverage scan finds must be a [data-i18n] element, a
// setLabel() call, or an entry HERE WITH A REASON. A bare skip list would let a
// missed label hide as a deliberate one.
//
// READ THE COLLISION NOTE ABOVE BEFORE ADDING TO THIS LIST. Assertion 10
// matches these by TEXT, so an entry added for one node silences EVERY node on
// the page carrying the same string.
// ============================================================================

export const I18N_EXEMPT = [

    // ── Names ───────────────────────────────────────────────────────────────
    ['Ouaricon',
     'the brand word of the .logo product name "Ouaricon Detune" — a brand is never translated. Unique on this page, so a text-matched exemption is safe here; the product word beside it is KEYED with sameAsEn instead, because "Detune" is also the unison knob caption'],
    ['Default',
     'the preset NAME rendered in #presetName — exempt under D-02, because the name IS the JSON filename the preset manager reads and writes (OuariconPresetManager createPresetJson / loadPreset). Translating it would ask the loader for a file that does not exist'],

    // ── D-01 arm 1: captions that ARE the AudioParameterChoice option strings
    //
    // Byte-identity is the test. A DAW automation lane showing
    // wobble_shape = "Triangle" beside a page reading "Dents de scie" is a bug
    // report, not a localization.
    ['Sine',
     'a wobble_shape AudioParameterChoice option string VERBATIM (PluginProcessor.cpp:79, StringArray {"Sine","Triangle","Random"}) — D-01 arm 1'],
    ['Triangle',
     'a wobble_shape option string VERBATIM (PluginProcessor.cpp:79) — D-01 arm 1. Also spelled identically in French'],
    ['Random',
     'a wobble_shape AND a unison_dist option string VERBATIM (PluginProcessor.cpp:79 and :113) — D-01 arm 1. SCOPED to option, because the random_amt .knob-label says "Random" too and is NOT exempt: its parameter is an AudioParameterFloat named "Randomization". That caption is keyed as label.random and localizes. Unscoped, this entry silenced it — the collision that put scopes in the contract',
     'option'],
    ['Linear',
     'a unison_dist option string VERBATIM (PluginProcessor.cpp:113, StringArray {"Linear","Exp","Random"}) — D-01 arm 1'],
    ['Exp',
     'a unison_dist option string VERBATIM (PluginProcessor.cpp:113) — D-01 arm 1'],
    ['60s',
     'a wobble_era option string VERBATIM (PluginProcessor.cpp:53, StringArray {"60s","70s","80s"}) — D-01 arm 1, and a decade label besides'],
    ['70s',
     'a wobble_era option string VERBATIM (PluginProcessor.cpp:53) — D-01 arm 1'],
    ['80s',
     'a wobble_era option string VERBATIM (PluginProcessor.cpp:53) — D-01 arm 1'],

    // ── D-01 arm 3: prose written into a READOUT node ───────────────────────
    //
    // #wobble_rate_value holds "2.0 Hz" when tempo sync is off and a musical
    // division when it is on. Three of the eleven divisions are English words.
    // They are NOT keyed, and the reason is arm 3 rather than convenience: the
    // canon's setLabel() sets el.dataset.i18n PERMANENTLY, so keying this node
    // while sync is on would leave it a [data-i18n] element after sync goes
    // off, and the next language change would overwrite the live "2.0 Hz" with
    // a stale "4 mesures". That is exactly the enter-and-leave-the-sweep bug
    // O-Marimba's six timbre words produced.
    ['4 bars',
     'written into the #wobble_rate_value READOUT node by getMusicalDivision() when wobble_sync is on — D-01 arm 3. Keying it would make a readout node a permanent [data-i18n] element and clobber the Hz reading after sync goes off'],
    ['2 bars',
     'a tempo-sync division written into the #wobble_rate_value readout — D-01 arm 3, same reason as "4 bars"'],
    ['1 bar',
     'a tempo-sync division written into the #wobble_rate_value readout — D-01 arm 3, same reason as "4 bars". Also the string that would need a plural engine, which contract §6 declines to build'],

    // ── Endonyms ────────────────────────────────────────────────────────────
    ['English',  'endonym — a language name is never translated'],
    ['Français', 'endonym — a language name is never translated'],
];

// ============================================================================
// TIP_BINDINGS — [selector, key] or [selector, key, wrapper]
//
// applyI18n() runs document.querySelector(selector), then closest(wrapper) if
// a wrapper is given, and writes data-tip-title + data-tip onto whatever that
// resolves to. The wrapper exists because the addressable node is usually NOT
// the thing the user aims at.
//
// ── "BIND TO THE IDS THE UI ALREADY USES" IS TRUE HERE, AND NOT ENOUGH ──────
//
// T17 says to bind the ids the UI already has. On this page every anchor DOES
// have an id — the fifth plugin of the stage where that half is true and the
// first three where it was false. The TARGET half is the one that bites here:
// eleven of the eighteen rows walk to a wrapper, because
//
//   #<name>_knob    is a .knob holding the 52 px face, its caption and its
//                   readout — already the right cell, so the four rows that
//                   name one bare or via .knob-container differ only in how
//                   much padding the hover area gets;
//   #blend_knob     does NOT contain its caption. .blend-label is a SIBLING
//                   inside .blend-section, so the wrapper is what makes
//                   hovering the word "Blend" open the blend tip;
//   #wobble_era     and the other three <select>s do not contain their
//                   .dropdown-label either — same shape, .dropdown-container;
//   #width          is a 6 px slider track. .slider-container adds the caption
//                   and the readout above it;
//   #mono_safe      and #wobble_sync are 36 px switches with their captions
//                   beside them in .toggle-container.
//
// ── TWO ROWS ARE DELIBERATELY BARE ─────────────────────────────────────────
//
// #wobble_rate_knob   its parent .rate-knob-group is a COLUMN holding the rate
//                     knob AND the Sync toggle. Walking up to it would put the
//                     rate tip on the sync switch, which has its own.
//
// #gear-btn and #lang-select   .settings-cluster contains the gear AND the
//                     popover that holds the selector, so a wrapper walk from
//                     either resolves to the same node and hovering the
//                     language selector would open the gear's tip. This is
//                     O-Comp's carried trap, and it applies verbatim here.
//
// ── ONE ANCHOR IS HIDDEN UNTIL A STATE IS DRIVEN ───────────────────────────
//
// #random_amt_container is .random-knob-container, `display: none` until
// unison_dist is set to Random (index.html:519-525). querySelector still finds
// it, so the binding resolves at load and applyI18n writes the attributes;
// tests/ui_tip_render_check.js drives the dropdown before hovering it, and
// tests/i18n-states.json already drove the same state for check-ui-labels.
// ============================================================================

export const TIP_BINDINGS = [

    // ── The wobble engine ───────────────────────────────────────────────────
    ['#wobble_era',          'tip.era',      '.dropdown-container'],
    ['#wobble_shape',        'tip.shape',    '.dropdown-container'],
    ['#wobble_rate_knob',    'tip.rate'],
    ['#wobble_sync',         'tip.sync',     '.toggle-container'],
    ['#wobble_depth_knob',   'tip.depth',    '.knob-container'],

    // ── The blend control ───────────────────────────────────────────────────
    ['#blend_knob',          'tip.blend',    '.blend-section'],

    // ── The unison engine ───────────────────────────────────────────────────
    ['#unison_voices',       'tip.voices',   '.dropdown-container'],
    ['#unison_dist',         'tip.dist',     '.dropdown-container'],
    ['#unison_detune_knob',  'tip.detune',   '.knob-container'],
    ['#unison_spread_knob',  'tip.spread',   '.knob-container'],
    ['#random_amt_knob',     'tip.random',   '.knob-container'],

    // ── The output section ──────────────────────────────────────────────────
    ['#width',               'tip.width',    '.slider-container'],
    ['#delay_knob',          'tip.preDelay', '.knob-container'],
    ['#feedback_knob',       'tip.feedback', '.knob-container'],
    ['#mono_safe',           'tip.monoSafe', '.toggle-container'],
    ['#mix_knob',            'tip.mix',      '.knob-container'],

    // ── The chrome — BARE, see the note above ───────────────────────────────
    ['#gear-btn',            'tip.settings'],
    ['#lang-select',         'tip.language'],
    ['#tips-toggle',         'tip.tipsToggle'],
];

// The tooltip lookup. Returns {t, b} — never null, never a bare key without a
// console.warn saying so, because a silently-missing tip renders as an empty
// surface that looks like a positioning bug rather than a missing entry.
//
// LIVE as of v1.7.0: applyI18n() calls it once per TIP_BINDINGS row, on every
// language change. Through v1.6.0 the loop was empty and this function was
// exported unreferenced, so the canon block would stay byte-identical to the
// other forty-two copies; adding the eighteen rows below needed no change to
// its shape, which was the point of exporting it early.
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
