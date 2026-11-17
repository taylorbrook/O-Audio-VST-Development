#!/usr/bin/env python3
"""dynamic-eq Task 2.5: DSP mutants against the DY rows (shape of
stages/4-polish/verify-4.1/mutants41v.py).

Each mutant: a scratch copy of Source/ + tests/render-harness/main.cpp, one
exact edit (it must apply exactly once), built with execute-4.1's
build-scratch-harness.sh (no write to build/ or the repo), run with --rowsdy
(the DY rows; the harness re-execs under its own CFFIXED_USER_HOME).
CAUGHT when any target row FAILs that PASSes in the control run. Rows that
fail in the control (open findings) never count as a catch.

Usage: mutants-w2.py [id ...]     results -> mutants-w2-results.json
"""
import json, os, re, shutil, subprocess, sys, tempfile

REPO = '/Users/taylorbrook/Dev/VST-development'
PLUGIN = REPO + '/plugins/O-ParametricEQ'
BUILD_SCRATCH = PLUGIN + '/.planning/stages/4-polish/execute-4.1/mutants/build-scratch-harness.sh'
HERE = os.path.dirname(os.path.abspath(__file__))
SCRATCH = os.environ.get('MUTANT_SCRATCH', HERE)
PP = 'Source/PluginProcessor.cpp'
DY = 'Source/dsp/Dynamics.h'
SB = 'Source/dsp/SlotBand.h'

DET = '''            for (int k = 0; k < numDyn; ++k)
            {
                auto& det = dyn[static_cast<std::size_t> (dynList[static_cast<std::size_t> (k)])].detector;

                const double* const l = (io[0] != nullptr) ? work[0] + pos : nullptr;
                const double* const r = (io[1] != nullptr) ? work[1] + pos : nullptr;
                const bool covered = (! det.readsLane (0) || l != nullptr) && (! det.readsLane (1) || r != nullptr);

                jassert (covered);

                if (covered)
                    det.run (l, r, m);
            }
'''
BANDS = '''            for (int a = 0; a < numListed; ++a)
                bands[static_cast<std::size_t> (listed[static_cast<std::size_t> (a)])]
                    .process (work[0] + pos, work[1] + pos, m, stereoLayout, fadeTable, designer);
'''
BANDS_COMMENT = '''
            // The bands, in index order. A band that stopped running since
            // the block start does nothing here.
'''

