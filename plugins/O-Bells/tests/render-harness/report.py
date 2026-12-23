#!/usr/bin/env python3
"""O-Bells preset-differentiation report.

Drives O-Bells-render-test (processor-level, voice isolated — see main.cpp) over
every factory preset, tap (0.25 s hold) and held (6 s), C4, vel 0.8, 48 kHz, and
prints pairwise distance / T40 / centroid per preset.

Metric: RMS dB difference of level-normalised log-band energies (24 bands,
60 Hz-16 kHz) over 7 log-spaced time frames (0-6 s), floor -60 dB.

    cmake -B build -G Ninja -DOUARICON_BUILD_TESTS=ON && ninja -C build O-Bells-render-test
    python3 plugins/O-Bells/tests/render-harness/report.py            # report + baseline gate
    python3 plugins/O-Bells/tests/render-harness/report.py --no-gate  # report only

Needs numpy. Exit 1 when a gated quantity is more than TOL dB off BASELINE, or when
a Step-5 (v4.8.0) bank gate fails:
  - every preset's nearest neighbour >= NEAREST_MIN dB, tap AND held, on BOTH seeds;
  - tap T40 category medians ordered Large > Warm > Bright, and Bright >= every
    METALLIC_SHORT preset. T40 is read on a T40_TOTAL-second tap: on the 6 s window
    every low-damping bell saturates at 5.98 s and the ordering would be a tie;
  - the five category T40 medians pairwise >= T40_DISTINCT s apart;
  - pitch wobble: RMS deviation (cents) of the instantaneous frequency in the prime
    and hum bands (+-3 %), 0.4-4 s of a 4 s hold. A preset whose title names a real
    instrument stays <= WOBBLE_REAL voice-isolated and <= WOBBLE_REAL_FX with FX on
    (a big static hall alone reads 7-8 c: dense reflections, not modulation); the
    WOBBLE_STYLISED presets stay <= WOBBLE_STYLISED_MAX either way. The FX ceiling
    cannot see a MILD chorus (4.5 Hz / 35 % reads 5 c, under the hall floor), so the
    causes are gated too: a realism preset names no chorus, Unison 1, Reverb Mod <= 0.2;
  - no factory preset names a USER_OWNED parameter (Output Gain is the user's
    control — a preset never moves it; the bank is balanced by voicing), and
    recalling any factory preset leaves Output Gain where the user put it
    (`--check-user-owned`; its control is that Damping DID move).

Everything runs in a throwaway home folder (CFFIXED_USER_HOME), so the bank under test is
always the one compiled into the harness and the installed plugin's presets are never touched.
OBELLS_RENDER_TEST overrides the binary path (default: the repo's build/ folder).
"""
import argparse, atexit, json, os, shutil, subprocess, sys, tempfile
import numpy as np

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..', '..'))
BIN = os.environ.get('OBELLS_RENDER_TEST') or os.path.join(REPO, 'build/plugins/O-Bells/O-Bells-render-test_artefacts/Release/O-Bells-render-test')
HOME = tempfile.mkdtemp(prefix='obells-report-')
atexit.register(shutil.rmtree, HOME, True)
os.environ['CFFIXED_USER_HOME'] = HOME   # inherited by every harness run
SR = 48000
EDGES = [0, .02, .08, .25, .7, 1.5, 3.0, 6.0]
BANDS = np.geomspace(60, 16000, 25)
MODES = [('tap', 0.25, 6.0), ('held', 6.0, 6.0)]
SEED_A, SEED_B = 1, 2

# Re-anchor ONLY in a step whose CHANGELOG says the sound changed.
#
# v4.6.0 (Step 2) re-anchored: material mapping, octave-layer decay under bloom and
# the unison spread all changed the sound on purpose. Seeds are fixed, so these are
# exact for SEED_A / SEED_B. The v4.5.1 rows they replace (brief, "Measured baseline"):
#   tap  3.4 / 13.0 / 7.4 / 3.7     held 3.2 / 14.1 / 8.2 / 3.2
# and the note below is about that v4.5.1 'held pair min' cell.
#
# One cell is NOT the brief's number: held 'pair min' was 4.1 there. That was a
# single clock-seeded draw of an extreme statistic — the scratch harness that
# produced it re-runs at 2.7 / 2.8 / 3.5, and this harness gives 2.7..3.5 (mean
# 3.2) over 8 seeds, never 4.1. 3.2 is that 8-seed mean. Every other cell is the
# brief's and sits inside its own 8-seed range (median sd 0.2, p10 sd 0.2,
# min sd 0.3).
#
# v4.8.0 (Step 5) re-anchored: the whole bank was re-voiced and grew 25 -> 40. The v4.6.0 rows it replaces:
#   tap  2.5 / 13.3 / 8.0 / 3.5     held 2.4 / 14.7 / 9.3 / 3.6
BASELINE_VERSION = 'v4.8.0'
BASELINE = {
    'tap':  {'self-noise': 2.4, 'pair median': 26.4, 'pair p10': 19.6, 'pair min': 9.9},
    'held': {'self-noise': 2.5, 'pair median': 27.1, 'pair p10': 20.3, 'pair min': 9.5},
}
TOL = 1.0

