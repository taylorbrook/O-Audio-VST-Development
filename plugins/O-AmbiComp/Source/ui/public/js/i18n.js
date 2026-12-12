/*
   This file is part of O-AmbiComp, an Ouaricon Audio plugin.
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
/*
  ==============================================================================

    O-AmbiComp - label and tooltip table (en / fr / zh-Hans)
    From mockup v1 (finalised 2026-12-10), .planning/mockups/v1-i18n.js.

    Exports only: LANGUAGES, I18N, LABELS, I18N_EXEMPT, TIP_BINDINGS, tr.
    Inert data: no DOM access, no innerHTML, no markup in any string.

    REVIEW STATE. Every French entry is `reviewed: true`: the 96 entries were
    read by the user from a review sheet in the Stage 4 verify session
    (2026-12-11) and accepted without a change. Every Chinese entry is
    `reviewed: 'mt'`: machine drafts, accepted by the user on 2026-12-10
    as a start. The faces follow scripts/i18n-fr-glossary.js and
    scripts/i18n-zh-glossary.js (Stage 3 T6 rows): Lookahead is 前瞻, Bypass
    旁通, GR 增益衰减.

    FACES FIXED AT FINALISATION (user approval notes):
      label.bypass      fr "Contour." / zh "旁通": the suite's reviewed face
                        (O-MultiBandCompressor label.bypass, reviewed: true /
                        'bt'; glossary roots contournement / 旁通). O-Comp, the
                        named source, has no bypass toggle.
      label.autoMakeup  fr "Comp. auto": the caption box is its 66 px column
                        and no wider. "Compens. auto" measures 72 px and
                        overhung in the test page. Carried as a termNote
                        (the glossary faces are compensation auto /
                        compens. auto); the tooltip title is the root.

    Tooltip TITLE = the caption the user is reading. Bodies carry no ranges:
    the readout shows the value, and the range lives in C++ only.

    Stage 3 T16 (0.7.0): the 19 control tips audited against Source/dsp and
    research/ARCHITECTURE.md, and tips added for the four meter columns, the
    two displays and the header readout line. The preset bar has aria names
    and no hover tips, as in O-Comp and O-ReverseDelay.

  ==============================================================================
*/

export const LANGUAGES = ['en', 'fr', 'zh-Hans'];

