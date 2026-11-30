#!/usr/bin/env python3
# Plants one fault at a time in ir_licm_place, rebuilds, runs the tests, restores the file from the commit.
import subprocess, sys, os
R = '/home/user/buster'
S = '/tmp/claude-0/-home-user/91f3cc9a-6732-5d15-883c-dc74c77503d6/scratchpad'
C = S + '/corpus'
P = R + '/src/buster/compiler/ir_optimize_licm.c'
mutants = [
    ('extra-not-renumbered', 'view->extra[word] = value - lo < hi - lo ? values[value] : value;', 'view->extra[word] = value;'),
    ('c-not-renumbered', '        for (uint32_t k = 0; k < 3; k += 1)\n        {\n            const __m512i bit', '        for (uint32_t k = 0; k < 2; k += 1)\n        {\n            const __m512i bit'),
    ('group-reversed', 'values[groups[starts[target] - count + k]] = place + k;', 'values[groups[starts[target] - count + k]] = place + (count - 1 - k);'),
    ('range-short', 'const uint32_t hi = (movers[moved - 1] > last ? movers[moved - 1] : last) + 1;', 'const uint32_t hi = (movers[moved - 1] > last ? movers[moved - 1] : last);'),
    ('mover-no-shift', '                delta -= at_mover;', '                delta -= 0;'),
    ('offsets-unshifted', '_mm512_add_epi32(offsets, _mm512_maskz_loadu_epi32(valid, shift + first))', 'offsets'),
    ('range-test-short', '_mm512_mask_cmplt_epu32_mask(used, _mm512_sub_epi32(operand, low), width)', '_mm512_mask_cmplt_epu32_mask(used, _mm512_sub_epi32(operand, low), _mm512_sub_epi32(width, _mm512_set1_epi32(1)))'),
    ('debug-origin-kept', 'view.debug->origins[values[movers[k]]] = BUSTER_IR_NONE;', 'view.debug->origins[values[movers[k]]] = view.debug->origins[values[movers[k]]];'),
]
only = sys.argv[1:]
sq = ['--predefines', C + '/provenance/gnu17-pinned-predefines.txt', '--target=x86_64-linux-gnu', '-march=znver5', '-std=gnu17', '-nostdinc',
      '-isystem', C + '/headers/usr/lib/clang/23/include', '-isystem', C + '/headers/usr/local/include', '-isystem', C + '/headers/usr/include']
subset = [R + '/build/c-testsuite/tests/single-exec/%s.c' % l.strip() for l in open(R + '/tests/c-testsuite/subset.txt') if l.strip().isdigit()]
original = open(P).read()
env = dict(os.environ, BUSTER_TOOLCHAIN='path', SOURCE_DATE_EPOCH='1792454400')
def run(args, timeout=1200):
    try:
        r = subprocess.run(args, cwd=R, env=env, capture_output=True, text=True, timeout=timeout)
        return r.returncode, (r.stdout + r.stderr)[-600:]
    except subprocess.TimeoutExpired:
        return 'timeout', ''
for name, old, new in mutants:
    if only and name not in only:
        continue
    assert original.count(old) == 1, name
    open(P, 'w').write(original.replace(old, new))
    try:
        b, out = run(['./build.sh', '--config', 'Release', '--jobs', '4'], 1800)
        if b != 0:
            print(name, 'BUILD FAILED', out, flush=True)
            continue
        results = {}
        results['test-ir-licm'] = run(['./build/compiler', 'test-ir-licm'])[0]
        results['passes-subset'] = run(['./build/compiler', 'test-ir-source', '--passes'] + subset)[0]
        results['passes-sqlite'] = run(['./build/compiler', 'test-ir-source', '--passes', '--no-default-config'] + sq + [C + '/sqlite/sqlite3.c'])[0]
        objects = []
        for flags in ([], ['--tier1-passes=+licm'], ['-g'], ['--tier1-passes=+licm', '-g']):
            rc, _ = run(['./build/compiler'] + sq + ['--tier1', '-O2'] + flags + ['-c', C + '/sqlite/sqlite3.c', '-o', S + '/mutant.o'])
            rb, _ = run([S + '/compiler-base'] + sq + ['--tier1', '-O2'] + flags + ['-c', C + '/sqlite/sqlite3.c', '-o', S + '/mutant-base.o'])
            same = rc == 0 and rb == 0 and open(S + '/mutant.o', 'rb').read() == open(S + '/mutant-base.o', 'rb').read()
            objects.append('same' if same else 'rc=%s' % rc if rc != 0 else 'differ')
        results['sqlite-objects'] = ','.join(objects)
        print(name, results, flush=True)
    finally:
        open(P, 'w').write(original)
print('done', flush=True)
