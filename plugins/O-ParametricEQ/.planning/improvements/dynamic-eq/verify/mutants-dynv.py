#!/usr/bin/env python3
"""dynamic-eq VERIFY mutation run (shape of stages/4-polish/verify-4.2/mutants42v.py).

None of these is among execute's (W01 - W23 in execute/mutants-w2, the four W4
DisplayModel mutants, M1 - M4 / P1 - P4b / XD in execute/w5b). Every mutant is ONE
exact edit (it must apply exactly once) to a SCRATCH copy of Source/; the repo tree
is never edited and nothing is written to build/.

harness scorer: scratch Source + main.cpp built with execute-4.1's
  build-scratch-harness.sh, then one of
    dy    --rowsdy                 the DY-* rows
    42    --rows42                 FC1 / FC2 / FC2d / DY-fp
    full  (default render)         every row (S*, L*, HT*)
    dm    --rowsdm, then --dump-g9 + node tests/g9b/g9b.mjs   DM-* rows and G9 (b)
  CAUGHT when every named target row FAILs; PARTIAL when some do; OTHER when only
  rows outside the target list fail; SURVIVED when nothing fails.

bench scorer (PG*): the page, against the FUNCTIONAL E-dyn-* checks only (never
  E-dyn-fps8 / E-dyn-fps24, never a timing check). A scratch copy of Source/ is the
  bench's PEQ_SRC (one build dir, index.html swapped per mutant), run --onlydyn.

Usage: mutants-dynv.py [-j N] [id ...]   results -> mutants-dynv-results.json (merged)
"""
import json, os, re, shutil, subprocess, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor

REPO = '/Users/taylorbrook/Dev/VST-development'
PLUGIN = REPO + '/plugins/O-ParametricEQ'
BUILD_SCRATCH = PLUGIN + '/.planning/stages/4-polish/execute-4.1/mutants/build-scratch-harness.sh'
HERE = os.path.dirname(os.path.abspath(__file__))
BENCH = os.path.abspath(HERE + '/../execute/editor-bench')     # sources only; built in scratch
TMP = os.environ.get('MUT_TMP', '/private/tmp/claude-501/-Users-taylorbrook-Dev-VST-development/a82e1653-4173-47ae-9c44-7be122ced3be/scratchpad/mut')
SESS = os.environ.get('LID_DIR', os.path.dirname(TMP) + '/battery/sessions')
OUT = HERE + '/mutants-dynv-results.json'
PP = 'Source/PluginProcessor.cpp'
DY = 'Source/dsp/Dynamics.h'
DM = 'Source/analysis/DisplayModel.cpp'
FH = 'Source/FactoryPresets.h'
HTML = 'Source/ui/public/index.html'