// key -> { en: {t, b}, fr: {t, b, reviewed}, 'zh-Hans': {t, b, reviewed} }
//   t = tooltip title, b = tooltip body.
export const I18N = Object.freeze({

    // ── Settings popover ────────────────────────────────────────────────────
    'settings': {
        en: { t: 'Settings',
              b: 'Interface language and hover help.' },
        fr: { t: 'Réglages',
              b: 'Langue de l’interface et infobulles.', reviewed: true },
        'zh-Hans': { t: '设置',
              b: '界面语言与悬停帮助。', reviewed: 'mt' },
    },
    'lang-select': {
        en: { t: 'Interface language',
              b: 'The language of the captions and of hover help. Parameter names shown by the host stay in English.' },
        fr: { t: 'Langue de l’interface',
              b: 'La langue des légendes et des infobulles. Les noms de paramètres affichés par l’hôte restent en anglais.', reviewed: true },
        'zh-Hans': { t: '界面语言',
              b: '标签与悬停帮助所用的语言。宿主显示的参数名称保持英文。', reviewed: 'mt' },
    },
    'tips-toggle': {
        en: { t: 'Hover help',
              b: 'Shows or hides these descriptions when the pointer rests on a control.' },
        fr: { t: 'Infobulles',
              b: 'Affiche ou masque ces descriptions lorsque le pointeur s’arrête sur une commande.', reviewed: true },
        'zh-Hans': { t: '悬停帮助',
              b: '指针停留在控件上时，显示或隐藏这些说明。', reviewed: 'mt' },
    },

    // ── Compressor ──────────────────────────────────────────────────────────
    'tip.threshold': {
        en: { t: 'Threshold',
              b: 'Level above which the compressor reduces gain. It is read on the sound-field level: 0 dB is one full-scale plane wave.' },
        fr: { t: 'Seuil',
              b: 'Niveau au-dessus duquel le compresseur réduit le gain. Il se lit sur le niveau du champ sonore : 0 dB correspond à une onde plane à pleine échelle.', reviewed: true },
        'zh-Hans': { t: '阈值',
              b: '超过此电平时压缩器开始降低增益。按声场电平计量：0 dB 相当于一个满刻度平面波。', reviewed: 'mt' },
    },
    'tip.ratio': {
        en: { t: 'Ratio',
              b: 'How strongly the level above the threshold is reduced. The same gain is applied to every channel, so the spatial image does not move.' },
        fr: { t: 'Ratio',
              b: 'Force de la réduction appliquée au niveau qui dépasse le seuil. Le même gain s’applique à tous les canaux, si bien que l’image spatiale ne bouge pas.', reviewed: true },
        'zh-Hans': { t: '比率',
              b: '对超过阈值的电平的压缩强度。所有声道使用相同的增益，因此空间声像不会移动。', reviewed: 'mt' },
    },
    'tip.attack': {
        en: { t: 'Attack',
              b: 'Time the compressor takes to react when the level rises.' },
        fr: { t: 'Attaque',
              b: 'Temps que met le compresseur à réagir quand le niveau monte.', reviewed: true },
        'zh-Hans': { t: '起音',
              b: '电平上升时压缩器作出反应所需的时间。', reviewed: 'mt' },
    },
    'tip.release': {
        en: { t: 'Release',
              b: 'Time the compressor takes to let go when the level falls.' },
        fr: { t: 'Relâchement',
              b: 'Temps que met le compresseur à relâcher quand le niveau redescend.', reviewed: true },
        'zh-Hans': { t: '释音',
              b: '电平下降时压缩器恢复增益所需的时间。', reviewed: 'mt' },
    },
    'tip.knee': {
        en: { t: 'Knee',
              b: 'Width of the band around the threshold in which the ratio comes in gradually. At zero the knee is hard.' },
        fr: { t: 'Coude',
              b: 'Largeur de la bande autour du seuil dans laquelle le ratio s’installe progressivement. À zéro, le coude est dur.', reviewed: true },
        'zh-Hans': { t: '拐点',
              b: '阈值附近比率逐渐生效的范围宽度。为零时是硬拐点。', reviewed: 'mt' },
    },
    'tip.makeup': {
        en: { t: 'Makeup',
              b: 'Gain applied to the compressed signal, the same on every channel, ahead of the limiter. It adds to Auto Makeup.' },
        fr: { t: 'Compensation',
              b: 'Gain appliqué au signal compressé, identique sur tous les canaux, avant le limiteur. Il s’ajoute à la compensation automatique.', reviewed: true },
        'zh-Hans': { t: '补偿',
              b: '施加在压缩后信号上的增益，所有声道相同，位于限制器之前。它与自动补偿叠加。', reviewed: 'mt' },
    },
    'tip.autoMakeup': {
        en: { t: 'Auto Makeup',
              b: 'Adds a makeup gain worked out from the threshold and the ratio.' },
        fr: { t: 'Compensation auto',
              b: 'Ajoute un gain de compensation calculé à partir du seuil et du ratio.', reviewed: true },
        'zh-Hans': { t: '自动补偿',
              b: '根据阈值和比率自动加入补偿增益。', reviewed: 'mt' },
    },
    'tip.mix': {
        en: { t: 'Mix',
              b: 'Balance between the uncompressed and the compressed signal, for parallel compression. Both share one delay, so they stay aligned on every channel. Makeup acts on the compressed part only.' },
        fr: { t: 'Mix',
              b: 'Équilibre entre le signal non compressé et le signal compressé, pour la compression parallèle. Les deux partagent le même retard et restent donc alignés sur tous les canaux. La compensation n’agit que sur la part compressée.', reviewed: true },
        'zh-Hans': { t: '混合',
              b: '未压缩信号与压缩信号之间的比例，用于并联压缩。两者共用同一延时，因此在所有声道上保持对齐。补偿只作用于压缩部分。', reviewed: 'mt' },
    },

    // ── Detector / sidechain ────────────────────────────────────────────────
    'tip.detectorSource': {
        en: { t: 'Source',
              b: 'What the detector measures. Field energy uses every channel up to the detector order and reads the same when the scene is rotated. Omni (W) uses the W channel only and overrides Order.' },
        fr: { t: 'Source',
              b: 'Ce que mesure le détecteur. Énergie du champ utilise tous les canaux jusqu’à l’ordre du détecteur et donne la même lecture quand la scène tourne. Omni (W) n’utilise que le canal W et l’emporte sur Ordre.', reviewed: true },
        'zh-Hans': { t: '源',
              b: '检测器所测量的信号。声场能量使用检测器阶数以内的所有声道，旋转声场时读数不变。全向 (W) 只使用 W 声道，并优先于阶数设置。', reviewed: 'mt' },
    },
    'tip.detectorMode': {
        en: { t: 'Mode',
              b: 'RMS follows the level averaged over about 10 ms. Peak follows the instantaneous level.' },
        fr: { t: 'Mode',
              b: 'RMS suit le niveau moyenné sur environ 10 ms. Peak suit le niveau instantané.', reviewed: true },
        'zh-Hans': { t: '模式',
              b: 'RMS 跟随约 10 ms 内的平均电平，Peak 跟随瞬时电平。', reviewed: 'mt' },
    },
    'tip.detectorOrder': {
        en: { t: 'Order',
              b: 'Highest ambisonic order that feeds the detector. Auto uses the track order. A choice above the track order is held to it, and the header then shows the order in use. The audio itself is never truncated.' },
        fr: { t: 'Ordre',
              b: 'Ordre ambisonique le plus élevé qui alimente le détecteur. Auto prend l’ordre de la piste. Un choix supérieur à l’ordre de la piste y est ramené, et l’en-tête indique alors l’ordre utilisé. Le signal audio lui-même n’est jamais tronqué.', reviewed: true },
        'zh-Hans': { t: '阶数',
              b: '驱动检测器的最高 Ambisonics 阶数。Auto 使用轨道阶数。选择高于轨道阶数时按轨道阶数处理，此时顶栏会显示实际使用的阶数。音频本身不会被截断。', reviewed: 'mt' },
    },
    'tip.scHpf': {
        en: { t: 'SC HPF',
              b: 'High-pass filter on the detector signal only, 12 dB per octave, so that low frequencies drive the compressor less. Fully down, it is off.' },
        fr: { t: 'SC PH',
              b: 'Filtre passe-haut de 12 dB par octave, sur le signal du détecteur seulement, pour que les basses fréquences agissent moins sur le compresseur. Au minimum, il est coupé.', reviewed: true },
        'zh-Hans': { t: 'SC 高通',
              b: '仅作用于检测信号的高通滤波器，每倍频程 12 dB，使低频对压缩器的驱动减小。调到最低即关闭。', reviewed: 'mt' },
    },
    'tip.scLpf': {
        en: { t: 'SC LPF',
              b: 'Low-pass filter on the detector signal only, 12 dB per octave. Fully down or fully up, it is off.' },
        fr: { t: 'SC PB',
              b: 'Filtre passe-bas de 12 dB par octave, sur le signal du détecteur seulement. Au minimum comme au maximum, il est coupé.', reviewed: true },
        'zh-Hans': { t: 'SC 低通',
              b: '仅作用于检测信号的低通滤波器，每倍频程 12 dB。调到最低或最高即关闭。', reviewed: 'mt' },
    },
    'tip.scListen': {
        en: { t: 'SC Listen',
              b: 'Plays the input through the sidechain filters, on every channel, in place of the processed output. It is an audition: the compressor and the limiter do not act on it, so its level is not limited. Bypass overrides it.' },
        fr: { t: 'Écoute SC',
              b: 'Fait entendre l’entrée à travers les filtres du sidechain, sur tous les canaux, à la place de la sortie traitée. C’est une écoute de contrôle : ni le compresseur ni le limiteur n’agissent sur elle, et son niveau n’est donc pas limité. Le contournement l’emporte sur elle.', reviewed: true },
        'zh-Hans': { t: 'SC 监听',
              b: '在所有声道上播放经过侧链滤波器的输入信号，以代替处理后的输出。这只是监听：压缩器和限制器都不作用于它，因此其电平不受限制。旁通优先于此监听。', reviewed: 'mt' },
    },

    // ── Limiter ─────────────────────────────────────────────────────────────
    'tip.limiterEnabled': {
        en: { t: 'Active',
              b: 'Turns the true-peak limiter on or off. It comes after the compressor, makeup and mix. While it is off, its section is dimmed and its controls stay editable.' },
        fr: { t: 'Actif',
              b: 'Met en marche ou arrête le limiteur de crête vraie, placé après le compresseur, la compensation et le mix. À l’arrêt, sa section est estompée et ses commandes restent réglables.', reviewed: true },
        'zh-Hans': { t: '启用',
              b: '开启或关闭真峰值限制器。它位于压缩器、补偿和混合之后。关闭时该区域变暗，控件仍可调节。', reviewed: 'mt' },
    },
    'tip.ceiling': {
        en: { t: 'Ceiling',
              b: 'Highest true-peak level the limiter lets through. It holds on every channel and for the usual virtual-microphone patterns. True peak is read on the 4× oversampled signal: a 16× meter can read up to about 0.45 dB above the ceiling.' },
        fr: { t: 'Plafond',
              b: 'Niveau de crête vraie le plus élevé que le limiteur laisse passer. Il vaut pour chaque canal et pour les directivités usuelles d’un microphone virtuel. La crête vraie est lue sur le signal suréchantillonné 4× : un crête-mètre à 16× peut afficher jusqu’à environ 0,45 dB au-dessus du plafond.', reviewed: true },
        'zh-Hans': { t: '上限',
              b: '限制器允许通过的最高真峰值电平，对每个声道以及常见的虚拟话筒指向都成立。真峰值按 4 倍过采样信号读取：16 倍的表头读数最多可比上限高出约 0.45 dB。', reviewed: 'mt' },
    },
    'tip.limiterRelease': {
        en: { t: 'Release',
              b: 'Time the limiter takes to restore the gain after a peak.' },
        fr: { t: 'Relâchement',
              b: 'Temps que met le limiteur à rétablir le gain après une crête.', reviewed: true },
        'zh-Hans': { t: '释音',
              b: '峰值过后限制器恢复增益所需的时间。', reviewed: 'mt' },
    },
    'tip.lookahead': {
        en: { t: 'Lookahead',
              b: 'How far ahead the limiter sees a peak coming. It does not change the latency, which is fixed at 5 ms.' },
        fr: { t: 'Anticipation',
              b: 'Avance avec laquelle le limiteur voit venir une crête. Elle ne change pas la latence, fixée à 5 ms.', reviewed: true },
        'zh-Hans': { t: '前瞻',
              b: '限制器提前察觉峰值的时间。它不会改变延迟，延迟固定为 5 ms。', reviewed: 'mt' },
    },

    // ── Header ──────────────────────────────────────────────────────────────
    'tip.bypass': {
        en: { t: 'Bypass',
              b: 'Passes the input through unprocessed, delayed by the latency of the plugin so that the timing does not shift.' },
        fr: { t: 'Contournement',
              b: 'Laisse passer l’entrée sans traitement, retardée de la latence du plugin pour que le calage ne change pas.', reviewed: true },
        'zh-Hans': { t: '旁通',
              b: '让输入信号不经处理直接通过，并按插件的延迟量延时，使时间对齐保持不变。', reviewed: 'mt' },
    },

    // ── Meters, displays and the header readout (Stage 3 T16) ───────────────
    // tip.meterOut carries the ceiling-marker caveat; tip.ceiling the 4x
    // true-peak definition (Stage 2 verify: a 16x reference read +0.446 dB).
    'tip.status': {
        en: { t: 'Track format',
              b: 'Ambisonic order and channel count of the track. The detector order is added when it is held to the track order, and reads W when the source is Omni (W). On a track that is not ambisonic, the plugin only delays the signal.' },
        fr: { t: 'Format de la piste',
              b: 'Ordre ambisonique et nombre de canaux de la piste. L’ordre du détecteur s’ajoute quand il est ramené à l’ordre de la piste, et indique W quand la source est Omni (W). Sur une piste non ambisonique, le plugin se contente de retarder le signal.', reviewed: true },
        'zh-Hans': { t: '轨道格式',
              b: '轨道的 Ambisonics 阶数与声道数。检测器阶数被限制为轨道阶数时会一并显示；源为全向 (W) 时显示 W。在非 Ambisonics 轨道上，插件只对信号做延时。', reviewed: 'mt' },
    },
    'tip.meterIn': {
        en: { t: 'In',
              b: 'Level of the sound field at the input, at the full track order. 0 dB is one full-scale plane wave. The detector settings do not change this reading.' },
        fr: { t: 'Entrée',
              b: 'Niveau du champ sonore à l’entrée, à l’ordre complet de la piste. 0 dB correspond à une onde plane à pleine échelle. Les réglages du détecteur ne modifient pas cette lecture.', reviewed: true },
        'zh-Hans': { t: '输入',
              b: '输入端的声场电平，按轨道的完整阶数计量。0 dB 相当于一个满刻度平面波。检测器设置不会改变此读数。', reviewed: 'mt' },
    },
    'tip.meterOut': {
        en: { t: 'Out',
              b: 'Level of the sound field at the output. The mark is the limiter ceiling. The bar shows the level of the whole field, while the limiter holds the strongest single order to the ceiling: the bar can sit below the mark while the limiter is working.' },
        fr: { t: 'Sortie',
              b: 'Niveau du champ sonore à la sortie. Le repère indique le plafond du limiteur. La barre montre le niveau du champ entier, alors que le limiteur maintient sous le plafond l’ordre le plus fort : la barre peut rester sous le repère pendant que le limiteur travaille.', reviewed: true },
        'zh-Hans': { t: '输出',
              b: '输出端的声场电平。标记为限制器上限。电平条显示整个声场的电平，而限制器是把最强的单个阶压在上限以内：限制器工作时，电平条可能仍低于标记。', reviewed: 'mt' },
    },
    'tip.meterCompGr': {
        en: { t: 'Compressor GR',
              b: 'Gain reduction by the compressor, in dB. The column spans 24 dB; the number below it is not capped.' },
        fr: { t: 'RG compresseur',
              b: 'Réduction de gain appliquée par le compresseur, en dB. La colonne couvre 24 dB ; le nombre affiché dessous n’est pas borné.', reviewed: true },
        'zh-Hans': { t: '压缩增益衰减',
              b: '压缩器造成的增益衰减，单位 dB。表柱量程为 24 dB；下方的数值不受量程限制。', reviewed: 'mt' },
    },
    'tip.meterLimGr': {
        en: { t: 'Limiter GR',
              b: 'Gain reduction by the limiter, in dB. The column spans 12 dB; the number below it is not capped. Idle while the limiter is off.' },
        fr: { t: 'RG limiteur',
              b: 'Réduction de gain appliquée par le limiteur, en dB. La colonne couvre 12 dB ; le nombre affiché dessous n’est pas borné. Au repos quand le limiteur est arrêté.', reviewed: true },
        'zh-Hans': { t: '限制增益衰减',
              b: '限制器造成的增益衰减，单位 dB。表柱量程为 12 dB；下方的数值不受量程限制。限制器关闭时保持空闲。', reviewed: 'mt' },
    },
    'tip.transferCurve': {
        en: { t: 'Transfer Curve',
              b: 'Output level against input level at the current settings, makeup and mix included. The dot is the level the compressor reads now. The dashed line is the limiter ceiling, shown as a guide: the curve does not include the limiter.' },
        fr: { t: 'Courbe de transfert',
              b: 'Niveau de sortie en fonction du niveau d’entrée avec les réglages actuels, compensation et mix compris. Le point indique le niveau que lit le compresseur à l’instant. La ligne en tirets est le plafond du limiteur, donné comme repère : la courbe ne tient pas compte du limiteur.', reviewed: true },
        'zh-Hans': { t: '传输曲线',
              b: '当前设置下输出电平与输入电平的关系，已计入补偿和混合。圆点表示压缩器此刻读取的电平。虚线为限制器上限，仅作参考：曲线不包含限制器的作用。', reviewed: 'mt' },
    },
    'tip.history': {
        en: { t: 'History',
              b: 'The last 10 seconds. Upper lane: the level the compressor reads, with the threshold as a dotted line. Lower lane: gain reduction by the compressor and by the limiter, on one scale.' },
        fr: { t: 'Historique',
              b: 'Les 10 dernières secondes. En haut : le niveau que lit le compresseur, avec le seuil en pointillé. En bas : la réduction de gain du compresseur et celle du limiteur, sur une même échelle.', reviewed: true },
        'zh-Hans': { t: '历史',
              b: '最近 10 秒。上方：压缩器读取的电平，点线为阈值。下方：压缩器与限制器的增益衰减，使用同一刻度。', reviewed: 'mt' },
    },

    // ── Canvas-painted strings (no element to hang a key on) ────────────────
    // Painted at 9 px through trLabel(key, uiLanguage). Same faces as the two
    // knob captions they name.
    'canvas.ceiling': {
        en: { t: 'Ceiling', b: '' },
        fr: { t: 'Plafond', b: '', reviewed: true },
        'zh-Hans': { t: '上限', b: '', reviewed: 'mt' },
    },
    'canvas.threshold': {
        en: { t: 'Threshold', b: '' },
        fr: { t: 'Seuil', b: '', reviewed: true },
        'zh-Hans': { t: '阈值', b: '', reviewed: 'mt' },
    },
});

