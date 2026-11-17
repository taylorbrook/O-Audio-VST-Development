#!/usr/bin/env python3
"""VERIFY 4.2 mutation run. None of these mutants is among execute's (V9, V10, V12, V14).

harness scorer (C1 - C6): FactoryPresets.h content mutants against the new
content rows. Scratch copy of Source/ + main.cpp, built with execute-4.1's
build-scratch-harness.sh, run with --rows42. CAUGHT when every target row FAILs.
The FC2 target is the point: FC1 (the pin) catches any value drift, so FC2 must
catch each defining-feature break on its own.

bench scorer (S0 - S6): the Shift-to-listen page change (SUMMARY-4.2 deviation 1)
against E-listen42. A scratch copy of Source/ is the bench's PEQ_SRC (one build
dir, index.html swapped per mutant, incremental rebuild), run --only41. CAUGHT
when every named E-listen42 check FAILs.
"""
import json, os, shutil, subprocess, sys, tempfile, time

REPO = '/Users/taylorbrook/Dev/VST-development'
PLUGIN = REPO + '/plugins/O-ParametricEQ'
EX41 = PLUGIN + '/.planning/stages/4-polish/execute-4.1/mutants'
HERE = os.path.dirname(os.path.abspath(__file__))
BENCH = HERE + '/editor-bench'
TMP = os.environ.get('MUT_TMP', HERE)
FH = 'Source/FactoryPresets.h'
HTML = 'Source/ui/public/index.html'

H = [
    ('control-h', None, None, None, [], 'no edit'),
    ('C1', FH, '          v.push_back ({ "auto_gain", 1.0f }); }', '          }',
     ['FC2'], 'Telephone loses auto gain'),
    ('C2', FH, '          addBand (v, 3, notch, 180.0f, 0.0f, 30.0f, s12);', '          addBand (v, 3, notch, 175.0f, 0.0f, 30.0f, s12);',
     ['FC2'], 'Hum Notch 60 Hz b03 180 -> 175 Hz (not a harmonic)'),
    ('C3', FH, '          addBand (v, 1, highShelf, 12000.0f, 3.0f, 1.0f, s12); }', '          addBand (v, 1, highShelf, 12000.0f, -3.0f, 1.0f, s12); }',
     ['FC2'], 'Air Shelf gain +3 -> -3 dB'),
    ('C4', FH, '          addBand (v, 1, lowCut, 120.0f, 0.0f, 1.0f, s24, side); }', '          addBand (v, 1, lowCut, 120.0f, 0.0f, 1.0f, s24, mid); }',
     ['FC2', 'FP5m'], 'Mono Low End cut on Mid instead of Side'),
    ('C5', FH, '          addBand (v, 2, tiltShelf, 1000.0f, 2.0f, 1.0f, s6); }', '          addBand (v, 2, tiltShelf, 1000.0f, 4.0f, 1.0f, s6); }',
     ['FC2'], 'Gentle Master Tilt span 2 -> 4 dB (|g| <= 3)'),
    ('C6', FH, '          addBand (v, 2, bell,      280.0f,  -2.5f, 1.2f, s12);', '          addBand (v, 2, bell,      280.0f,  2.5f, 1.2f, s12);',
     ['FC2'], 'Vocal Presence b02 cut -> boost (gain-sign sequence)'),
]

# Page mutants: (id, old, new, E-listen42 checks that must FAIL, desc)
S = [
    ('S0', None, None, [], 'no edit (control)'),
    ('S1', '        dragShift(e.shiftKey);                  // Shift-click: listen from the press\n', '',
     ['(b) Shift-press on node 3, held, no movement: 2', '(d) Shift-press: 2'], 'Shift at the press ignored'),
    ('S2', "    window.addEventListener('keyup', onShiftKey);\n", '',
     ['(c) Shift up while held: -1'], 'keyup listener dropped'),
    ('S3', "    window.addEventListener('keydown', onShiftKey);\n", '',
     ['(c) Shift down while held: 2'], 'keydown listener dropped'),
    ('S4', '        if (!d) return;\n        dragShift(e.shiftKey);\n', '        if (!d) return;\n',
     ['(d) a move with shiftKey false: -1'], 'moves ignore e.shiftKey'),
    ('S5', '        ui.dragListen = 0;                      // back to the latch, or off\n', '',
     ['(b) release: -1'], 'release leaves the drag listen on'),
    ('S6', '        const want = down ? d.b : 0;\n', '        const want = d.b;\n',
     ['(a) plain drag band 3 past the threshold: listen off during'], 'any held node solos (Shift ignored)'),
]

