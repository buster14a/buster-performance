#!/usr/bin/env python3
# faults23.py: planted faults in the rarer attributes' record (TapeRareAttributes) at the G2 follow-up's head befea5ce2,
# each an exact one-occurrence replacement that keeps every variable used (-Werror); built (Develop) in wt-trial4645
# and test-tape run from there.
import subprocess, sys, os
W = '/home/user/buster/build/wt-trial4645'
OUT = '/home/user/buster/build/selfhost-4252/faults23'
BASE = 'befea5ce2'
T = 'src/buster/compiler/c_tape_types.c'
C = 'src/buster/compiler/c_tape_cc.c'
faults = [
    ('R1', T, 'return attributes->rare != 0 ? cc->rare + (attributes->rare - 1u) : &tape_rare_none;', 'return attributes->rare != 0 ? cc->rare + (attributes->rare - 0u) : &tape_rare_none;'),
    ('R2', T, 'else if (cc->rare != NULL && cc->rare_count < BUSTER_TAPE_RARE_MAX)', 'else if (cc->rare != NULL && cc->rare_count <= BUSTER_TAPE_RARE_MAX)'),
    ('R3', C, '        memset((uint8_t*)cc + offsetof(TapeCC, builtin_made_zeros), 0, offsetof(TapeCC, cleanups) - offsetof(TapeCC, builtin_made_zeros));\n', '        TapeRareAttributes* const kept_rare = cc->rare;\n        const uint32_t kept_rare_count = cc->rare_count;\n        memset((uint8_t*)cc + offsetof(TapeCC, builtin_made_zeros), 0, offsetof(TapeCC, cleanups) - offsetof(TapeCC, builtin_made_zeros));\n        cc->rare = kept_rare;\n        cc->rare_count = kept_rare_count;\n'),
    ('R4', T, '        *rare = (TapeRareAttributes){ 0 };\n', '        rare->string_params |= 0u;\n'),
    ('R5', T, '        attributes->rare = cc->rare_count;\n', '        attributes->rare = cc->rare_count - (uint32_t)(cc->rare_count > 1u);\n'),
]
only = set(sys.argv[1:])
os.makedirs(OUT, exist_ok=True)
def run(args, **kw):
    return subprocess.run(args, **kw)
for name, path, old, new in faults:
    if only and name not in only:
        continue
    run(['git', '-C', W, 'checkout', '-q', BASE, '--', '.'], check=True)
    run(['git', '-C', W, 'checkout', '-q', '--detach', BASE], check=True)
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
run(['git', '-C', W, 'checkout', '-q', BASE, '--', '.'])