// key -> { en: {t}, fr: {t, reviewed}, 'zh-Hans': {t, reviewed} }
export const LABELS = Object.freeze({

    // ── Section captions ────────────────────────────────────────────────────
    'sec.comp': { en: { t: 'Compressor' }, fr: { t: 'Compresseur', reviewed: true }, 'zh-Hans': { t: '压缩器', reviewed: 'mt' } },
    'sec.det':  { en: { t: 'Detector / Sidechain' }, fr: { t: 'Détecteur / Sidechain', reviewed: true }, 'zh-Hans': { t: '检测器 / 侧链', reviewed: 'mt' } },
    'sec.lim':  { en: { t: 'Limiter' }, fr: { t: 'Limiteur', reviewed: true }, 'zh-Hans': { t: '限制器', reviewed: 'mt' } },

    // ── Knob, toggle and select captions ────────────────────────────────────
    'label.threshold': { en: { t: 'Threshold' }, fr: { t: 'Seuil', reviewed: true }, 'zh-Hans': { t: '阈值', reviewed: 'mt' } },
    'label.ratio':     { en: { t: 'Ratio' }, fr: { t: 'Ratio', sameAsEn: true, reviewed: true }, 'zh-Hans': { t: '比率', reviewed: 'mt' } },
    'label.attack':    { en: { t: 'Attack' }, fr: { t: 'Attaque', reviewed: true }, 'zh-Hans': { t: '起音', reviewed: 'mt' } },
    'label.release':   { en: { t: 'Release' }, fr: { t: 'Relâch.', reviewed: true }, 'zh-Hans': { t: '释音', reviewed: 'mt' } },
    'label.knee':      { en: { t: 'Knee' }, fr: { t: 'Coude', reviewed: true }, 'zh-Hans': { t: '拐点', reviewed: 'mt' } },
    'label.makeup':    { en: { t: 'Makeup' }, fr: { t: 'Compens.', reviewed: true }, 'zh-Hans': { t: '补偿', reviewed: 'mt' } },

    // The caption box is the 66 px column. Measured at 11 px, letter-spacing
    // 0.5 px: en "Auto Makeup" 65.05 px, fr "Comp. auto" 56.06 px,
    // zh "自动补偿" 46.97 px. "Compens. auto" is 71.50 px and does not fit.
    // The tooltip title carries the glossary root "Compensation auto"; the
    // caption is a reasoned glossary exemption (termNote).
    'label.autoMakeup': { en: { t: 'Auto Makeup' },
                          fr: { t: 'Comp. auto', reviewed: true,
                                termNote: 'the caption box is its 66 px column: the glossary face "Compens. auto" measures 71.50 px and does not fit; the face was approved with the mockup (2026-12-10), and the tooltip title carries the glossary root' }, 'zh-Hans': { t: '自动补偿', reviewed: 'mt' } },

    'label.mix':       { en: { t: 'Mix' }, fr: { t: 'Mix', sameAsEn: true, reviewed: true }, 'zh-Hans': { t: '混合', reviewed: 'mt' } },
    'label.source':    { en: { t: 'Source' }, fr: { t: 'Source', sameAsEn: true, reviewed: true }, 'zh-Hans': { t: '源', reviewed: 'mt' } },
    'label.mode':      { en: { t: 'Mode' }, fr: { t: 'Mode', sameAsEn: true, reviewed: true }, 'zh-Hans': { t: '模式', reviewed: 'mt' } },
    'label.order':     { en: { t: 'Order' }, fr: { t: 'Ordre', reviewed: true }, 'zh-Hans': { t: '阶数', reviewed: 'mt' } },
    'label.scHpf':     { en: { t: 'SC HPF' }, fr: { t: 'SC PH', reviewed: true }, 'zh-Hans': { t: 'SC 高通', reviewed: 'mt' } },
    'label.scLpf':     { en: { t: 'SC LPF' }, fr: { t: 'SC PB', reviewed: true }, 'zh-Hans': { t: 'SC 低通', reviewed: 'mt' } },
    'label.scListen':  { en: { t: 'SC Listen' }, fr: { t: 'Écoute SC', reviewed: true }, 'zh-Hans': { t: 'SC 监听', reviewed: 'mt' } },
    'label.active':    { en: { t: 'Active' }, fr: { t: 'Actif', reviewed: true }, 'zh-Hans': { t: '启用', reviewed: 'mt' } },
    'label.ceiling':   { en: { t: 'Ceiling' }, fr: { t: 'Plafond', reviewed: true }, 'zh-Hans': { t: '上限', reviewed: 'mt' } },
    'label.lookahead': { en: { t: 'Lookahead' }, fr: { t: 'Anticipation', reviewed: true }, 'zh-Hans': { t: '前瞻', reviewed: 'mt' } },

    // ── The two translated choice faces (plan P5) ───────────────────────────
    'choice.fieldEnergy': { en: { t: 'Field energy' }, fr: { t: 'Énergie du champ', reviewed: true }, 'zh-Hans': { t: '声场能量', reviewed: 'mt' } },
    'choice.omni':        { en: { t: 'Omni (W)' }, fr: { t: 'Omni (W)', sameAsEn: true, reviewed: true }, 'zh-Hans': { t: '全向 (W)', reviewed: 'mt' } },

    // ── Toggle faces (56 px button, 9 px bold) and the filter Off readout ───
    'label.on':      { en: { t: 'ON' }, fr: { t: 'MARCHE', reviewed: true }, 'zh-Hans': { t: '开', reviewed: 'mt' } },
    'label.off':     { en: { t: 'OFF' }, fr: { t: 'ARRÊT', reviewed: true }, 'zh-Hans': { t: '关', reviewed: 'mt' } },
    'label.freqOff': { en: { t: 'Off' }, fr: { t: 'Arrêt', reviewed: true }, 'zh-Hans': { t: '关', reviewed: 'mt' } },

    // The suite's reviewed face (O-MultiBandCompressor label.bypass), in a
    // 60 px header button at 10 px. O-Comp has no bypass toggle to copy from.
    'label.bypass':  { en: { t: 'Bypass' }, fr: { t: 'Contour.', reviewed: true }, 'zh-Hans': { t: '旁通', reviewed: 'mt' } },

    // ── Meters and displays ─────────────────────────────────────────────────
    'label.in':            { en: { t: 'In' }, fr: { t: 'Entrée', reviewed: true }, 'zh-Hans': { t: '输入', reviewed: 'mt' } },
    'label.out':           { en: { t: 'Out' }, fr: { t: 'Sortie', reviewed: true }, 'zh-Hans': { t: '输出', reviewed: 'mt' } },
    'label.gr':            { en: { t: 'GR' }, fr: { t: 'RG', reviewed: true }, 'zh-Hans': { t: '增益衰减', reviewed: 'mt' } },
    'label.transferCurve': { en: { t: 'Transfer Curve' }, fr: { t: 'Courbe de transfert', reviewed: true }, 'zh-Hans': { t: '传输曲线', reviewed: 'mt' } },
    'label.history':       { en: { t: 'History · 10 s' }, fr: { t: 'Historique · 10 s', reviewed: true }, 'zh-Hans': { t: '历史 · 10 秒', reviewed: 'mt' } },
    'legend.env':          { en: { t: 'Envelope' }, fr: { t: 'Enveloppe', reviewed: true }, 'zh-Hans': { t: '包络', reviewed: 'mt' } },
    'legend.comp':         { en: { t: 'Compressor GR' }, fr: { t: 'RG compresseur', reviewed: true }, 'zh-Hans': { t: '压缩增益衰减', reviewed: 'mt' } },
    'legend.lim':          { en: { t: 'Limiter GR' }, fr: { t: 'RG limiteur', reviewed: true }, 'zh-Hans': { t: '限制增益衰减', reviewed: 'mt' } },

    // ── Header readout line: three forms, written by paintStatus() ──────────
    // {n} order, {q} channel count, {d} effective detector order or W.
    // The box is pinned at 164 px (151 px of content) for the widest form,
    // the French clamped one at order 7 / 64 channels.
    'status.plain':        { en: { t: 'Order {n} · {q} ch' }, fr: { t: 'Ordre {n} · {q} can.', reviewed: true }, 'zh-Hans': { t: '{n} 阶 · {q} 声道', reviewed: 'mt' } },
    'status.clamped':      { en: { t: 'Order {n} · {q} ch · detector {d}' }, fr: { t: 'Ordre {n} · {q} can. · détecteur {d}', reviewed: true }, 'zh-Hans': { t: '{n} 阶 · {q} 声道 · 检测器 {d}', reviewed: 'mt' } },
    'status.notAmbisonic': { en: { t: 'Not ambisonic · {q} ch' }, fr: { t: 'Non ambisonique · {q} can.', reviewed: true }, 'zh-Hans': { t: '非 Ambisonics · {q} 声道', reviewed: 'mt' } },

    // ── Preset bar and settings popover ─────────────────────────────────────
    // The dropdown: its heading, the empty-list line (singular in French), and
    // the two faces of the delete button (Delete, then Confirm? for 3 s).
    'label.presets':   { en: { t: 'Presets' }, fr: { t: 'Préréglages', reviewed: true }, 'zh-Hans': { t: '预设', reviewed: 'mt' } },
    'label.noPresets': { en: { t: 'No presets' }, fr: { t: 'Aucun préréglage', reviewed: true }, 'zh-Hans': { t: '无预设', reviewed: 'mt' } },
    'label.delete':    { en: { t: 'Delete' }, fr: { t: 'Supprimer', reviewed: true }, 'zh-Hans': { t: '删除', reviewed: 'mt' } },
    'ui.confirm':      { en: { t: 'Confirm?' }, fr: { t: 'Confirmer ?', reviewed: true }, 'zh-Hans': { t: '确认？', reviewed: 'mt' } },
    'label.load':      { en: { t: 'Load' }, fr: { t: 'Ouvrir', reviewed: true }, 'zh-Hans': { t: '载入', reviewed: 'mt' } },
    'label.save':      { en: { t: 'Save' }, fr: { t: 'Enreg.', reviewed: true }, 'zh-Hans': { t: '保存', reviewed: 'mt' } },
    'label.language':  { en: { t: 'Language' }, fr: { t: 'Langue', reviewed: true }, 'zh-Hans': { t: '语言', reviewed: 'mt' } },
    'label.hoverHelp': { en: { t: 'Hover help' }, fr: { t: 'Infobulles', reviewed: true }, 'zh-Hans': { t: '悬停帮助', reviewed: 'mt' } },
    'ui.on':           { en: { t: 'On' }, fr: { t: 'Marche', reviewed: true }, 'zh-Hans': { t: '开', reviewed: 'mt' } },
    'ui.off':          { en: { t: 'Off' }, fr: { t: 'Arrêt', reviewed: true }, 'zh-Hans': { t: '关', reviewed: 'mt' } },

    // ── Factory preset names (Stage 4, plan D3) ─────────────────────────────
    // The FACE of a factory preset in the bar and in the list. The file name,
    // data-preset and every value sent to the native side stay English; the
    // list keeps the English sort order in every language. Written by
    // labelPreset() in app.js, one literal line per name; the name set is
    // compared with Source/FactoryPresets.h by tests/ui_preset_probe.js.
    // Faces follow the glossaries' "factory preset names" rows. The name box
    // holds 112 px of text in every language (Load and Save are fixed at
    // 34 px); the widest face, the French "Détecteur d’ordre bas", measures
    // 81.3 px and is put in the bar and in the open list by the last state
    // of tests/i18n-states.json.
    'preset.default':          { en: { t: 'Default' }, fr: { t: 'Par défaut', reviewed: true }, 'zh-Hans': { t: '默认', reviewed: 'mt' } },
    'preset.fieldGentle':      { en: { t: 'Field Gentle' }, fr: { t: 'Champ sonore doux', reviewed: true }, 'zh-Hans': { t: '声场柔和', reviewed: 'mt' } },
    'preset.fieldFirm':        { en: { t: 'Field Firm' }, fr: { t: 'Champ sonore ferme', reviewed: true }, 'zh-Hans': { t: '声场紧实', reviewed: 'mt' } },
    'preset.bedGlue':          { en: { t: 'Bed Glue' }, fr: { t: 'Colle d’ambiance', reviewed: true }, 'zh-Hans': { t: '声床粘合', reviewed: 'mt' } },
    'preset.parallel':         { en: { t: 'Parallel' }, fr: { t: 'Parallèle', reviewed: true }, 'zh-Hans': { t: '并行', reviewed: 'mt' } },
    'preset.ceilingOnly':      { en: { t: 'Ceiling Only' }, fr: { t: 'Plafond seul', reviewed: true }, 'zh-Hans': { t: '仅上限', reviewed: 'mt' } },
    'preset.omniDetector':     { en: { t: 'Omni Detector' }, fr: { t: 'Détecteur omni', reviewed: true }, 'zh-Hans': { t: '全向检测器', reviewed: 'mt' } },
    'preset.lowOrderDetector': { en: { t: 'Low-Order Detector' }, fr: { t: 'Détecteur d’ordre bas', reviewed: true }, 'zh-Hans': { t: '低阶检测器', reviewed: 'mt' } },
    'preset.peakCatch':        { en: { t: 'Peak Catch' }, fr: { t: 'Capture des crêtes', reviewed: true }, 'zh-Hans': { t: '峰值捕捉', reviewed: 'mt' } },

    // ── Accessible names ────────────────────────────────────────────────────
    'aria.settings':      { en: { t: 'Settings' }, fr: { t: 'Réglages', reviewed: true }, 'zh-Hans': { t: '设置', reviewed: 'mt' } },
    'aria.langSelect':    { en: { t: 'Interface language' }, fr: { t: 'Langue de l’interface', reviewed: true }, 'zh-Hans': { t: '界面语言', reviewed: 'mt' } },
    'aria.helpToggle':    { en: { t: 'Toggle hover help' }, fr: { t: 'Activer ou désactiver les infobulles', reviewed: true }, 'zh-Hans': { t: '开关悬停帮助', reviewed: 'mt' } },
    'aria.prevPreset':    { en: { t: 'Previous preset' }, fr: { t: 'Préréglage précédent', reviewed: true }, 'zh-Hans': { t: '上一个预设', reviewed: 'mt' } },
    'aria.nextPreset':    { en: { t: 'Next preset' }, fr: { t: 'Préréglage suivant', reviewed: true }, 'zh-Hans': { t: '下一个预设', reviewed: 'mt' } },
    'aria.loadPreset':    { en: { t: 'Load preset' }, fr: { t: 'Ouvrir un préréglage', reviewed: true }, 'zh-Hans': { t: '载入预设', reviewed: 'mt' } },
    'aria.savePreset':    { en: { t: 'Save preset' }, fr: { t: 'Enregistrer le préréglage', reviewed: true }, 'zh-Hans': { t: '保存预设', reviewed: 'mt' } },
    'aria.deletePreset':  { en: { t: 'Delete the current user preset' }, fr: { t: 'Supprimer le préréglage utilisateur actuel', reviewed: true }, 'zh-Hans': { t: '删除当前用户预设', reviewed: 'mt' } },
    'aria.browsePresets': { en: { t: 'Click to browse presets' }, fr: { t: 'Cliquer pour parcourir les préréglages', reviewed: true }, 'zh-Hans': { t: '点击浏览预设', reviewed: 'mt' } },
});

