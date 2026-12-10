#!/usr/bin/env python3
# Follow-up planted faults (#4252) for the head's memset binding test and the library prototype test it leans on: the
# survivor 'memset: any binding kind' after the typedef cases, and the two memset faults whose test moved into
# tape_cc_library_compatible. argv[1]: the tree (built Develop in place); then tags or indices to run.
import json, subprocess, sys
R = sys.argv[1]
C = R + '/src/buster/compiler/'
faults = [
    ('wip-h:1', 'c_tape_cc.c', 'memset: any binding kind', 'bool taken = called && binding->kind == TAPE_VALUE_GLOBAL', 'bool taken = called && (binding->kind | 1u) != 0', 0),
    ('h:lib-kind', 'c_tape_cc.c', 'library prototype: any type kind', '(type & BUSTER_TAPE_TYPE_DECORATION) == 0 && function->kind == TAPE_TYPE_FUNCTION && tape_cc_types_compatible', '(type & BUSTER_TAPE_TYPE_DECORATION) == 0 && (function->kind | 1u) != 0 && tape_cc_types_compatible', 0),
    ('h:lib-decoration', 'c_tape_cc.c', 'library prototype: decorated type', '(type & BUSTER_TAPE_TYPE_DECORATION) == 0 && function->kind == TAPE_TYPE_FUNCTION && tape_cc_types_compatible', '(type & BUSTER_TAPE_TYPE_DECORATION & 0u) == 0 && function->kind == TAPE_TYPE_FUNCTION && tape_cc_types_compatible', 0),
    # The open-scan faults wip-h:41-43 in forms that keep every scan used (their first forms failed -Werror's unused function).
    ('h:open-cpu-ice', 'c_tape_expr.c', 'open scan: cpu_supports by the ice scan', 'callee->sym = tape_cc_literal_scan(cc, open);', 'callee->sym = tape_cc_ice_scan(cc, open) | (0u & tape_cc_literal_scan(cc, open));', 0),
    ('h:open-prefetch-ice', 'c_tape_expr.c', 'open scan: prefetch by the ice scan', '        tape_cc_prefetch_scan(cc, callee, open);\n    }\n    else if', '        callee->sym = tape_cc_ice_scan(cc, open);\n        if (callee->sym == UINT32_MAX)\n        {\n            tape_cc_prefetch_scan(cc, callee, open);\n        }\n    }\n    else if', 0),
    ('h:open-rows-unscanned', 'c_tape_expr.c', 'open scan: rows not scanned', '        callee->sym = tape_cc_ice_scan(cc, open);\n    }\n}', '        callee->sym = 0u & tape_cc_ice_scan(cc, open);\n    }\n}', 0),
]
only = sys.argv[2:]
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
