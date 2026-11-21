/*
   This file is part of O-simpleDrumMachine, an Ouaricon Audio plugin.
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
// i18n.js — O-simpleDrumMachine interface copy: en / fr / zh-Hans (mockup v1)
//
// Copied to Source/ui/public/js/i18n.js in Stage 3. EXPORTS ONLY: a bare
// top-level statement here throws out of module evaluation and takes the whole
// page down (pattern_module_toplevel_init_tdz; check-i18n assertion 7).
//
// COPY IS textContent ON EVERY PATH, never innerHTML (check-i18n assertion 9):
// no string in this file may contain a less-than sign.
//
// en  — authored from parameter-spec.md and the v1 mockup's tooltip copy.
// fr  — MACHINE-DRAFTED against scripts/i18n-fr-glossary.js, reviewed: false.
// zh-Hans — MACHINE-DRAFTED against scripts/i18n-zh-glossary.js, reviewed: 'mt'.
//           Han/Latin spacing: NONE, everywhere (i18n-zh-lint Z4).
//
// Value readouts stay in English units in every language (D-03): `0.0 dB`,
// `1.00 kHz`. The one WORD readout (Decay "Full") is keyed ('ui.full').
// Sample names are DATA (a file name, or a GM kit name that DAW drum editors
// show in English) and are never translated.
//
// PARAMETERISED entries carry {token} placeholders. tr() / trLabel() resolve
// them; a token value that is itself a key resolves to that key's title.
// ============================================================================

export const LANGUAGES = ['en', 'fr', 'zh-Hans'];

// key -> { en: {t, b}, fr: {t, b, reviewed}, 'zh-Hans': {t, b, reviewed} }
//   t = tooltip title, b = tooltip body.
export const I18N = Object.freeze({

    // ── Settings popover ────────────────────────────────────────────────────
    'settings': {
        en: { t: 'Settings',
              b: 'Choose the language of the page and of this hover help, and whether the hover help appears at all.' },
        fr: { t: 'Réglages',
              b: 'Choisissez la langue de la page et de ces infobulles, et si les infobulles s’affichent ou non.',
              reviewed: false },
        'zh-Hans': { t: '设置',
              b: '选择页面和悬停帮助的语言，以及是否显示悬停帮助。',
              reviewed: 'mt' },
    },
    'lang-select': {
        en: { t: 'Language',
              b: 'The language of the labels on the page and of this hover help. Value readouts and sample names stay as they are.' },
        fr: { t: 'Langue',
              b: 'La langue des libellés de la page et de ces infobulles. Les valeurs affichées et les noms d’échantillons ne changent pas.',
              reviewed: false },
        'zh-Hans': { t: '语言',
              b: '页面标签和悬停帮助所用的语言。数值读数和采样名称保持不变。',
              reviewed: 'mt' },
    },
    'tips-toggle': {
        en: { t: 'Hover Help',
              b: 'Turns this hover help on and off. With it off, only the gear and this switch keep explaining themselves.' },
        fr: { t: 'Infobulles',
              b: 'Active ou désactive ces infobulles. Une fois désactivées, seuls l’engrenage et ce commutateur continuent de s’expliquer.',
              reviewed: false },
        'zh-Hans': { t: '悬停帮助',
              b: '打开或关闭悬停帮助。关闭后，只有齿轮按钮和这个开关仍会显示说明。',
              reviewed: 'mt' },
    },

    // ── Header ──────────────────────────────────────────────────────────────
    'midi-in': {
        en: { t: 'MIDI In',
              b: 'The last note this plugin received. A pad hit is just a MIDI note-on: the note number picks the pad, the velocity says how hard. Your DAW’s piano roll sends exactly these.' },
        fr: { t: 'Entrée MIDI',
              b: 'La dernière note reçue par le plugin. Frapper un pad n’est qu’un note-on MIDI : le numéro de note choisit le pad, la vélocité dit la force. Le piano roll de votre STAN envoie exactement cela.',
              reviewed: false },
        'zh-Hans': { t: 'MIDI输入',
              b: '本插件收到的最后一个音符。敲击打击垫就是一个MIDI note-on：音符编号决定哪个打击垫，力度决定多用力。DAW的钢琴卷帘发送的正是这些。',
              reviewed: 'mt' },
    },
    'knob-master_level': {
        en: { t: 'Master Level',
              b: 'The volume of everything the drum machine plays, after all 16 pads are mixed together. All the way down is silence.' },
        fr: { t: 'Niveau général',
              b: 'Le volume de tout ce que joue la boîte à rythmes, après le mélange des 16 pads. Tout en bas, c’est le silence.',
              reviewed: false },
        'zh-Hans': { t: '总控电平',
              b: '16个打击垫混合之后，整台鼓机的音量。调到最低即为静音。',
              reviewed: 'mt' },
    },

    // ── Pads (one entry, sixteen TIP_BINDINGS rows with static vars) ────────
    'pad-tile': {
        en: { t: 'Pad {pad} · Note {note} · {name}',
              b: 'MIDI note {note} ({name}) plays this pad. Click to select it and hear it; drag an audio file onto it to replace the sound. A MISSING badge means the sample could not be restored, and a 12 s cap badge means only the first 12 seconds were kept.' },
        fr: { t: 'Pad {pad} · Note {note} · {name}',
              b: 'La note MIDI {note} ({name}) joue ce pad. Cliquez pour le sélectionner et l’entendre ; glissez-y un fichier audio pour remplacer le son. Le badge MANQUANT signale un échantillon introuvable, le badge 12 s indique que seules les 12 premières secondes ont été gardées.',
              reviewed: false },
        'zh-Hans': { t: '打击垫{pad} · 音符{note} · {name}',
              b: 'MIDI音符{note}（{name}）触发这个打击垫。单击可选中并试听；把音频文件拖到上面即可替换声音。“缺失”标记表示采样无法恢复，“12秒上限”标记表示只保留了前12秒。',
              reviewed: 'mt' },
    },
    'vel-slider': {
        en: { t: 'Audition Velocity',
              b: 'How hard a mouse click or a computer key hits a pad (1–127). Your DAW sends its own velocity with every note; this only sets the mouse’s. Hold Shift while clicking for a half-strength hit.' },
        fr: { t: 'Vélocité d’écoute',
              b: 'La force avec laquelle un clic ou une touche du clavier frappe un pad (1 à 127). Votre STAN envoie sa propre vélocité avec chaque note ; ce réglage ne concerne que la souris. Maintenez Maj en cliquant pour une frappe à mi-force.',
              reviewed: false },
        'zh-Hans': { t: '试听力度',
              b: '用鼠标单击或电脑按键敲击打击垫时的力度（1–127）。DAW每个音符都会发送自己的力度；这里只设置鼠标的力度。单击时按住Shift可以半力度敲击。',
              reviewed: 'mt' },
    },

    // ── Editor ──────────────────────────────────────────────────────────────
    'btn-load': {
        en: { t: 'Load…',
              b: 'Choose an audio file (WAV, AIFF or FLAC) for the selected pad. You can also drag a file straight onto any pad, or onto the waveform.' },
        fr: { t: 'Charger…',
              b: 'Choisissez un fichier audio (WAV, AIFF ou FLAC) pour le pad sélectionné. Vous pouvez aussi glisser un fichier directement sur un pad, ou sur la forme d’onde.',
              reviewed: false },
        'zh-Hans': { t: '载入…',
              b: '为选中的打击垫选择一个音频文件（WAV、AIFF或FLAC）。也可以把文件直接拖到任意打击垫或波形上。',
              reviewed: 'mt' },
    },
    'wave-well': {
        en: { t: 'Waveform · Start',
              b: 'The selected pad’s sample, left to right in time. Pale is everything in the file; bright is what you will actually hear after Start and the envelope. Click or drag anywhere here to move the gold Start marker.' },
        fr: { t: 'Forme d’onde · Début',
              b: 'L’échantillon du pad sélectionné, de gauche à droite dans le temps. En pâle, tout le fichier ; en clair, ce que vous entendrez vraiment après le Début et l’enveloppe. Cliquez ou glissez n’importe où ici pour déplacer le repère doré du Début.',
              reviewed: false },
        'zh-Hans': { t: '波形 · 开始',
              b: '选中打击垫的采样，从左到右按时间排列。淡色是文件的全部内容；亮色是经过开始点和包络之后真正能听到的部分。在这里单击或拖动即可移动金色的开始标记。',
              reviewed: 'mt' },
    },
    'wave-reset': {
        en: { t: 'Restore factory sample',
              b: 'Put the original factory sample back on this pad.' },
        fr: { t: 'Restaurer l’échantillon d’usine',
              b: 'Remet l’échantillon d’usine d’origine sur ce pad.',
              reviewed: false },
        'zh-Hans': { t: '恢复出厂采样',
              b: '把原来的出厂采样放回这个打击垫。',
              reviewed: 'mt' },
    },

    // ── i. Sample ───────────────────────────────────────────────────────────
    'knob-start': {
        en: { t: 'Start',
              b: 'Where playback begins, as a % of the sample. Skip silence at the head, cut into the attack for a snappier hit, or pick one hit out of a longer loop. Same as dragging the gold marker on the waveform. Affects the next hit.' },
        fr: { t: 'Début',
              b: 'L’endroit où la lecture commence, en % de l’échantillon. Sautez le silence du début, entamez l’attaque pour une frappe plus sèche, ou isolez un coup dans une boucle plus longue. Comme glisser le repère doré sur la forme d’onde. Agit sur la frappe suivante.',
              reviewed: false },
        'zh-Hans': { t: '开始',
              b: '播放开始的位置，以采样长度的百分比表示。可以跳过开头的静音，切入起音让敲击更干脆，或者从较长的循环中挑出一击。与拖动波形上的金色标记相同。对下一次敲击生效。',
              reviewed: 'mt' },
    },
    'knob-tune': {
        en: { t: 'Tune',
              b: 'Pitch in semitones, made by playing the sample faster or slower. Like a record: higher also means shorter, lower means longer. Drags snap to whole semitones; hold Shift for fine steps.' },
        fr: { t: 'Accord',
              b: 'La hauteur en demi-tons, obtenue en lisant l’échantillon plus vite ou plus lentement. Comme un disque : plus aigu veut aussi dire plus court, plus grave plus long. Le glisser avance par demi-tons entiers ; maintenez Maj pour un réglage fin.',
              reviewed: false },
        'zh-Hans': { t: '调音',
              b: '以半音为单位的音高，通过加快或放慢采样播放实现。就像唱片：音调越高越短，越低越长。拖动时按整半音跳动；按住Shift可微调。',
              reviewed: 'mt' },
    },
    'toggle-reverse': {
        en: { t: 'Reverse',
              b: 'Plays the sample backwards. The waveform flips so you can see it; Start still counts from the left edge you see.' },
        fr: { t: 'Inversion',
              b: 'Joue l’échantillon à l’envers. La forme d’onde se retourne pour que vous le voyiez ; le Début se compte toujours depuis le bord gauche affiché.',
              reviewed: false },
        'zh-Hans': { t: '反向',
              b: '反向播放采样。波形会翻转，让你看得见；开始点仍然从你看到的左边缘算起。',
              reviewed: 'mt' },
    },

    // ── ii. Filter ──────────────────────────────────────────────────────────
    'seg-filter_type': {
        en: { t: 'Filter Type',
              b: 'Off lets the sound through untouched. LP (low-pass) keeps the lows and darkens the sound. HP (high-pass) keeps the highs and thins it out.' },
        fr: { t: 'Type de filtre',
              b: 'Aucun laisse passer le son intact. PB (passe-bas) garde les graves et assombrit le son. PH (passe-haut) garde les aigus et l’amincit.',
              reviewed: false },
        'zh-Hans': { t: '滤波器类型',
              b: '“关”让声音原样通过。低通（LP）保留低频，让声音变暗。高通（HP）保留高频，让声音变薄。',
              reviewed: 'mt' },
    },
    'knob-cutoff': {
        en: { t: 'Cutoff',
              b: 'The frequency where the filter starts working. Lower it with LP to muffle a hat; raise it with HP to take the boom out of a kick. It does nothing while the filter is Off.' },
        fr: { t: 'Coupure',
              b: 'La fréquence où le filtre commence à agir. Baissez-la en PB pour étouffer une charleston ; montez-la en PH pour ôter le grondement d’une grosse caisse. Sans effet quand le filtre est sur Aucun.',
              reviewed: false },
        'zh-Hans': { t: '截止',
              b: '滤波器开始起作用的频率。用低通把它调低可以让镲声变闷；用高通把它调高可以去掉底鼓的轰鸣。滤波器为“关”时不起作用。',
              reviewed: 'mt' },
    },
    'knob-reso': {
        en: { t: 'Resonance',
              b: 'Boosts the frequencies right at the cutoff, adding a ring or a whistle. A little adds character; a lot makes the filter sing.' },
        fr: { t: 'Résonance',
              b: 'Accentue les fréquences juste à la coupure, ce qui ajoute un tintement ou un sifflement. Un peu donne du caractère ; beaucoup fait chanter le filtre.',
              reviewed: false },
        'zh-Hans': { t: '共振',
              b: '提升截止频率附近的频率，带来鸣响或哨声。少量增加个性；大量会让滤波器“歌唱”。',
              reviewed: 'mt' },
    },

    // ── iii. Amp ────────────────────────────────────────────────────────────
    'knob-attack': {
        en: { t: 'Attack',
              b: 'How long the sound takes to fade in. 0 ms keeps the click of the hit; a few ms softens it. Watch the envelope’s rising edge on the waveform. Affects the next hit.' },
        fr: { t: 'Attaque',
              b: 'Le temps que met le son à apparaître. 0 ms garde le clic de la frappe ; quelques ms l’adoucissent. Observez le front montant de l’enveloppe sur la forme d’onde. Agit sur la frappe suivante.',
              reviewed: false },
        'zh-Hans': { t: '起音',
              b: '声音淡入所需的时间。0ms保留敲击的“咔嗒”声；几毫秒就能让它变柔和。留意波形上包络的上升沿。对下一次敲击生效。',
              reviewed: 'mt' },
    },
    'knob-decay': {
        en: { t: 'Decay',
              b: 'How long the sound takes to fade out. Shorten it to tighten a boomy kick or cut off a long tail. Turned all the way up it reads Full: the sample plays to its end with no fade. Affects the next hit.' },
        fr: { t: 'Déclin',
              b: 'Le temps que met le son à s’éteindre. Raccourcissez-le pour resserrer une grosse caisse trop ronde ou couper une longue queue. Tout en haut, il indique Entier : l’échantillon joue jusqu’au bout, sans fondu. Agit sur la frappe suivante.',
              reviewed: false },
        'zh-Hans': { t: '衰减',
              b: '声音淡出所需的时间。缩短它可以收紧轰鸣的底鼓或切掉长尾音。调到最大时显示“完整”：采样一直播放到结尾，没有淡出。对下一次敲击生效。',
              reviewed: 'mt' },
    },
    'knob-level': {
        en: { t: 'Level',
              b: 'This pad’s volume in the mix, in decibels. 0 dB plays the sample as loud as it is; all the way down is silence.' },
        fr: { t: 'Niveau',
              b: 'Le volume de ce pad dans le mélange, en décibels. 0 dB joue l’échantillon tel quel ; tout en bas, c’est le silence.',
              reviewed: false },
        'zh-Hans': { t: '电平',
              b: '这个打击垫在混音中的音量，单位为分贝。0dB按采样原有响度播放；调到最低即为静音。',
              reviewed: 'mt' },
    },
    'knob-pan': {
        en: { t: 'Pan',
              b: 'Where this pad sits between the left and right speakers. C is the centre.' },
        fr: { t: 'Pano',
              b: 'La place de ce pad entre les haut-parleurs gauche et droit. C correspond au centre.',
              reviewed: false },
        'zh-Hans': { t: '声像',
              b: '这个打击垫在左右扬声器之间的位置。C表示居中。',
              reviewed: 'mt' },
    },
    'knob-velsens': {
        en: { t: 'Velocity Sensitivity',
              b: 'How much a soft or hard hit changes the volume. At 0 % every hit plays at full level. At 100 % soft notes are much quieter than hard ones. Affects the next hit.' },
        fr: { t: 'Sensibilité à la vélocité',
              b: 'À quel point une frappe douce ou forte change le volume. À 0 %, chaque frappe joue à plein niveau. À 100 %, les notes douces sont bien plus faibles que les fortes. Agit sur la frappe suivante.',
              reviewed: false },
        'zh-Hans': { t: '力度灵敏度',
              b: '轻敲和重敲对音量的影响有多大。0%时每次敲击都是满电平。100%时轻音比重音小得多。对下一次敲击生效。',
              reviewed: 'mt' },
    },

    // ── iv. Choke ───────────────────────────────────────────────────────────
    'seg-choke': {
        en: { t: 'Choke Group',
              b: 'Pads in the same group cut each other off. Closed, pedal and open hat share group 1, so the closed hat stops the open hat ringing, like a real hi-hat. Off means this pad is never cut by another.' },
        fr: { t: 'Groupe d’étouffement',
              b: 'Les pads d’un même groupe se coupent l’un l’autre. Les charlestons fermée, au pied et ouverte partagent le groupe 1 : la fermée arrête la résonance de l’ouverte, comme une vraie charleston. Aucun signifie que ce pad n’est jamais coupé par un autre.',
              reviewed: false },
        'zh-Hans': { t: '切断组',
              b: '同一组里的打击垫会互相切断。闭镲、踩镲和开镲共用第1组，所以闭镲会止住开镲的余音，就像真正的踩镲。“关”表示这个打击垫不会被其他打击垫切断。',
              reviewed: 'mt' },
    },
});

// key -> { en: {t}, fr: {t, reviewed}, 'zh-Hans': {t, reviewed} }  — visible captions.
export const LABELS = Object.freeze({

    // ── Header ──────────────────────────────────────────────────────────────
    'label.subtitle':   { en: { t: 'Sample Pad Drum Machine · A Field Guide' },
                          fr: { t: 'Boîte à rythmes à pads · Guide de terrain', reviewed: false },
                          'zh-Hans': { t: '采样打击垫鼓机 · 实地指南', reviewed: 'mt' } },
    'label.midiIn':     { en: { t: 'MIDI in' },
                          fr: { t: 'Entrée MIDI', reviewed: false },
                          'zh-Hans': { t: 'MIDI输入', reviewed: 'mt' } },
    'ui.midiWaiting':   { en: { t: '— waiting —' },
                          fr: { t: '— en attente —', reviewed: false },
                          'zh-Hans': { t: '— 等待中 —', reviewed: 'mt' } },
    'ui.midiNote':      { en: { t: '{note} · {name} · vel {vel}' },
                          fr: { t: '{note} · {name} · vél. {vel}', reviewed: false },
                          'zh-Hans': { t: '{note} · {name} · 力度{vel}', reviewed: 'mt' } },
    'label.master':     { en: { t: 'Master' },
                          fr: { t: 'Général', reviewed: false },
                          'zh-Hans': { t: '总控', reviewed: 'mt' } },

    // ── Settings popover ────────────────────────────────────────────────────
    'label.hoverHelp':  { en: { t: 'Hover help' },
                          fr: { t: 'Infobulles', reviewed: false },
                          'zh-Hans': { t: '悬停帮助', reviewed: 'mt' } },
    'ui.on':            { en: { t: 'On' },  fr: { t: 'Marche', reviewed: false }, 'zh-Hans': { t: '开', reviewed: 'mt' } },
    'ui.off':           { en: { t: 'Off' }, fr: { t: 'Arrêt',  reviewed: false }, 'zh-Hans': { t: '关', reviewed: 'mt' } },
    'aria.langSelect':  { en: { t: 'Interface language' },
                          fr: { t: 'Langue de l’interface', reviewed: false },
                          'zh-Hans': { t: '界面语言', reviewed: 'mt' } },
    'aria.helpToggle':  { en: { t: 'Toggle hover help' },
                          fr: { t: 'Activer ou désactiver les infobulles', reviewed: false },
                          'zh-Hans': { t: '开关悬停帮助', reviewed: 'mt' } },

    // ── Pads column ─────────────────────────────────────────────────────────
    'label.pads':       { en: { t: 'Pads' },
                          fr: { t: 'Pads', reviewed: false, sameAsEn: true },
                          'zh-Hans': { t: '打击垫', reviewed: 'mt' } },
    'label.padsHint':   { en: { t: 'each pad answers one MIDI note' },
                          fr: { t: 'chaque pad répond à une note MIDI', reviewed: false },
                          'zh-Hans': { t: '每个打击垫对应一个MIDI音符', reviewed: 'mt' } },
    'label.notesRange': { en: { t: 'notes 36–51' },
                          fr: { t: 'notes 36 à 51', reviewed: false },
                          'zh-Hans': { t: '音符36–51', reviewed: 'mt' } },
    'label.dropToLoad': { en: { t: 'Drop to load' },
                          fr: { t: 'Déposer pour charger', reviewed: false },
                          'zh-Hans': { t: '松开即载入', reviewed: 'mt' } },
    'ui.dropPadNote':   { en: { t: 'pad {pad} · note {note}' },
                          fr: { t: 'pad {pad} · note {note}', reviewed: false, sameAsEn: true },
                          'zh-Hans': { t: '打击垫{pad} · 音符{note}', reviewed: 'mt' } },
    'ui.badgeMissing':  { en: { t: 'missing' },
                          fr: { t: 'manquant', reviewed: false },
                          'zh-Hans': { t: '缺失', reviewed: 'mt' } },
    'ui.badgeCap':      { en: { t: '12 s cap' },
                          fr: { t: '12 s max', reviewed: false },
                          'zh-Hans': { t: '12秒上限', reviewed: 'mt' } },
    'ui.loading':       { en: { t: 'loading…' },
                          fr: { t: 'chargement…', reviewed: false },
                          'zh-Hans': { t: '载入中…', reviewed: 'mt' } },
    'ui.emptyPad':      { en: { t: 'empty' },
                          fr: { t: 'vide', reviewed: false },
                          'zh-Hans': { t: '空', reviewed: 'mt' } },
    'label.auditionVelocity': { en: { t: 'Audition velocity' },
                          fr: { t: 'Vélocité d’écoute', reviewed: false },
                          'zh-Hans': { t: '试听力度', reviewed: 'mt' } },
    'label.keysHint':   { en: { t: 'keys 1–4 · Q–R · A–F · Z–V' },
                          fr: { t: 'touches 1–4 · Q–R · A–F · Z–V', reviewed: false },
                          'zh-Hans': { t: '按键1–4 · Q–R · A–F · Z–V', reviewed: 'mt' } },

    // ── Editor head ─────────────────────────────────────────────────────────
    'ui.padPill':       { en: { t: 'Pad {pad} · Note {note} · {name}' },
                          fr: { t: 'Pad {pad} · Note {note} · {name}', reviewed: false, sameAsEn: true },
                          'zh-Hans': { t: '打击垫{pad} · 音符{note} · {name}', reviewed: 'mt' } },
    'label.dropHint':   { en: { t: 'or drag a WAV onto any pad' },
                          fr: { t: 'ou glissez un WAV sur un pad', reviewed: false },
                          'zh-Hans': { t: '或把WAV拖到任意打击垫上', reviewed: 'mt' } },
    'label.load':       { en: { t: 'Load…' },
                          fr: { t: 'Charger…', reviewed: false },
                          'zh-Hans': { t: '载入…', reviewed: 'mt' } },

    // ── Waveform overlays and legend ────────────────────────────────────────
    'ui.startTab':      { en: { t: 'START {v}' },
                          fr: { t: 'DÉBUT {v}', reviewed: false },
                          'zh-Hans': { t: '开始{v}', reviewed: 'mt' } },
    'ui.envA':          { en: { t: 'A {v}' },
                          fr: { t: 'A {v}', reviewed: false, sameAsEn: true },
                          'zh-Hans': { t: '起音{v}', reviewed: 'mt' } },
    'ui.envD':          { en: { t: 'D {v} · silent' },
                          fr: { t: 'D {v} · silence', reviewed: false },
                          'zh-Hans': { t: '衰减{v} · 静音', reviewed: 'mt' } },
    'ui.envDFull':      { en: { t: 'D Full — plays to the end' },
                          fr: { t: 'D Entier — joue jusqu’au bout', reviewed: false },
                          'zh-Hans': { t: '衰减完整 — 播放到结尾', reviewed: 'mt' } },
    'ui.waveLoading':   { en: { t: 'Loading…' },
                          fr: { t: 'Chargement…', reviewed: false },
                          'zh-Hans': { t: '载入中…', reviewed: 'mt' } },
    'ui.waveMissingTitle': { en: { t: 'Sample not found' },
                          fr: { t: 'Échantillon introuvable', reviewed: false },
                          'zh-Hans': { t: '找不到采样', reviewed: 'mt' } },
    'ui.waveMissingBody': { en: { t: '{name} could not be restored with this project. Drag it onto the pad again, or press Load… to find it.' },
                          fr: { t: '{name} n’a pas pu être restauré avec ce projet. Glissez-le de nouveau sur le pad, ou appuyez sur Charger… pour le retrouver.', reviewed: false },
                          'zh-Hans': { t: '{name}无法随本项目恢复。请再次把它拖到打击垫上，或按“载入…”找到它。', reviewed: 'mt' } },
    'ui.waveRestoreFactory': { en: { t: 'Restore factory sample' },
                          fr: { t: 'Restaurer l’échantillon d’usine', reviewed: false },
                          'zh-Hans': { t: '恢复出厂采样', reviewed: 'mt' } },
    'ui.waveEmpty':     { en: { t: 'No sample on this pad yet. Drag an audio file here, or press Load….' },
                          fr: { t: 'Aucun échantillon sur ce pad pour l’instant. Glissez un fichier audio ici, ou appuyez sur Charger….', reviewed: false },
                          'zh-Hans': { t: '这个打击垫还没有采样。把音频文件拖到这里，或按“载入…”。', reviewed: 'mt' } },
    'label.legendFile': { en: { t: 'in the file' },
                          fr: { t: 'dans le fichier', reviewed: false },
                          'zh-Hans': { t: '文件内容', reviewed: 'mt' } },
    'label.legendHear': { en: { t: 'what you hear' },
                          fr: { t: 'ce que vous entendez', reviewed: false },
                          'zh-Hans': { t: '实际听到', reviewed: 'mt' } },
    'label.legendEnv':  { en: { t: 'envelope' },
                          fr: { t: 'enveloppe', reviewed: false },
                          'zh-Hans': { t: '包络', reviewed: 'mt' } },
    'label.legendStart': { en: { t: 'start' },
                          fr: { t: 'début', reviewed: false },
                          'zh-Hans': { t: '开始', reviewed: 'mt' } },
    'ui.waveReadout':   { en: { t: 'sample {len} · you hear {hear}' },
                          fr: { t: 'échantillon {len} · entendu {hear}', reviewed: false },
                          'zh-Hans': { t: '采样{len} · 听到{hear}', reviewed: 'mt' } },
    'ui.waveReadoutRev': { en: { t: 'sample {len} · you hear {hear} · reversed' },
                          fr: { t: 'échantillon {len} · entendu {hear} · inversé', reviewed: false },
                          'zh-Hans': { t: '采样{len} · 听到{hear} · 反向', reviewed: 'mt' } },
    'ui.noAudio':       { en: { t: 'no audio' },
                          fr: { t: 'pas d’audio', reviewed: false },
                          'zh-Hans': { t: '无音频', reviewed: 'mt' } },

    // ── Rack: group titles ──────────────────────────────────────────────────
    'label.groupSample': { en: { t: 'Sample' },
                          fr: { t: 'Échantillon', reviewed: false },
                          'zh-Hans': { t: '采样', reviewed: 'mt' } },
    'label.groupFilter': { en: { t: 'Filter' },
                          fr: { t: 'Filtre', reviewed: false },
                          'zh-Hans': { t: '滤波器', reviewed: 'mt' } },
    'label.groupAmp':   { en: { t: 'Amp' },
                          fr: { t: 'Ampli', reviewed: false },
                          'zh-Hans': { t: '放大器', reviewed: 'mt' } },
    'label.groupChoke': { en: { t: 'Choke' },
                          fr: { t: 'Étouffement', reviewed: false },
                          'zh-Hans': { t: '切断', reviewed: 'mt' } },
    'label.ampAside':   { en: { t: 'envelope drawn on the waveform' },
                          fr: { t: 'enveloppe tracée sur l’onde', reviewed: false },
                          'zh-Hans': { t: '包络画在波形上', reviewed: 'mt' } },

    // ── Rack: knob and control captions ─────────────────────────────────────
    'label.start':      { en: { t: 'Start' },   fr: { t: 'Début',   reviewed: false }, 'zh-Hans': { t: '开始', reviewed: 'mt' } },
    'label.tune':       { en: { t: 'Tune' },    fr: { t: 'Accord',  reviewed: false }, 'zh-Hans': { t: '调音', reviewed: 'mt' } },
    'label.reverse':    { en: { t: 'Reverse' }, fr: { t: 'Inversion', reviewed: false }, 'zh-Hans': { t: '反向', reviewed: 'mt' } },
    'ui.forwards':      { en: { t: 'forwards' },  fr: { t: 'à l’endroit', reviewed: false }, 'zh-Hans': { t: '正向', reviewed: 'mt' } },
    'ui.backwards':     { en: { t: 'backwards' }, fr: { t: 'à l’envers',  reviewed: false }, 'zh-Hans': { t: '反向播放', reviewed: 'mt' } },
    'label.cutoff':     { en: { t: 'Cutoff' },  fr: { t: 'Coupure', reviewed: false }, 'zh-Hans': { t: '截止', reviewed: 'mt' } },
    'label.reso':       { en: { t: 'Reso' },    fr: { t: 'Réso',    reviewed: false }, 'zh-Hans': { t: '共振', reviewed: 'mt' } },
    'label.attack':     { en: { t: 'Attack' },  fr: { t: 'Attaque', reviewed: false }, 'zh-Hans': { t: '起音', reviewed: 'mt' } },
    'label.decay':      { en: { t: 'Decay' },   fr: { t: 'Déclin',  reviewed: false }, 'zh-Hans': { t: '衰减', reviewed: 'mt' } },
    'label.level':      { en: { t: 'Level' },   fr: { t: 'Niveau',  reviewed: false }, 'zh-Hans': { t: '电平', reviewed: 'mt' } },
    'label.pan':        { en: { t: 'Pan' },     fr: { t: 'Pano',    reviewed: false }, 'zh-Hans': { t: '声像', reviewed: 'mt' } },
    'label.velsens':    { en: { t: 'Vel Sens' }, fr: { t: 'Sens. vél.', reviewed: false }, 'zh-Hans': { t: '力度灵敏', reviewed: 'mt' } },
    'ui.full':          { en: { t: 'Full' },    fr: { t: 'Entier',  reviewed: false }, 'zh-Hans': { t: '完整', reviewed: 'mt' } },

    // ── Segmented choices (Filter Type, Choke) ──────────────────────────────
    'opt.filterType.off': { en: { t: 'Off' }, fr: { t: 'Aucun', reviewed: false }, 'zh-Hans': { t: '关', reviewed: 'mt' } },
    'opt.filterType.lp':  { en: { t: 'LP' },  fr: { t: 'PB',    reviewed: false }, 'zh-Hans': { t: '低通', reviewed: 'mt' } },
    'opt.filterType.hp':  { en: { t: 'HP' },  fr: { t: 'PH',    reviewed: false }, 'zh-Hans': { t: '高通', reviewed: 'mt' } },
    'opt.choke.off':      { en: { t: 'Off' }, fr: { t: 'Aucun', reviewed: false }, 'zh-Hans': { t: '关', reviewed: 'mt' } },

    'ui.filterCapOff':  { en: { t: 'Off — the sound passes through untouched' },
                          fr: { t: 'Aucun — le son passe intact', reviewed: false },
                          'zh-Hans': { t: '关 — 声音原样通过', reviewed: 'mt' } },
    'ui.filterCapLp':   { en: { t: 'LP — keeps the lows, darkens the sound' },
                          fr: { t: 'PB — garde les graves, assombrit le son', reviewed: false },
                          'zh-Hans': { t: '低通 — 保留低频，声音变暗', reviewed: 'mt' } },
    'ui.filterCapHp':   { en: { t: 'HP — keeps the highs, thins the sound' },
                          fr: { t: 'PH — garde les aigus, amincit le son', reviewed: false },
                          'zh-Hans': { t: '高通 — 保留高频，声音变薄', reviewed: 'mt' } },
    'ui.chokeCapOff':   { en: { t: 'Never cut off by another pad' },
                          fr: { t: 'Jamais coupé par un autre pad', reviewed: false },
                          'zh-Hans': { t: '不会被其他打击垫切断', reviewed: 'mt' } },
    'ui.chokeCapAlone': { en: { t: 'Alone in group {g} — add another pad to it' },
                          fr: { t: 'Seul dans le groupe {g} — ajoutez-y un autre pad', reviewed: false },
                          'zh-Hans': { t: '第{g}组只有它 — 再加一个打击垫', reviewed: 'mt' } },
    'ui.chokeCapOne':   { en: { t: 'Cuts and is cut by pad {list}' },
                          fr: { t: 'Coupe le pad {list} et est coupé par lui', reviewed: false },
                          'zh-Hans': { t: '与打击垫{list}互相切断', reviewed: 'mt' } },
    'ui.chokeCapMany':  { en: { t: 'Cuts and is cut by pads {list}' },
                          fr: { t: 'Coupe les pads {list} et est coupé par eux', reviewed: false },
                          'zh-Hans': { t: '与打击垫{list}互相切断', reviewed: 'mt' } },

    // ── Toasts (drop / load feedback) ───────────────────────────────────────
    'ui.toastLoading':  { en: { t: 'Loading {name}…' },
                          fr: { t: 'Chargement de {name}…', reviewed: false },
                          'zh-Hans': { t: '正在载入 {name}…', reviewed: 'mt' } },
    'ui.toastSingleFile': { en: { t: 'Drop one audio file onto a pad or the waveform' },
                          fr: { t: 'Déposez un seul fichier audio sur un pad ou sur l’onde', reviewed: false },
                          'zh-Hans': { t: '请把单个音频文件拖到打击垫或波形上', reviewed: 'mt' } },
    'ui.toastNotAudio': { en: { t: 'That file is not audio (WAV, AIFF or FLAC)' },
                          fr: { t: 'Ce fichier n’est pas de l’audio (WAV, AIFF ou FLAC)', reviewed: false },
                          'zh-Hans': { t: '该文件不是音频（WAV、AIFF或FLAC）', reviewed: 'mt' } },
    'ui.toastTransferFailed': { en: { t: 'The file could not be handed to the plugin' },
                          fr: { t: 'Le fichier n’a pas pu être transmis au plugin', reviewed: false },
                          'zh-Hans': { t: '文件无法传给插件', reviewed: 'mt' } },
    'ui.toastLoadFailed': { en: { t: 'Could not read {name} as audio' },
                          fr: { t: 'Impossible de charger {name} comme de l’audio', reviewed: false },
                          'zh-Hans': { t: '无法把{name}读取为音频', reviewed: 'mt' } },
    'ui.toastTruncated': { en: { t: '{name} is longer than 12 s; the first 12 s were kept' },
                          fr: { t: '{name} dure plus de 12 s ; les 12 premières secondes ont été gardées', reviewed: false },
                          'zh-Hans': { t: '{name}超过12秒，只保留了前12秒', reviewed: 'mt' } },
});

// Reasoned exclusions, never silence. [text, reason] or [text, reason, scope].
export const I18N_EXEMPT = [
    ['O – simple', 'half of the product name O–simpleDrumMachine; a product name is never translated'],
    ['DrumMachine', 'the italic half of the product name O–simpleDrumMachine, in .title-accent', '.title-accent'],
    ['i.',   'group numeral (italic roman), part of the field-guide typography, not a word', '.gnum'],
    ['ii.',  'group numeral (italic roman), part of the field-guide typography, not a word', '.gnum'],
    ['iii.', 'group numeral (italic roman), part of the field-guide typography, not a word', '.gnum'],
    ['iv.',  'group numeral (italic roman), part of the field-guide typography, not a word', '.gnum'],
];

// [selector, key, wrapper, vars] — one row per tooltip anchor.
export const TIP_BINDINGS = [
    ['#gear-btn',            'settings'],
    ['#lang-select',         'lang-select'],
    ['#tips-toggle',         'tips-toggle'],

    ['#midi-in',             'midi-in'],
    ['#knob-master_level',   'knob-master_level'],

    ['#pad-1',  'pad-tile', null, { pad: '1',  note: '36', name: 'C1' }],
    ['#pad-2',  'pad-tile', null, { pad: '2',  note: '37', name: 'C#1' }],
    ['#pad-3',  'pad-tile', null, { pad: '3',  note: '38', name: 'D1' }],
    ['#pad-4',  'pad-tile', null, { pad: '4',  note: '39', name: 'D#1' }],
    ['#pad-5',  'pad-tile', null, { pad: '5',  note: '40', name: 'E1' }],
    ['#pad-6',  'pad-tile', null, { pad: '6',  note: '41', name: 'F1' }],
    ['#pad-7',  'pad-tile', null, { pad: '7',  note: '42', name: 'F#1' }],
    ['#pad-8',  'pad-tile', null, { pad: '8',  note: '43', name: 'G1' }],
    ['#pad-9',  'pad-tile', null, { pad: '9',  note: '44', name: 'G#1' }],
    ['#pad-10', 'pad-tile', null, { pad: '10', note: '45', name: 'A1' }],
    ['#pad-11', 'pad-tile', null, { pad: '11', note: '46', name: 'A#1' }],
    ['#pad-12', 'pad-tile', null, { pad: '12', note: '47', name: 'B1' }],
    ['#pad-13', 'pad-tile', null, { pad: '13', note: '48', name: 'C2' }],
    ['#pad-14', 'pad-tile', null, { pad: '14', note: '49', name: 'C#2' }],
    ['#pad-15', 'pad-tile', null, { pad: '15', note: '50', name: 'D2' }],
    ['#pad-16', 'pad-tile', null, { pad: '16', note: '51', name: 'D#2' }],
    ['#vel-slider',          'vel-slider'],

    ['#btn-load',            'btn-load'],
    ['#wave-well',           'wave-well'],
    ['#wave-reset',          'wave-reset'],

    ['#knob-start',          'knob-start'],
    ['#knob-tune',           'knob-tune'],
    ['#toggle-reverse',      'toggle-reverse'],

    ['#seg-filter_type',     'seg-filter_type'],
    ['#knob-cutoff',         'knob-cutoff'],
    ['#knob-reso',           'knob-reso'],

    ['#knob-attack',         'knob-attack'],
    ['#knob-decay',          'knob-decay'],
    ['#knob-level',          'knob-level'],
    ['#knob-pan',            'knob-pan'],
    ['#knob-velsens',        'knob-velsens'],

    ['#seg-choke',           'seg-choke'],
];

// Copied unchanged from O-ReverseDelay's committed js/i18n.js.
export function tr(key, lang, vars) {
    const entry = I18N[key];
    if (!entry) { console.warn(`i18n: missing key ${key}`); return { t: key, b: '' }; }
    const s = entry[lang] || entry.en;

    // A var VALUE that is itself an I18N key resolves to that key's localized
    // title; anything else is used literally. O-ReverseDelay needs neither arm
    // today, but the resolving arm is what lets a plugin compose a localized
    // name into a tip without pinning TIP_BINDINGS — which is static data
    // evaluated once — to the load-time language. The canon is one shape across
    // all 43 plugins; this function is not trimmed per plugin.
    const resolve = (v) => {
        const nested = I18N[v];
        return nested ? String((nested[lang] || nested.en).t) : String(v);
    };

    const sub = (v) => vars
        ? String(v).replace(/\{(\w+)\}/g, (m, n) => (n in vars ? resolve(vars[n]) : m))
        : String(v);

    return { t: sub(s.t), b: sub(s.b) };
}