// ============================================================================
// I18N_EXEMPT: reasoned exclusions, never silence. [text, reason, scope?]
// An exemption is matched by TEXT; the optional third field scopes it.
// ============================================================================
export const I18N_EXEMPT = [
    ['Ouaricon AmbiComp',
     'the product display name in div.title and in the document title: a product name is never translated'],

    // Plan P5: these choice faces are byte-identical to the host strings in
    // AmbiCompParamIds.h and read the same in every language.
    ['RMS',  'detector_mode choice, the host string: an abbreviation used as-is in every language', '.sc-select'],
    ['Peak', 'detector_mode choice, the host string, kept beside RMS so the pair matches the host automation lane', '.sc-select'],
    ['Auto', 'detector_order choice 0, the host string; the same word in French, and kept in Chinese to match the host', '.sc-select'],
    ['1', 'detector_order choice: a numeral', '.sc-select'],
    ['2', 'detector_order choice: a numeral', '.sc-select'],
    ['3', 'detector_order choice: a numeral', '.sc-select'],
    ['4', 'detector_order choice: a numeral', '.sc-select'],
    ['5', 'detector_order choice: a numeral', '.sc-select'],
    ['6', 'detector_order choice: a numeral', '.sc-select'],
    ['7', 'detector_order choice: a numeral', '.sc-select'],

    // The language names are written in their own language on purpose.
    ['English',  'a language name in its own language, in #lang-select', '.settings-select'],
    ['Français', 'a language name in its own language, in #lang-select', '.settings-select'],
    ['简体中文',  'a language name in its own language, in #lang-select', '.settings-select'],
];

