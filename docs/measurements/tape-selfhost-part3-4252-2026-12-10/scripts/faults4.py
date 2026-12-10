#!/usr/bin/env python3
# faults4.py BASE [NAME...]: planted faults on #4252 parts 2+3 and the #4748 fix, each a literal replacement that must
# occur exactly once in BASE's tree (faults3.sh's sed lost those with `||`). Each is built (Develop) in wt-trial4645 and
# test-tape run, with --cross-check where marked X and the tests/ differential where marked D; a failure is "caught".
import subprocess, sys, os
W = '/home/user/buster/build/wt-trial4645'
OUT = '/home/user/buster/build/selfhost-4252/faults4'
E = 'src/buster/compiler/c_tape_expr.c'; T = 'src/buster/compiler/c_tape_types.c'; C = 'src/buster/compiler/c_tape_cc.c'
D = 'src/buster/compiler/c_tape_dwarf.c'; V = 'src/buster/compiler/c_tape_vector.c'; G = 'src/buster/compiler/c_tape_front.c'
faults = [
    ('P1', '-', [(E, '(binding.sym & BUSTER_TAPE_LOCAL_PARAM) != 0;', '(binding.sym & BUSTER_TAPE_LOCAL_PARAM) != 0 || cc != NULL;')]),
    ('P2', '-', [(E, '            names = names || !named_type;', '            names = names || !named_type || i != 0u;')]),
    ('P3', '-', [(E, '    if (answer < 0 && argc == 1u && (callee->index & 32u) != 0 && args->kind != TAPE_VALUE_IMM)', '    if (answer < 0 && argc == 1u && (callee->index & 32u) != 0 && args->kind != TAPE_VALUE_IMM && argc == 0u)')]),
    ('R1', '-', [(C, 'for (uint32_t index = f->index; index <= high && cc->bail == NULL; index += 1)', 'for (uint32_t index = f->index; index < high && cc->bail == NULL; index += 1)')]),
    ('R2', '-', [(C, 'last < index || (uint64_t)last >= f->count)', 'last < index || (uint64_t)last > f->count)')]),
    ('A1', '-', [(E, 'symbol->align > natural ? symbol->align : 0u;', 'symbol->align >= natural ? symbol->align : 0u;')]),
    ('N1', '-', [(T, '                counting = value.is_unsigned && next < 0;', '                counting = value.is_unsigned && next < 0 && value.is_unsigned == false;')]),
    ('N2', '-', [(T, '    return past ? BUSTER_TAPE_T_ULONG : tape_cc_enum_underlying(lowest, greatest);', '    return past && lowest > 0 ? BUSTER_TAPE_T_ULONG : tape_cc_enum_underlying(lowest, greatest);')]),
    ('N3', '-', [(T, '            implicit_past = next == (counting ? -1 : INT64_MAX);', '            implicit_past = next == (counting ? -2 : INT64_MAX);')]),
    ('N4', '-', [(D, '        const bool small = is_unsigned ? (uint64_t)enumerator->value < (UINT64_C(1) << 54)', '        const bool small = is_unsigned && false ? (uint64_t)enumerator->value < (UINT64_C(1) << 54)')]),
    ('M1', '-', [(E, 'const uint32_t condition = max ? (is_signed ? 0x4cu : 0x42u) : (is_signed ? 0x4fu : 0x47u);', 'const uint32_t condition = max ? (is_signed ? 0x4cu : 0x4cu) : (is_signed ? 0x4fu : 0x47u);')]),
    ('M2', '-', [(E, '            const bool new_value = (which >= 3u && which < 6u) || which >= 8u;', '            const bool new_value = (which >= 3u && which < 6u) || which > 8u;')]),
    ('M3', '-', [(E, '            const bool extreme = which >= 6u;', '            const bool extreme = which > 6u;')]),
    ('F1', '-', [(V, '    const uint32_t least = funnel ? 3u :', '    const uint32_t least = funnel ? 2u :')]),
    ('W1', 'X', [(E, '            if (from == TAPE_CLASS_F80 || tape_class_in(from, BUSTER_TAPE_CLASSES_COMPLEX | BUSTER_TAPE_CLASSES_WIDE128))', '            if (from == TAPE_CLASS_F80 || tape_class_in(from, BUSTER_TAPE_CLASSES_COMPLEX))')]),
    ('W2', 'X', [(E, '            if (tape_class_in(from, BUSTER_TAPE_CLASSES_COMPLEX | BUSTER_TAPE_CLASSES_WIDE128))', '            if (tape_class_in(from, BUSTER_TAPE_CLASSES_COMPLEX))')]),
    ('K1', 'D', [(G, '        names->at = q;\n    }\n}', '        names->at = q == q + 1 ? q : NULL;\n    }\n}')]),
    ('K3', 'D', [(G, 'found = same && (through == 0 || F->macro_of', 'found = same && (through == 0 || through < UINT32_MAX || F->macro_of')]),
    ('Q1', '-', [(C, 'tape_x_load_ops[mcls], TAPE_R10, y->reg, y->disp', 'tape_x_load_ops[mcls], TAPE_RCX, y->reg, y->disp'),
                 (C, 'tape_x_store_ops[mcls], TAPE_R10, TAPE_RAX, (int32_t)moff, 0u', 'tape_x_store_ops[mcls], TAPE_RCX, TAPE_RAX, (int32_t)moff, 0u')]),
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