# Step 5 bank gates. 8 dB is ~3x self-noise; 'pair min' moves ~0.3 dB (1 sd) between
# seeds, so the bank is voiced to >= 10 and gated at 8 on both seeds.
NEAREST_MIN = 8.0
T40_TOTAL = 12.0
T40_ORDER = ['Large Bells', 'Warm Bells', 'Bright Bells']
METALLIC_SHORT = ['Anvil Strike', 'Brake Drum', 'Clanging Steel Plate', 'Shimmering Bell Tree']
T40_DISTINCT = 0.25
USER_OWNED = ['outputGain']
# Wobble ceilings, cents RMS. Unison 1 / no chorus reads < 2 voice-isolated; the v4.8.0
# first pass had realism presets at 14-31 (wide unison) and 28-60 with chorus.
WOBBLE_REAL, WOBBLE_REAL_FX, WOBBLE_STYLISED_MAX = 3.0, 10.0, 30.0
WOBBLE_STYLISED = ['Bowed Bowl Drone', 'Ethereal Chime Pad', 'Evolving Bronze Wash', 'Frozen Steel Shimmer', 'Glass Halo',
                   'Underwater Bell', 'Worn Tape Chimes', 'Beating Bronze Gong', 'Dense Bronze Gamelan',
                   'Shimmering Bell Tree', 'Thunder Sheet', 'Velvet Bronze Tone']
C4 = 261.6256
FACTORY_SENTINEL = os.path.join(HOME, 'Library/O-Bells/Presets/Factory/.factory_version')


def presets():
    out = subprocess.run([BIN, '--list'], check=True, capture_output=True, text=True).stdout
    return [tuple(l.split('|', 1)) for l in out.splitlines() if '|' in l]


def render(jobs, outdir, tag, hold, total, seed, note=60, vel=0.8, fx=False):
    """jobs: list of (label, [fields]) — fields are 'preset=Cat/Name' or 'paramId=value'."""
    d = os.path.join(outdir, tag)
    os.makedirs(d, exist_ok=True)
    jobfile = os.path.join(outdir, tag + '.txt')
    with open(jobfile, 'w') as f:
        for label, fields in jobs:
            f.write('|'.join([label] + list(fields)) + '\n')
    subprocess.run([BIN, '--render', jobfile, d, f'--note={note}', f'--vel={vel}', f'--hold={hold}',
                    f'--total={total}', f'--seed={seed}'] + (['--fx'] if fx else []), check=True, stdout=subprocess.DEVNULL)
    return [np.fromfile(os.path.join(d, f'{i}.f32'), dtype=np.float32).reshape(-1, 2).astype(np.float64)
            for i in range(len(jobs))]


def feat(x):
    m = x.mean(axis=1); F = []
    for a, b in zip(EDGES[:-1], EDGES[1:]):
        seg = m[int(a * SR):int(b * SR)]; w = np.hanning(len(seg))
        P = np.abs(np.fft.rfft(seg * w)) ** 2 / (w ** 2).sum()
        fr = np.fft.rfftfreq(len(seg), 1 / SR)
        F.append([P[(fr >= lo) & (fr < hi)].sum() for lo, hi in zip(BANDS[:-1], BANDS[1:])])
    return 10 * np.log10(np.array(F) + 1e-12)


def dist(Fa, Fb, floor=-60):
    # level-normalise each to its own peak band, floor at -60 dB rel
    A = np.maximum(Fa - Fa.max(), floor); B = np.maximum(Fb - Fb.max(), floor)
    mask = (A > floor) | (B > floor)
    return np.sqrt(((A - B)[mask] ** 2).mean())


def matrix(sigs):
    F = [feat(x) for x in sigs]; n = len(F); D = np.zeros((n, n))
    for i in range(n):
        for j in range(n): D[i, j] = dist(F[i], F[j])
    return D