// [selector, I18N key, wrapper?]. With a wrapper, the tip is anchored on the
// closest ancestor matching it, so the caption and the readout are part of
// the hover area. One row per knob, toggle and select, the settings trio,
// and the meters, displays and header readout at the end.
export const TIP_BINDINGS = [
    ['#gear-btn',     'settings'],
    ['#lang-select',  'lang-select'],
    ['#tips-toggle',  'tips-toggle'],

    ['#threshold-knob',     'tip.threshold',   '.control-group'],
    ['#ratio-knob',         'tip.ratio',       '.control-group'],
    ['#attack_time-knob',   'tip.attack',      '.control-group'],
    ['#release_time-knob',  'tip.release',     '.control-group'],
    ['#knee-knob',          'tip.knee',        '.control-group'],
    ['#output_gain-knob',   'tip.makeup',      '.control-group'],
    ['#auto_gain-toggle',   'tip.autoMakeup',  '.control-group'],
    ['#mix-knob',           'tip.mix',         '.control-group'],

    ['#detector_source-select', 'tip.detectorSource', '.select-row'],
    ['#detector_mode-select',   'tip.detectorMode',   '.select-row'],
    ['#detector_order-select',  'tip.detectorOrder',  '.select-row'],
    ['#sc_hpf-knob',            'tip.scHpf',          '.control-group'],
    ['#sc_lpf-knob',            'tip.scLpf',          '.control-group'],
    ['#sc_listen-toggle',       'tip.scListen',       '.control-group'],

    ['#limiter_enabled-toggle', 'tip.limiterEnabled', '.control-group'],
    ['#ceiling-knob',           'tip.ceiling',        '.control-group'],
    ['#limiter_release-knob',   'tip.limiterRelease', '.control-group'],
    ['#lookahead-knob',         'tip.lookahead',      '.control-group'],

    ['#bypass-toggle', 'tip.bypass'],

    // Header readout, the four meters and the two displays (Stage 3 T16).
    // A meter's anchor is a transparent .tip-zone over its caption, column,
    // ruler and readout; the two frame-high level meters have two zones each
    // (the renderer places a tip above or below its anchor).
    ['#status-line',       'tip.status'],
    ['#tipzone-in-upper',  'tip.meterIn'],
    ['#tipzone-in-lower',  'tip.meterIn'],
    ['#tipzone-out-upper', 'tip.meterOut'],
    ['#tipzone-out-lower', 'tip.meterOut'],
    ['#tipzone-comp-gr',   'tip.meterCompGr'],
    ['#tipzone-lim-gr',    'tip.meterLimGr'],
    ['#panel-transfer',    'tip.transferCurve'],
    ['#panel-history',     'tip.history'],
];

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