# (id, mode, file, old, new, target rows, description)
H = [
    ('control-dy', 'dy', None, None, None, [], 'no edit'),
    ('control-42', '42', None, None, None, [], 'no edit'),
    ('control-dm', 'dm', None, None, None, [], 'no edit'),
    ('control-full', 'full', None, None, None, [], 'no edit'),
    ('V1', 'dy', DY, '(x + half) * (x + half) / (2.0 * kneeDb)', '(x + half) * (x + half) / (4.0 * kneeDb)',
     ['DY-gc'], 'soft knee at half strength (quadratic / 4W)'),
    ('V2', 'dy', DY, 'return (rangeDb < 0.0) ? -magnitude : magnitude;', 'return -magnitude;',
     ['DY-gc'], 'range sign ignored: a positive range cuts'),
    ('V3', 'dy', DY, '    if (! (magnitude < cap))\n        magnitude = cap;\n', '    (void) cap;\n',
     ['DY-gc'], 'offset not capped at |range|'),
    ('V4', 'dy', DY, 'right,  -1.0, numSamples', 'right,  1.0, numSamples',
     ['DY-gc'], 'Side detector reads Mid (0.5 (L + R))'),
    ('V6', 'dy', DY, 'case Placement::mid:    runOne (s0, pL, left,  right,   1.0, numSamples); break;',
     'case Placement::mid:    runOne (s0, pL, left,  nullptr, 1.0, numSamples); break;',
     ['DY-gc'], 'Mid detector reads the left lane only'),
    ('V7', 'dy', DY, '            const double y = filter.tick (st, x);', '            const double y = x; (void) st;',
     ['DY-gc'], 'detector not band-filtered (wideband key, D-DYN-6)'),
    ('V8', 'dy', DY, '            --fastLeft;\n', '',
     ['DY-auto'], 'auto fast window never ends (tau stays 0.1 s)'),
    ('V9', 'dy', PP, '                d.slewArm = true;\n                d.slewLeft = dynSlewTicks;\n',
     '                d.slewArm = false;\n                d.slewLeft = 0;\n',
     ['DY-xe'], 'no slew on an arm (the target steps in)'),
    ('V10', 'dy', PP, '                for (int b = 0; b < kNumBands; ++b)\n                    releaseDynamics (b);\n', '',
     ['DY-xr'], 'the end of the fade to bypass does not release the dynamics'),
    ('V12', 'dy', DY, 'inline constexpr double kDynDeadbandDb = 0.02;', 'inline constexpr double kDynDeadbandDb = 0.5;',
     ['DY-gc'], 'deadband 0.02 -> 0.5 dB'),
    ('V15', '42', FH, 'addDynamics (v, 1, -8.0f, -30.0f, true, 1.0f, 80.0f); }', 'addDynamics (v, 1, -3.0f, -30.0f, true, 1.0f, 80.0f); }',
     ['FC2d'], 'De-ess range -8 -> -3 dB'),
    ('V16', 'full', PP, 'state.setProperty ("stateVersion", 2, nullptr);', 'state.setProperty ("stateVersion", 1, nullptr);',
     ['S6'], 'the save writes stateVersion 1'),
    ('D1', 'dm', DM, 'settings.gainDbEff = eq::offsetGainDb (e.input.settings.gainDbEff, e.liveDb);',
     'settings.gainDbEff = eq::offsetGainDb (e.input.settings.gainDbEff, e.rangeEffDb);',
     ['G9b'], 'live design made at the range (live = span)'),
    ('D2', 'dm', DM, 'settings.gainDbEff = eq::offsetGainDb (e.input.settings.gainDbEff, e.rangeEffDb);',
     'settings.gainDbEff = eq::offsetGainDb (e.input.settings.gainDbEff, -e.rangeEffDb);',
     ['G9b'], 'span design with the range sign flipped'),
    ('D3', 'dm', DM, 'appendDesign (e.spanDesign, spanSections, spanOnePoles);', 'appendDesign (e.design, spanSections, spanOnePoles);',
     ['G9b'], 'packet span arrays written from the static design'),
]

# Page mutants: (id, old, new, target row, checks (substring) that must FAIL, desc)
S = [
    ('PG0', None, None, None, [], 'no edit (control)'),
    ('PG1', "        if (!(Math.abs(dyn.liveDb) >= DYN_RING_LIVE_DB)) cx.setLineDash([2, 2]);",
     "        if (Math.abs(dyn.liveDb) >= DYN_RING_LIVE_DB) cx.setLineDash([2, 2]);",
     'E-dyn-ring', ['b03 armed + live: one solid ring', 'b07 armed, idle: one dashed ring'], 'ring solid / dashed inverted'),
    ('PG2', "            const R = live.get(b) || S;           // the band curve plays the live response when there is one",
     "            const R = S;",
     'E-dyn-static', ['b03: the live line'], 'band curve drawn static while a live packet exists (composite still live)'),
    ('PG3', "    const parts = FIELD_FORMAT[key](st.getScaledValue() + offset);", "    const parts = FIELD_FORMAT[key](st.getScaledValue());",
     'E-dyn-auto', ['Auto on (host)'], 'Auto on: the unit says rel, the number stays raw'),
    ('PG4', "        auto.classList.toggle('off', !hasGain);", "        auto.classList.toggle('off', false);",
     'E-dyn-off', ['type 3 (gainless)'], 'Auto button not disabled on the gainless types'),
    ('PG5', "    if (!dyn || !(Math.abs(dyn.liveDb) >= DYN_RING_LIVE_DB) || !TYPE_HAS_GAIN[bandChoice(b, 'type')]) return null;",
     "    if (!dyn || !TYPE_HAS_GAIN[bandChoice(b, 'type')]) return null;",
     'E-dyn-ghost', ['no ghost on b05 (unarmed) or b07'], 'ghost drawn on an idle armed band'),
]

ROW = re.compile(r'^\s+\[(PASS|FAIL)\] (\S+)\s')
FLAGS = {'dy': ['--rowsdy'], '42': ['--rows42'], 'dm': ['--rowsdm'], 'full': ['--lid-dir', SESS]}


def apply(root, path, old, new):
    if not path:
        return None
    t = os.path.join(root, path)
    text = open(t, encoding='utf-8', newline='').read()
    n = text.count(old)
    if n != 1:
        return 'edit applies %d times' % n
    open(t, 'w', encoding='utf-8', newline='').write(text.replace(old, new))
    return None


