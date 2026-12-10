#!/usr/bin/env python3
# Every planted fault of part 2's lists (#4252) at the head (402a7c6a5): the 160 whose text the head still has, from
# head-kept.json (each tagged with its list and index), and the head's forms of those whose code was rewritten after
# their list ran. Each alone, built (Develop), and caught where test-tape fails. argv: tags or indices to run.
import json, signal, subprocess, sys
# A stop (the background limit's SIGTERM) raises SystemExit, so the finally below puts the planted file back.
signal.signal(signal.SIGTERM, lambda number, frame: sys.exit(1))
R = '/home/user/buster'
C = R + '/src/buster/compiler/'
faults = [tuple(k) for k in json.load(open('/home/user/buster/build/selfhost-4252/faults/head-kept.json'))]
faults += [
    ('h:memset-static', 'c_tape_cc.c', 'memset: static taken', 'taken = (symbol->flags & BUSTER_TAPE_SYM_STATIC) == 0 && symbol->name == 0 &&', 'taken = (symbol->flags & BUSTER_TAPE_SYM_STATIC & 0u) == 0 && symbol->name == 0 &&', 0),
    ('h:memset-label', 'c_tape_cc.c', 'memset: asm label taken', 'BUSTER_TAPE_SYM_STATIC) == 0 && symbol->name == 0 &&', 'BUSTER_TAPE_SYM_STATIC) == 0 && (symbol->name & 0u) == 0 &&', 0),
    ('h:ew-one', 'c_tape_vector.c', 'elementwise: max and min of one', 'id == CBUILTIN_ELEMENTWISE_MIN ? 2u : 1u;', 'id == CBUILTIN_ELEMENTWISE_MIN ? 1u : 1u;', 0),
    ('h:ew-clzg-two', 'c_tape_vector.c', 'elementwise: clzg of two refused', 'const uint32_t most = id == CBUILTIN_ELEMENTWISE_POPCOUNT ? 1u : 2u;', 'const uint32_t most = id == CBUILTIN_ELEMENTWISE_POPCOUNT || id == CBUILTIN_ELEMENTWISE_CLZG ? 1u : 2u;', 0),
    ('h:ew-clzg-one', 'c_tape_vector.c', 'elementwise: clzg of one refused', 'id == CBUILTIN_ELEMENTWISE_MIN ? 2u : 1u;', 'id != CBUILTIN_ELEMENTWISE_POPCOUNT ? 2u : 1u;', 0),
    ('h:ew-none', 'c_tape_vector.c', 'elementwise: no least count', 'const bool counted = argc >= least && argc <= most;', 'const bool counted = argc <= most;', 0),
    ('h:ew-swapped', 'c_tape_vector.c', 'elementwise: max and min swapped', '            .builtin = (uint16_t)id,\n            .arguments = (uint8_t)argc,', '            .builtin = (uint16_t)(id == CBUILTIN_ELEMENTWISE_MAX ? CBUILTIN_ELEMENTWISE_MIN : id == CBUILTIN_ELEMENTWISE_MIN ? CBUILTIN_ELEMENTWISE_MAX : id),\n            .arguments = (uint8_t)argc,', 0),
    ('h:ew-arguments', 'c_tape_vector.c', 'elementwise: always two arguments to the row', '            .arguments = (uint8_t)argc,', '            .arguments = (uint8_t)2u,', 0),
    ('h:ew-late-clzg', 'c_tape_builtins.c', 'late: clzg not taken', '        case CBUILTIN_ELEMENTWISE_MIN:\n        case CBUILTIN_ELEMENTWISE_CLZG:\n', '        case CBUILTIN_ELEMENTWISE_MIN:\n', 0),
    ('h:ew-dispatch-max', 'c_tape_builtins.c', 'dispatch: max to the default', '        case CBUILTIN_ELEMENTWISE_MAX:\n        case CBUILTIN_ELEMENTWISE_MIN:\n', '        case CBUILTIN_ELEMENTWISE_MIN:\n', 1),
    ('h:driver-no-row', 'c_checker_driver.c', 'driver: no row', 'else if ((op == 0 && !elementwise && !convert && !reduce) ||', 'else if (op == 0 ||', 0),
    ('h:driver-ew-unsigned', 'c_checker_driver.c', 'driver: elementwise unsigned', '            .is_signed = operation->is_signed,\n            .floating = operation->floating,\n        };\n        CheckVectorConstants', '            .is_signed = false,\n            .floating = operation->floating,\n        };\n        CheckVectorConstants', 0),
    ('h:driver-ew-signed', 'c_checker_driver.c', 'driver: elementwise signed', '            .is_signed = operation->is_signed,\n            .floating = operation->floating,\n        };\n        CheckVectorConstants', '            .is_signed = true,\n            .floating = operation->floating,\n        };\n        CheckVectorConstants', 0),
    ('h:scan-any', 'c_tape_expr.c', 'scan: any tokens', '    return (uint32_t)closed;\n}\n\n// The scans of a builtin', '    return (uint32_t)(closed || true);\n}\n\n// The scans of a builtin', 0),
    ('h:scan-never', 'c_tape_expr.c', 'scan: never called', 'callee->sym = tape_cc_literal_scan(cc, open);', 'callee->sym = 0u & tape_cc_literal_scan(cc, open);', 0),
    ('h:cpu-spelling', 'c_tape_builtins.c', 'cpu: spelling not passed', 'tape_cc_builtin_cpu_supports(cc, args, argc, ice);', 'tape_cc_builtin_cpu_supports(cc, args, argc, argc);', 0),
    ('h:convert-row-type', 'c_tape_vector.c', 'convert: row of the result type', '*v = tape_cc_vector_request(cc, &request, operands, types, 1, result_type);', '*v = tape_cc_vector_request(cc, &request, operands, types, 1, source);', 0),
]
only = sys.argv[1:]
for n, (tag, f, name, old, new, k) in enumerate(faults):
    if only and tag not in only and str(n) not in only:
        continue
    path = C + f
    orig = open(path).read()
    i = -1
    for _ in range(k + 1):
        i = orig.find(old, i + 1)
    if i < 0:
        print(n, tag, name, 'NOT FOUND', flush=True)
        continue
    try:
        open(path, 'w').write(orig[:i] + new + orig[i + len(old):])
        b = subprocess.run(['./build.sh', '--jobs', '3'], cwd=R, capture_output=True, text=True)
        if b.returncode != 0:
            print(n, tag, name, 'BUILD FAILED', flush=True)
            continue
        t = subprocess.run(['./build/compiler', 'test-tape'], cwd=R, capture_output=True, text=True)
        first = [l for l in t.stderr.splitlines() + t.stdout.splitlines() if 'test-tape:' in l and ('expected' in l or 'refus' in l or 'differ' in l or 'FAIL' in l or ' is ' in l or 'answered' in l or 'status' in l)][:1]
        print(n, tag, name, 'CAUGHT' if t.returncode != 0 else 'SURVIVED', (first[0][:200] if first else ''), flush=True)
    finally:
        open(path, 'w').write(orig)
print('done', flush=True)