def self_noise(A, B):
    return float(np.mean([dist(feat(a), feat(b)) for a, b in zip(A, B)]))


def t40(x, db=-40):
    m = np.abs(x).max(axis=1); hop = 480
    e = np.array([m[i:i + hop].max() for i in range(0, len(m) - hop, hop)])
    e = 20 * np.log10(e / e.max() + 1e-9)
    idx = np.where(e > db)[0]
    return idx[-1] * hop / SR if len(idx) else 0


def wobble(x):
    """Worst of the prime / hum bands that carry signal (within 20 dB of the mix)."""
    m = x.mean(axis=1); N = len(m); F = np.fft.fft(m); f = np.fft.fftfreq(N, 1 / SR)
    sel = slice(int(0.4 * SR), int(4.0 * SR)); total = np.sqrt((m[sel] ** 2).mean()); out = []
    for fc in (C4, C4 / 2):
        z = np.fft.ifft(F * np.where((f > fc * 0.97) & (f < fc * 1.03), 2.0, 0.0))
        inst = np.diff(np.unwrap(np.angle(z))) * SR / (2 * np.pi)
        k = int(0.02 * SR); inst = np.convolve(inst, np.ones(k) / k, 'same')[sel]
        a = np.abs(z)[sel][:len(inst)]; ok = a > a.max() * 0.05
        c = 1200 * np.log2(np.maximum(inst[ok], 1) / np.median(inst[ok]))
        out.append((float(np.sqrt((c ** 2).mean())), float(np.sqrt((a ** 2).mean()))))
    live = [w for w, lvl in out if lvl > total * 0.1]
    return max(live) if live else max(out, key=lambda t: t[1])[0]