def run_h(m):
    mid, mode, path, old, new, rows, desc = m
    os.makedirs(TMP, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='opeq-dynv-%s-' % mid, dir=TMP)
    shutil.copytree(PLUGIN + '/Source', tmp + '/Source')
    os.makedirs(tmp + '/tests/render-harness')
    shutil.copy(PLUGIN + '/tests/render-harness/main.cpp', tmp + '/tests/render-harness/main.cpp')
    err = apply(tmp, path, old, new)
    if err:
        return {'id': mid, 'desc': desc, 'error': err}
    if os.environ.get('DRY'):
        shutil.rmtree(tmp, ignore_errors=True)
        return {'id': mid, 'desc': desc, 'verdict': 'DRY ok'}
    env = dict(os.environ, SRC_DIR=tmp + '/Source', MAIN=tmp + '/tests/render-harness/main.cpp', OUT_DIR=tmp + '/out')
    t0 = time.time()
    b = subprocess.run(['bash', BUILD_SCRATCH], env=env, capture_output=True, text=True)
    if b.returncode != 0:
        return {'id': mid, 'desc': desc, 'error': 'build failed: ' + (b.stdout + b.stderr)[-600:]}
    t1 = time.time()
    r = subprocess.run([tmp + '/out/harness'] + FLAGS[mode], cwd=PLUGIN, capture_output=True, text=True, timeout=3000)
    got = {}
    for line in r.stdout.splitlines():
        mm = ROW.match(line)
        if mm:
            # two rows can share an id (S6 is both a state row and a NaN row): the id
            # FAILs when any of its rows does, and the failing line is the evidence
            if mm.group(2) not in got or (mm.group(1) == 'FAIL' and got[mm.group(2)][0] != 'FAIL'):
                got[mm.group(2)] = (mm.group(1), line.strip()[:500])
    extra = {}
    if mode == 'dm':
        d = tmp + '/g9'
        os.makedirs(d)
        g = subprocess.run([tmp + '/out/harness', '--dump-g9', d], cwd=PLUGIN, capture_output=True, text=True, timeout=1200)
        n = subprocess.run(['node', PLUGIN + '/tests/g9b/g9b.mjs', PLUGIN + '/Source/ui/public/index.html', d],
                           capture_output=True, text=True, timeout=1200)
        tail = [l for l in (n.stdout + n.stderr).splitlines() if l.strip()]
        got['G9b'] = ('PASS' if (g.returncode == 0 and n.returncode == 0) else 'FAIL',
                      'dump rc %d, g9b.mjs rc %d: %s' % (g.returncode, n.returncode, ' | '.join(tail[-6:])[:900]))
        extra['g9b_fail_lines'] = [l.strip()[:300] for l in tail if 'FAIL' in l][:12]
    shutil.rmtree(tmp, ignore_errors=True)
    fails = sorted(k for k, v in got.items() if v[0] == 'FAIL')
    if mid.startswith('control'):
        verdict = ('control PASS %d rows' % len(got)) if got and not fails else 'control FAIL'
    else:
        caught = [k for k in rows if got.get(k, ('MISSING',))[0] == 'FAIL']
        if len(caught) == len(rows):
            verdict = 'CAUGHT by ' + ','.join(caught)
        elif caught:
            verdict = 'PARTIAL ' + ','.join(caught)
        elif fails:
            verdict = 'OTHER (target passes) caught by ' + ','.join(fails)
        else:
            verdict = 'SURVIVED'
    res = {'id': mid, 'mode': mode, 'desc': desc, 'targets': rows, 'verdict': verdict, 'fails': fails, 'rows': len(got),
           'harness_rc': r.returncode, 'build_s': round(t1 - t0), 'run_s': round(time.time() - t1),
           'evidence': {k: got[k][1] for k in set(rows) | set(fails) if k in got}}
    res.update(extra)
    return res


