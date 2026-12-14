#!/usr/bin/env python3
# faults22.py: planted faults on #4585's G2 form (vH-final.patch over 6c1f88af9), each an exact one-occurrence
# replacement that keeps every variable used (-Werror); built (Develop) in wt-trial4645 and test-tape run from there.
import subprocess, sys, os
W = '/home/user/buster/build/wt-trial4645'
OUT = '/home/user/buster/build/selfhost-4252/faults22'
PATCH = '/home/user/buster/build/selfhost-4252/bin22/vH-final.patch'
T = 'src/buster/compiler/c_tape_types.c'
C = 'src/buster/compiler/c_tape_cc.c'
faults = [
    ('F1', T, 'out->attributes_after |= (uint8_t)out->function_params;', 'out->attributes_after |= (uint8_t)(out->function_params & 0u);'),
    ('F2', T, '                out->function_params = false;\n', '                out->function_params = (bool)(out->function_params | (cc->pos == 0u));\n'),
    ('F3', C, 'const bool refused = local || attributes_after == 0;', 'const bool refused = local || attributes_after != 0;'),
    ('F4', C, 'const bool refused = local || attributes_after == 0;', 'const bool refused = ((uint32_t)local & 0u) != 0u || attributes_after == 0;'),
    ('F5', C, '    if (cc->header_missing != NULL)\n    {\n        tape_cc_bail(cc, "attributes after', '    if (cc->header_missing != NULL && cc->pos == UINT32_MAX)\n    {\n        tape_cc_bail(cc, "attributes after'),
    ('F7', T, 'else if (action >= (uint32_t)TAPE_ATTRIBUTE_CONSTRUCTOR)', 'else if (action > (uint32_t)TAPE_ATTRIBUTE_CONSTRUCTOR)'),
    ('F8', T, '    if (action == TAPE_ATTRIBUTE_WEAKREF)\n    {\n        tape_cc_attribute_weakref(', '    if (action == TAPE_ATTRIBUTE_COUNT)\n    {\n        tape_cc_attribute_weakref('),
    ('F9', T, '    else if (action == TAPE_ATTRIBUTE_NO_BUILTIN)\n    {\n        tape_cc_attribute_no_builtin(', '    else if (action == TAPE_ATTRIBUTE_COUNT)\n    {\n        tape_cc_attribute_no_builtin('),
    ('F10', C, '        more = keyword == TAPE_KW_ATTRIBUTE || keyword == TAPE_KW_ASM || keyword == TAPE_KW_ALIGNAS;', '        more = (keyword == TAPE_KW_ATTRIBUTE && start == UINT32_MAX) || keyword == TAPE_KW_ASM || keyword == TAPE_KW_ALIGNAS;'),
    ('F12', C, '        if (depth == 2u && (previous == TAPE_LPAREN || previous == TAPE_COMMA) && kind != TAPE_RPAREN && kind != TAPE_COMMA)\n        {\n            gcc = true;', '        if (depth == 3u && (previous == TAPE_LPAREN || previous == TAPE_COMMA) && kind != TAPE_RPAREN && kind != TAPE_COMMA)\n        {\n            gcc = true;'),
    ('F13', C, 'gcc = strlen(clang_own[i]) != length || memcmp(clang_own[i], name, length) != 0;', 'gcc = strlen(clang_own[i]) != length || memcmp(clang_own[i], name, length) != 0 || i < 100u;'),
]
only = set(sys.argv[1:])
os.makedirs(OUT, exist_ok=True)
def run(args, **kw):
    return subprocess.run(args, **kw)
for name, path, old, new in faults:
    if only and name not in only:
        continue
    run(['git', '-C', W, 'checkout', '-q', '6c1f88af9', '--', '.'], check=True)
    run(['git', '-C', W, 'checkout', '-q', '--detach', '6c1f88af9'], check=True)
    run(['git', '-C', W, 'apply', PATCH], check=True)
    full = os.path.join(W, path)
    text = open(full).read()
    count = text.count(old)
    if count != 1:
        print(f'{name}: pattern found {count} times, not planted', flush=True)
        continue
    open(full, 'w').write(text.replace(old, new))
    with open(f'{OUT}/{name}.diff', 'w') as f:
        run(['git', '-C', W, 'diff', '--', path], stdout=f)
    with open(f'{OUT}/{name}-build.log', 'w') as f:
        built = run(['./build.sh'], cwd=W, stdout=f, stderr=subprocess.STDOUT).returncode == 0
    if not built:
        print(f'{name}: build failed', flush=True)
        continue
    with open(f'{OUT}/{name}-test.log', 'w') as f:
        status = run(['timeout', '600', './build/compiler', 'test-tape'], cwd=W, stdout=f, stderr=subprocess.STDOUT).returncode
    lines = [l for l in open(f'{OUT}/{name}-test.log', errors='replace') if l.startswith('test-tape: ')]
    failing = [l for l in lines if 'expected' in l or 'reason' in l or 'wrote' in l and 'should' in l or 'fail' in l]
    first = failing[0].strip()[:220] if failing else (lines[0].strip()[:220] if lines else '')
    print(f'{name}: ' + ('caught, exit %d: %s' % (status, first) if status != 0 else 'SURVIVED'), flush=True)
run(['git', '-C', W, 'checkout', '-q', '6c1f88af9', '--', '.'])