# (id, file, old, new, target rows, description)
M = [
    ('control', None, None, None, [], 'no edit'),
    ('W01', PP, '''        const bool armedChanged = (armedNow != d.armed);
        d.armed = armedNow;
''', '''        const bool armedChanged = (armedNow != d.armed);
        d.armed = armedNow;

        if (! armedNow)
            bands[ub].setDynOffset (0.0 * d.detector.levelDb());
''', ['DY-0'], 'disarmed bands get an offset computed as 0.0 * x (-0.0): "never written" broken'),
    ('W02a', SB, '''        slot[index].dynOffsetDb = dynTarget;
        slot[index].snapTo (settings, designer);''', '''        slot[index].snapTo (settings, designer);''', ['DY-x', 'DY-xp', 'DY-xe', 'DY-k', 'DY-kerr'],
     'configure without the dynTarget write (a configured slot keeps a stale offset; it arrives at the first publish)'),
    ('W02b', PP, '''                for (int k = 0; k < numDyn; ++k)
                    tickDynamics (dynList[static_cast<std::size_t> (k)]);

                for (int k = 0; k < numRel; ++k)
                    tickDynamics (relList[static_cast<std::size_t> (k)]);

                for (int a = 0; a < numListed; ++a)
                    bands[static_cast<std::size_t> (listed[static_cast<std::size_t> (a)])].controlTick (designer, sleepTicks);
''', '''                for (int a = 0; a < numListed; ++a)
                    bands[static_cast<std::size_t> (listed[static_cast<std::size_t> (a)])].controlTick (designer, sleepTicks);

                for (int k = 0; k < numDyn; ++k)
                    tickDynamics (dynList[static_cast<std::size_t> (k)]);

                for (int k = 0; k < numRel; ++k)
                    tickDynamics (relList[static_cast<std::size_t> (k)]);
''', ['DY-kerr'], 'setDynOffset after the bands\' control ticks (the offset reaches the band one interval late)'),
    ('W03', SB, '''        if (fading)
        {
            slot[1 - cur].dynOffsetDb = offsetDb;
            return;
        }

        slot[0].dynOffsetDb = offsetDb;
        slot[1].dynOffsetDb = offsetDb;''', '''        slot[cur].dynOffsetDb = offsetDb;''', ['DY-x', 'DY-xr'], 'setDynOffset writes the current slot only (no dynTarget path for the other)'),
    ('W19', SB, '''        if (fading)
        {
            slot[1 - cur].dynOffsetDb = offsetDb;
            return;
        }
''', '', ['DY-xr', 'DY-xe'], 'click fix (a) removed: the outgoing slot follows the offset during a crossfade'),
    ('W20', PP, '''                    d.detector.reset (eq::DynReset::filter);
                    d.autoThreshold.reset();
                    d.editPending = true;''', '''                    d.detector.reset (eq::DynReset::all);
                    d.autoThreshold.reset();
                    d.editPending = true;''', ['DY-xp', 'DY-xr', 'DY-auto'], 'click fix (b) removed: a placement change resets the envelope too'),
    ('W21', DY, '    return n < 1 ? 1 : n;', '    return 1;', ['DY-xe'], 'click fix (c) removed: no edit slew (one tick)'),
    ('W22', PP, '''        if (d.editPending)
        {
            d.editPending = false;''', '''        if (true)
        {
            d.editPending = false;''', ['DY-kgc'], 'the edit slew applied to detector motion (restarted at every tick)'),
    ('W23', DY, 'inline constexpr double kAutoFastWindowSec = 0.5;', 'inline constexpr double kAutoFastWindowSec = 0.0;', ['DY-autoseed'], 'auto fast-start window disabled'),
    ('W04', SB, '''            && sameValue (input.settings.gainDbEff, 0.0)
            && ! input.dynArmed;''', '''            && sameValue (input.settings.gainDbEff, 0.0);''', ['DY-s'], 'gainIsZero without ! dynArmed (a 0 dB dynamic band sleeps)'),
    ('W05', DY, 'inline constexpr double kDynKneeDb = 6.0;', 'inline constexpr double kDynKneeDb = 0.0;', ['DY-gc'], 'knee W = 0 (hard knee)'),
    ('W06', PP, '''    const bool publish = eq::sameValue (out, 0.0)
                           ? ! eq::sameValue (d.published, 0.0)
                           : ! (std::abs (out - d.published) < eq::kDynDeadbandDb);''',
     '''    const bool publish = ! (std::abs (out - d.published) < eq::kDynDeadbandDb);''', ['DY-nan', 'DY-s'],
     'no exact-0 publish: a release ends inside the deadband, not on 0.0'),
    ('W07', DY, 'const double p = (linked && pR > pL) ? pR : pL;', 'const double p = linked ? pL + pR : pL;', ['DY-gc'], 'Stereo sum-link instead of max'),
    ('W08', PP, DET + BANDS_COMMENT + BANDS, BANDS_COMMENT + BANDS + DET, ['DY-gc'], 'detector post-EQ (runs after the bands on the segment)'),
    ('W09', DY, 'if (! (levelDb > kAutoFreezeDbfs) || ! std::isfinite (levelDb))', 'if (! std::isfinite (levelDb))', ['DY-auto'], 'auto average not frozen in silence'),
    ('W10', PP, 'const double rangeProduct = rangeRaw * dynScale;', 'const double rangeProduct = rangeRaw * 100.0;', ['DY-gs'], 'range not scaled by gain_scale'),
    ('W11', PP, '''                    d.detector.reset (eq::DynReset::filter);
                    d.autoThreshold.reset();
                    d.editPending = true;''', '''                    d.editPending = true;''', ['DY-xr', 'DY-auto'], 'no reset on a placement change (key filter and average kept)'),
    ('W12', PP, '''    for (std::size_t b = 0; b < desired.size(); ++b)
        desired[b] = &bands[b].getDesired();''', '''    static std::array<eq::BandInput, 24> live {};

    for (std::size_t b = 0; b < desired.size(); ++b)
    {
        live[b] = bands[b].getDesired();
        live[b].settings.gainDbEff = eq::offsetGainDb (live[b].settings.gainDbEff, dyn[b].published);
        desired[b] = &live[b];
    }''', ['DY-ag'], 'Auto Gain fed the live (dynamic) curve'),
    ('W13', DY, 'power += ((e > power) ? aA : aR) * (e - power);', 'power += ((e > power) ? aR : aA) * (e - power);', ['DY-ta', 'DY-tr'], 'attack and release swapped in the follower'),
    ('W14', DY, 'inline constexpr double kDynSlope = 1.0;', 'inline constexpr double kDynSlope = 0.9;', ['DY-gc'], 'slope s = 0.9 (call C1 is s = 1)'),
    ('W15', PP, '''    d.releasing = ! eq::sameValue (d.published, 0.0);''', '''    d.releasing = false;''', ['DY-s', 'DY-xr'], 'a disarm does not release the offset to 0.0 (the last offset sticks)'),
    ('W16', PP, '''target = eq::gainComputer (level, d.autoThreshold.average() + (d.thresholdDb + eq::kAutoRelOffsetDb), d.rangeEffDb);''',
     '''target = eq::gainComputer (level, d.autoThreshold.average() + d.thresholdDb, d.rangeEffDb);''', ['DY-auto'], 'Auto mapping without the +30 (T = avg + t)'),
    ('W17', PP, '''        if (! (std::abs (rangeEff) < eq::kDynArmFloorDb))
        {''', '''        if (! (std::abs (rangeEff) < 0.0))
        {''', ['DY-0'], 'no arm floor: a range of +-0.004 dB arms the band'),
    ('W18', DY, '''        if (! std::isfinite (pL) || ! std::isfinite (pR))
            reset (DynReset::all);
''', '', ['DY-nan'], 'detector self-heal removed (a NaN follower is only cleared by the step-8 path)'),
]