def bench_setup():
    src = TMP + '/bench-src'
    shutil.rmtree(src, ignore_errors=True)
    shutil.copytree(PLUGIN + '/Source', src)
    bd = TMP + '/bench-mut'
    if not os.path.isdir(bd):
        c = subprocess.run(['cmake', '-S', BENCH, '-B', bd, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release', '-DPEQ_SRC=' + src],
                           capture_output=True, text=True)
        if c.returncode:
            sys.exit('bench configure failed: ' + c.stdout[-800:] + c.stderr[-800:])
    return src, bd


def run_s(m, src, bd):
    mid, old, new, row, checks, desc = m
    shutil.copy(PLUGIN + '/' + HTML, src + '/ui/public/index.html')
    err = apply(src, 'ui/public/index.html', old, new) if old else None
    if err:
        return {'id': mid, 'desc': desc, 'error': err}
    b = subprocess.run(['cmake', '--build', bd], capture_output=True, text=True)
    if b.returncode:
        return {'id': mid, 'desc': desc, 'error': 'build failed: ' + (b.stdout + b.stderr)[-600:]}
    lock = BENCH + '/lockstate'
    while subprocess.run([lock], capture_output=True, text=True).stdout.strip() != '0':
        time.sleep(20)
    out = TMP + '/bench-%s.json' % mid
    exe = bd + '/EditorBench_artefacts/Release/EditorBench.app/Contents/MacOS/EditorBench'
    # A freshly linked binary's first launch can miss the bench's page-start
    # timeouts (pageReady / secondFrame, cycle 0) and every later row then reads a
    # dead page: seen on the unmutated control with the machine loaded (the same
    # binary passed on its second launch). Such a run is VOID and is repeated; the
    # harness runs wait first (quiet), as execute's runner does.
    voids = 0
    while True:
        while subprocess.run(['pgrep', '-f', 'render-harness|out/harness|pluginval|EditorBench.app'], capture_output=True).returncode == 0:
            time.sleep(15)
        if os.path.exists(out):
            os.remove(out)
        subprocess.run(['caffeinate', '-d', '-u', '-i', exe, '--onlydyn', '--cycles', '1', '--reps', '1', '--idle', '1', '--nosize',
                        '--out', out, '-NSAppSleepDisabled', 'YES'], capture_output=True, text=True, timeout=900)
        locked = subprocess.run([lock], capture_output=True, text=True).stdout.strip()
        try:
            doc = json.load(open(out))
            allrows = doc.get('rows', {})
        except Exception as e:
            return {'id': mid, 'desc': desc, 'error': 'no JSON: %s' % e}
        started = not any(t.startswith('pageReady') or t.startswith('secondFrame') for t in doc.get('timeouts', []))
        if (started and locked == '0') or voids >= 3:
            break
        voids += 1
    # functional rows only: the two fps rows are never scored
    cs = {}
    for rk, rv in allrows.items():
        if not rk.startswith('E-dyn') or rk.startswith('E-dyn-fps') or not isinstance(rv, dict):
            continue
        for ck, cv in rv.items():
            if isinstance(cv, dict) and 'pass' in cv:
                cs[rk + ' / ' + ck] = cv
    bad = sorted(k for k, v in cs.items() if not v['pass'])
    if not old:
        verdict = 'control PASS %d/%d functional checks' % (len(cs) - len(bad), len(cs)) if cs and not bad else 'control FAIL %s' % bad
    else:
        want = [c for c in checks]
        hit = [c for c in want if any(k.startswith(row + ' / ') and c in k for k in bad)]
        verdict = ('CAUGHT by ' + row if len(hit) == len(want) else 'PARTIAL ' + row if hit else
                   ('OTHER (target passes)' if bad else 'SURVIVED')) + ' (%d/%d functional checks fail)' % (len(bad), len(cs))
    return {'id': mid, 'desc': desc, 'targets': [row] if row else [], 'target_checks': checks, 'verdict': verdict, 'failing': bad,
            'lockedAfter': locked, 'voidRuns': voids, 'pageStarted': started, 'timeouts': doc.get('timeouts', []), 'evidence': {k: str(cs[k].get('detail'))[:400] for k in bad}}


def main():
    args = sys.argv[1:]
    jobs = 1
    if args[:1] == ['-j']:
        jobs = int(args[1]); args = args[2:]
    only = set(args)
    res = {}
    if os.path.exists(OUT):
        for x in json.load(open(OUT)):
            res[x['id']] = x

    def done(x):
        res[x['id']] = x
        print('%-13s %s' % (x['id'], x.get('error') or x['verdict']), flush=True)
        order = [m[0] for m in H] + [m[0] for m in S]
        json.dump([res[k] for k in order if k in res], open(OUT, 'w'), indent=1, ensure_ascii=False)

    hs = [m for m in H if (not only and not os.environ.get('PAGE_ONLY')) or m[0] in only]
    with ThreadPoolExecutor(max_workers=jobs) as ex:
        for x in ex.map(run_h, hs):
            done(x)
    ss = [m for m in S if (not only and not os.environ.get('HARNESS_ONLY')) or m[0] in only]
    if ss and not os.environ.get('DRY'):
        src, bd = bench_setup()
        for m in ss:
            done(run_s(m, src, bd))
        shutil.copy(PLUGIN + '/' + HTML, src + '/ui/public/index.html')


if __name__ == '__main__':
    main()