ROW = __import__('re').compile(r'^\s+\[(PASS|FAIL)\] (\S+)\s')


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
    mid, path, old, new, rows, desc = m
    tmp = tempfile.mkdtemp(prefix='opeq-v42-%s-' % mid, dir=TMP)
    shutil.copytree(PLUGIN + '/Source', tmp + '/Source')
    os.makedirs(tmp + '/tests/render-harness')
    shutil.copy(PLUGIN + '/tests/render-harness/main.cpp', tmp + '/tests/render-harness/main.cpp')
    err = apply(tmp, path, old, new)
    if err:
        return {'id': mid, 'desc': desc, 'error': err}
    env = dict(os.environ, SRC_DIR=tmp + '/Source', MAIN=tmp + '/tests/render-harness/main.cpp', OUT_DIR=tmp + '/out')
    b = subprocess.run(['bash', EX41 + '/build-scratch-harness.sh'], env=env, capture_output=True, text=True)
    if b.returncode != 0:
        return {'id': mid, 'desc': desc, 'error': 'build failed: ' + (b.stdout + b.stderr)[-600:]}
    r = subprocess.run([tmp + '/out/harness', '--rows42'], cwd=PLUGIN, capture_output=True, text=True, timeout=1200)
    got = {}
    for line in r.stdout.splitlines():
        mm = ROW.match(line)
        if mm:
            got[mm.group(2)] = (mm.group(1), line.strip()[:600])
    shutil.rmtree(tmp, ignore_errors=True)
    fails = [k for k, v in got.items() if v[0] == 'FAIL']
    if mid.startswith('control'):
        verdict = 'control PASS' if got and not fails else 'control FAIL'
    else:
        caught = [k for k in rows if got.get(k, ('MISSING',))[0] == 'FAIL']
        verdict = 'CAUGHT by ' + ','.join(caught) if len(caught) == len(rows) else \
                  ('PARTIAL ' + ','.join(caught) if caught else 'SURVIVED')
    return {'id': mid, 'desc': desc, 'targets': rows, 'verdict': verdict, 'fails': fails,
            'evidence': {k: got[k][1] for k in set(rows) | set(fails) if k in got}}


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
    mid, old, new, checks, desc = m
    shutil.copy(PLUGIN + '/' + HTML, src + '/ui/public/index.html')
    err = apply(src, 'ui/public/index.html', old, new) if old else None
    if err:
        return {'id': mid, 'desc': desc, 'error': err}
    b = subprocess.run(['cmake', '--build', bd], capture_output=True, text=True)
    if b.returncode:
        return {'id': mid, 'desc': desc, 'error': 'build failed: ' + (b.stdout + b.stderr)[-600:]}
    while subprocess.run([BENCH + '/lockstate'], capture_output=True, text=True).stdout.strip() != '0':
        time.sleep(20)
    out = TMP + '/bench-%s.json' % mid
    exe = bd + '/EditorBench_artefacts/Release/EditorBench.app/Contents/MacOS/EditorBench'
    subprocess.run(['caffeinate', '-d', '-u', '-i', exe, '--only41', '--cycles', '1', '--reps', '1', '--idle', '0', '--nosize',
                    '--out', out, '-NSAppSleepDisabled', 'YES'], capture_output=True, text=True, timeout=900)
    locked = subprocess.run([BENCH + '/lockstate'], capture_output=True, text=True).stdout.strip()
    try:
        rows = json.load(open(out)).get('rows', {}).get('E-listen42', {})
    except Exception as e:
        return {'id': mid, 'desc': desc, 'error': 'no JSON: %s' % e}
    cs = {k: v for k, v in rows.items() if isinstance(v, dict) and 'pass' in v}
    bad = sorted(k for k, v in cs.items() if not v['pass'])
    if not old:
        verdict = 'control PASS %d/%d' % (len(cs) - len(bad), len(cs)) if cs and not bad else 'control FAIL %s' % bad
    else:
        caught = [c for c in checks if c in cs and not cs[c]['pass']]
        verdict = ('CAUGHT by E-listen42' if len(caught) == len(checks) else 'PARTIAL' if caught else 'SURVIVED') + \
                  ' (%d/%d checks fail)' % (len(bad), len(cs))
    return {'id': mid, 'desc': desc, 'targets': checks, 'verdict': verdict, 'failing': bad,
            'lockedAfter': locked, 'evidence': {k: cs[k].get('detail') for k in bad}}


def main():
    only = set(sys.argv[1:])
    res = []
    for m in H:
        if not only or m[0] in only:
            x = run_h(m); res.append(x); print('%-10s %s' % (x['id'], x.get('error') or x['verdict']), flush=True)
    if not only or any(k.startswith('S') for k in only):
        src, bd = bench_setup()
        for m in S:
            if not only or m[0] in only:
                x = run_s(m, src, bd); res.append(x); print('%-10s %s' % (x['id'], x.get('error') or x['verdict']), flush=True)
        shutil.copy(PLUGIN + '/' + HTML, src + '/ui/public/index.html')
    json.dump(res, open(HERE + '/mutants42v-results.json', 'w'), indent=1, ensure_ascii=False)


if __name__ == '__main__':
    main()