ROW = re.compile(r'^\s+\[(PASS|FAIL)\] (\S+)\s')


def apply(root, path, old, new):
    if not path:
        return None
    t = os.path.join(root, path)
    text = open(t, encoding='utf-8').read()
    n = text.count(old)
    if n != 1:
        return 'edit applies %d times' % n
    open(t, 'w', encoding='utf-8').write(text.replace(old, new))
    return None


def run(m):
    mid, path, old, new, rows, desc = m
    tmp = tempfile.mkdtemp(prefix='opeq-dyw2-%s-' % mid, dir=SCRATCH)
    shutil.copytree(PLUGIN + '/Source', tmp + '/Source')
    os.makedirs(tmp + '/tests/render-harness')
    shutil.copy(PLUGIN + '/tests/render-harness/main.cpp', tmp + '/tests/render-harness/main.cpp')
    err = apply(tmp, path, old, new)
    if err:
        shutil.rmtree(tmp, ignore_errors=True)
        return {'id': mid, 'desc': desc, 'error': err}
    env = dict(os.environ, SRC_DIR=tmp + '/Source', MAIN=tmp + '/tests/render-harness/main.cpp', OUT_DIR=tmp + '/out')
    b = subprocess.run(['bash', BUILD_SCRATCH], env=env, capture_output=True, text=True)
    if b.returncode != 0:
        shutil.rmtree(tmp, ignore_errors=True)
        return {'id': mid, 'desc': desc, 'error': 'build failed: ' + (b.stdout + b.stderr)[-600:]}
    r = subprocess.run([tmp + '/out/harness', '--rowsdy'], cwd=PLUGIN, capture_output=True, text=True, timeout=3000)
    got = {}
    for line in r.stdout.splitlines():
        mm = ROW.match(line)
        if mm:
            got[mm.group(2)] = (mm.group(1), line.strip()[:700])
    shutil.rmtree(tmp, ignore_errors=True)
    return {'id': mid, 'desc': desc, 'targets': rows, 'got': got,
            'fails': [k for k, v in got.items() if v[0] == 'FAIL']}


def main():
    only = set(sys.argv[1:])
    res = []
    control = None
    for m in M:
        if only and m[0] not in only and m[0] != 'control':
            continue
        x = run(m)
        if m[0] == 'control':
            control = x
            x['verdict'] = 'control: %d rows, FAIL %s' % (len(x.get('got', {})), ','.join(x.get('fails', [])) or 'none')
        elif 'error' not in x:
            open_rows = set(control['fails']) if control else set()
            caught_by = [k for k in x['fails'] if k not in open_rows]
            x['caught_by'] = caught_by
            hit = [k for k in x['targets'] if k in caught_by]
            x['verdict'] = ('CAUGHT by ' + ','.join(hit)) if hit else (('CAUGHT (other rows) by ' + ','.join(caught_by)) if caught_by else 'SURVIVED')
            x['evidence'] = {k: x['got'][k][1] for k in caught_by if k in x['got']}
        x.pop('got', None)
        res.append(x)
        print('%-8s %s' % (x['id'], x.get('error') or x['verdict']), flush=True)
    json.dump(res, open(os.path.join(HERE, 'mutants-w2-results.json'), 'w'), indent=1, ensure_ascii=False)


if __name__ == '__main__':
    main()
