#!/usr/bin/env python3
# faults5.py BASE [NAME...]: (faults4.py's run with the review's faults) planted faults on #4252 parts 2+3, each a literal replacement that must
# occur exactly once in BASE's tree (faults3.sh's sed lost those with `||`). Each is built (Develop) in wt-trial4645 and
# test-tape run, with --cross-check where marked X and the tests/ differential where marked D; a failure is "caught".
import subprocess, sys, os
W = '/home/user/buster/build/wt-trial4645'
OUT = '/home/user/buster/build/selfhost-4252/faults5'
E = 'src/buster/compiler/c_tape_expr.c'; T = 'src/buster/compiler/c_tape_types.c'; C = 'src/buster/compiler/c_tape_cc.c'
D = 'src/buster/compiler/c_tape_dwarf.c'; V = 'src/buster/compiler/c_tape_vector.c'; G = 'src/buster/compiler/c_tape_front.c'
faults = [
    # The PR tree's inline-only mark record (sym_inline_low, c3892e75a): the declaration cache's validity test, and the
    # mark's lowest symbol never recorded.
    ('IL1', 'D', [(C, 'cc->sym_inline_low >= rec->sym_start &&', '(cc->sym_inline_low >= rec->sym_start || cc != NULL) &&')]),
    ('IL2', 'D', [(C, '        cc->sym_inline_low = sym < cc->sym_inline_low ? sym : cc->sym_inline_low;', '        cc->sym_inline_low = sym < cc->sym_inline_low && sym == UINT32_MAX ? sym : cc->sym_inline_low;')]),
    # Part 2's post-faults (faults/post/post-faults.py) that apply at c3892e75a: the library prototype test, and the open
    # scan's three calls in forms that keep every scan used.
    ('PL1', '-', [(C, '(type & BUSTER_TAPE_TYPE_DECORATION) == 0 && function->kind == TAPE_TYPE_FUNCTION && tape_cc_types_compatible', '(type & BUSTER_TAPE_TYPE_DECORATION) == 0 && (function->kind | 1u) != 0 && tape_cc_types_compatible')]),
    ('PL2', '-', [(C, '(type & BUSTER_TAPE_TYPE_DECORATION) == 0 && function->kind == TAPE_TYPE_FUNCTION && tape_cc_types_compatible', '(type & BUSTER_TAPE_TYPE_DECORATION & 0u) == 0 && function->kind == TAPE_TYPE_FUNCTION && tape_cc_types_compatible')]),
    ('PO1', '-', [(E, 'callee->sym = tape_cc_literal_scan(cc, open);', 'callee->sym = tape_cc_ice_scan(cc, open) | (0u & tape_cc_literal_scan(cc, open));')]),
    ('PO2', '-', [(E, '        tape_cc_prefetch_scan(cc, callee, open);\n    }\n    else if', '        callee->sym = tape_cc_ice_scan(cc, open);\n        if (callee->sym == UINT32_MAX)\n        {\n            tape_cc_prefetch_scan(cc, callee, open);\n        }\n    }\n    else if')]),
    ('PO3', '-', [(E, '        callee->sym = tape_cc_ice_scan(cc, open);\n    }\n}', '        callee->sym = 0u & tape_cc_ice_scan(cc, open);\n    }\n}')]),
    # Part 2's fourth unbuilt fault (h:ew-none, -Werror: `least` unused), in a form that keeps it used.
    ('EW1', 'D', [(V, 'const bool counted = argc >= least && argc <= most;', 'const bool counted = (argc >= least || least != UINT32_MAX) && argc <= most;')]),
]
base = sys.argv[1]
only = set(sys.argv[2:])
os.makedirs(OUT, exist_ok=True)
K = '/home/user/buster/build/corpus'
corpus = ['--predefines', K + '/provenance/gnu17-pinned-predefines.txt', '--target=x86_64-linux-gnu', '-march=znver5', '-std=gnu17', '-nostdinc',
          '-isystem', K + '/headers/usr/lib/clang/23/include', '-isystem', K + '/headers/usr/local/include', '-isystem', K + '/headers/usr/include']
def run(cmd, log, timeout=1500):
    with open(log, 'w') as f:
        try:
            return subprocess.run(cmd, cwd=W, stdout=f, stderr=subprocess.STDOUT, timeout=timeout).returncode
        except subprocess.TimeoutExpired:
            return 124
for name, mode, edits in faults:
    if only and name not in only:
        continue
    subprocess.run(['git', '-C', W, 'checkout', '-q', '--detach', base], check=True)
    subprocess.run(['git', '-C', W, 'checkout', '-q', base, '--', '.'], check=True)
    applied = True
    for path, old, new in edits:
        full = W + '/' + path
        s = open(full).read()
        if s.count(old) != 1:
            applied = False
            break
        open(full, 'w').write(s.replace(old, new))
    if not applied:
        print(f'{name}: pattern not applied', flush=True)
        continue
    # (A log an earlier run left would be read as this one's.)
    for suffix in ('build', 'test', 'differential'):
        if os.path.exists(f'{OUT}/{name}-{suffix}.log'):
            os.remove(f'{OUT}/{name}-{suffix}.log')
    if run(['./build.sh'], f'{OUT}/{name}-build.log', 3600) != 0:
        print(f'{name}: build failed', flush=True)
        continue
    flags = ['--cross-check'] if mode == 'X' else []
    status = run(['./build/compiler', 'test-tape'] + flags, f'{OUT}/{name}-test.log')
    if status == 0 and mode == 'D':
        status = run(['./build/compiler', 'test-tape', '--differential', '--jobs', '4', '--tape-ceiling', '0', '--tape-floor', '1', 'tests', '--'] + corpus, f'{OUT}/{name}-differential.log')
    log = f'{OUT}/{name}-differential.log' if mode == 'D' and os.path.exists(f'{OUT}/{name}-differential.log') and status != 0 else f'{OUT}/{name}-test.log'
    first = next((l.strip()[:220] for l in open(log, errors='replace') if l.startswith('test-tape: ')), '')
    print(f'{name}: caught {first}' if status != 0 else f'{name}: SURVIVED', flush=True)
subprocess.run(['git', '-C', W, 'checkout', '-q', base, '--', '.'], check=True)