def centroid(x, a, b):
    seg = x.mean(axis=1)[int(a * SR):int(b * SR)]
    P = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) ** 2
    fr = np.fft.rfftfreq(len(seg), 1 / SR)
    return (P * fr).sum() / P.sum()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out', help='keep renders + D_<mode>.npy here (default: a temp dir, deleted)')
    ap.add_argument('--no-gate', action='store_true', help='print the report, skip the baseline gate')
    args = ap.parse_args()

    if not os.path.exists(BIN):
        sys.exit(f'{BIN} not built — configure with -DOUARICON_BUILD_TESTS=ON and `ninja O-Bells-render-test`')

    tmp = None if args.out else tempfile.TemporaryDirectory()
    out = args.out or tmp.name
    os.makedirs(out, exist_ok=True)

    P = presets()
    names = [n for _, n in P]
    cats = [c for c, _ in P]
    jobs = [(n, [f'preset={c}/{n}']) for c, n in P]
    print(f'{len(P)} factory presets')
    failures = []

    owned = subprocess.run([BIN, '--check-user-owned'], capture_output=True, text=True)
    print((owned.stdout or owned.stderr).strip())
    if owned.returncode != 0:
        failures.append('a preset recall moved Output Gain: ' + owned.stderr.strip())

    for c, n in P:
        with open(os.path.join(os.path.dirname(FACTORY_SENTINEL), c, n + '.json')) as f:
            named = json.load(f)['parameters']
        failures += [f'{n} names {k} — that parameter is the user\'s, not a preset\'s' for k in USER_OWNED if k in named]
        if n not in WOBBLE_STYLISED:   # stored values are normalised: all three are 0-1 already, unisonCount 0 == 1 voice
            if named.get('chorusMix', 0) > 0: failures.append(f'wobble cause: {n} has chorus (mix {named["chorusMix"]:.2f})')
            if named.get('unisonCount', 0) > 0: failures.append(f'wobble cause: {n} is not Unison 1')
            if named.get('reverbMod', 0.2) > 0.2 + 1e-6: failures.append(f'wobble cause: {n} Reverb Mod {named["reverbMod"]:.2f} > 0.2')

    for tag, hold, total in MODES:
        S = render(jobs, out, tag, hold, total, SEED_A)
        S2 = render(jobs, out, tag + '_b', hold, total, SEED_B)
        again = render(jobs[:1], out, tag + '_det', hold, total, SEED_A)
        if not np.array_equal(again[0], S[0]):
            failures.append(f'{tag}: same seed, different render — the seed hook no longer covers every RNG')

        D = matrix(S); iu = np.triu_indices(len(P), 1)
        for seed, sigs in ((SEED_A, None), (SEED_B, S2)):
            Dn = D.copy() if sigs is None else matrix(sigs)
            np.fill_diagonal(Dn, 1e9)
            for i in np.where(Dn.min(axis=1) < NEAREST_MIN)[0]:
                failures.append(f'{tag} seed {seed}: {names[i]} is {Dn[i].min():.1f} dB from '
                                f'{names[Dn[i].argmin()]} (< {NEAREST_MIN})')
        got = {'self-noise': self_noise(S, S2), 'pair median': float(np.median(D[iu])),
               'pair p10': float(np.percentile(D[iu], 10)), 'pair min': float(D[iu].min())}
        print(f'\n== {tag} (hold {hold}s) ==  pair max {D[iu].max():.1f} dB')
        print(f'  {"quantity":12s} {"now":>6s} {BASELINE_VERSION:>7s} {"delta":>6s}')
        for k, v in got.items():
            ref = BASELINE[tag][k]; bad = abs(v - ref) > TOL
            print(f'  {k:12s} {v:6.1f} {ref:7.1f} {v - ref:+6.1f}{"   <-- outside " + str(TOL) + " dB" if bad else ""}')
            if bad:
                failures.append(f'{tag} {k}: {v:.1f} vs baseline {ref:.1f}')

        print(f'\n  {"preset":28s} {"T40(s)":>6s} {"cen0-80ms":>9s} {"cen.25-.7":>9s}  nearest (dist)')
        for i, n in enumerate(names):
            d = D[i].copy(); d[i] = 1e9; j = d.argmin()
            print(f'  {n:28s} {t40(S[i]):6.2f} {centroid(S[i], 0, .08):9.0f} {centroid(S[i], .25, .7):9.0f}  {names[j]} ({d[j]:.1f})')
        if args.out:
            np.save(os.path.join(out, f'D_{tag}.npy'), D)

    T = [t40(x) for x in render(jobs, out, 't40', MODES[0][1], T40_TOTAL, SEED_A)]
    med = {c: float(np.median([t for t, k in zip(T, cats) if k == c])) for c in sorted(set(cats))}
    print(f'\n== tap T40, {T40_TOTAL:.0f} s window ==')
    for c in med:
        print(f'  {c:14s} median {med[c]:5.2f}   ' + '  '.join(f'{t:.2f}' for t, k in zip(T, cats) if k == c))
    for a, b in zip(T40_ORDER[:-1], T40_ORDER[1:]):
        if not med[a] > med[b]:
            failures.append(f'T40 order: {a} {med[a]:.2f} s is not > {b} {med[b]:.2f} s')
    for n in METALLIC_SHORT:
        if n not in names:
            failures.append(f'T40 order: METALLIC_SHORT names a preset that is gone: {n}')
        elif not med[T40_ORDER[-1]] >= T[names.index(n)]:
            failures.append(f'T40 order: {T40_ORDER[-1]} {med[T40_ORDER[-1]]:.2f} s is not >= {n} {T[names.index(n)]:.2f} s')
    ms = sorted(med.items(), key=lambda kv: kv[1])
    for (a, x), (b, y) in zip(ms[:-1], ms[1:]):
        if y - x < T40_DISTINCT:
            failures.append(f'T40 medians not distinct: {a} {x:.2f} s vs {b} {y:.2f} s')

    print('\n== pitch wobble, cents RMS (4 s hold) ==')
    Wv = [wobble(x) for x in render(jobs, out, 'wob', 4.0, 5.0, SEED_A)]
    Wf = [wobble(x) for x in render(jobs, out, 'wob_fx', 4.0, 5.0, SEED_A, fx=True)]
    for n in WOBBLE_STYLISED:
        if n not in names:
            failures.append(f'wobble: WOBBLE_STYLISED names a preset that is gone: {n}')
    for n, v, w in zip(names, Wv, Wf):
        sty = n in WOBBLE_STYLISED
        lim_v, lim_f = (WOBBLE_STYLISED_MAX, WOBBLE_STYLISED_MAX) if sty else (WOBBLE_REAL, WOBBLE_REAL_FX)
        print(f'  {n:28s} voice {v:5.1f}  fx {w:5.1f}  {"stylised" if sty else ""}')
        if v > lim_v: failures.append(f'wobble: {n} voice {v:.1f} c > {lim_v}')
        if w > lim_f: failures.append(f'wobble: {n} FX on {w:.1f} c > {lim_f}')

    if args.no_gate:
        return 0
    print('\n' + ('BASELINE GATE: PASS (all within %.1f dB)' % TOL if not failures else 'BASELINE GATE: FAIL\n  ' + '\n  '.join(failures)))
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
