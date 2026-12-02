#!/usr/bin/env python3
# Faults planted in the kept expansions and the epoch's flags, one at a time on a committed tree: each built, then
# test-tape and the kept-expansion fuzzer (120 units against the clean tree) run; one of them must fail.
# Usage: faults.py CHECKOUT CLEAN_COMPILER FUZZER LOG
import os, subprocess, sys
root, clean, fuzzer, log = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
F = 'src/buster/compiler/c_tape_front.c'
faults = [
    ('front kinds ignored', "            const bool plain = (any & 0x80u) == 0 && F->cache_data[F->macros[m].cache_start] == 0;", "            const bool plain = (any & 0x00u) == 0 && F->cache_data[F->macros[m].cache_start] == 0;"),
    ('made tokens ignored', "            const bool plain = (any & 0x80u) == 0 && F->cache_data[F->macros[m].cache_start] == 0;", "            const bool plain = (any & 0x80u) == 0 && F->cache_data[F->macros[m].cache_start] == F->cache_data[F->macros[m].cache_start];"),
    ('an argument one token short', "                out += ends[data] - starts[data];\n            }\n            else\n            {\n                tape->kinds[out] = kind;\n                tape->data[out] = data;\n                out += 1;\n            }\n        }\n        tape->count = out;\n        F->raw_pos = close + 1u;\n    }\n    BUSTER_FRONT_COUNT(done ? 29 : 30, 1);\n    return done;\n}\n\n#define BUSTER_FRONT_MADE_NOTHING", "                out += ends[data] - starts[data] - (ends[data] - starts[data] > 1u);\n            }\n            else\n            {\n                tape->kinds[out] = kind;\n                tape->data[out] = data;\n                out += 1;\n            }\n        }\n        tape->count = out;\n        F->raw_pos = close + 1u;\n    }\n    BUSTER_FRONT_COUNT(done ? 29 : 30, 1);\n    return done;\n}\n\n#define BUSTER_FRONT_MADE_NOTHING"),
    ('the invocation not consumed', "        tape->count = out;\n        F->raw_pos = close + 1u;\n    }\n    BUSTER_FRONT_COUNT(done ? 29 : 30, 1);\n    return done;\n}\n\n#define BUSTER_FRONT_MADE_NOTHING", "        tape->count = out;\n        F->raw_pos = close;\n    }\n    BUSTER_FRONT_COUNT(done ? 29 : 30, 1);\n    return done;\n}\n\n#define BUSTER_FRONT_MADE_NOTHING"),
]
for name, old, new in faults:
    full = os.path.join(root, F)
    text = open(full).read()
    if text.count(old) != 1:
        verdict = 'NOT PLANTED (%d matches)' % text.count(old)
    else:
        open(full, 'w').write(text.replace(old, new))
        b = subprocess.run(['./build.sh', '--config', 'Release'], cwd=root, capture_output=True, text=True)
        if b.returncode != 0:
            verdict = 'BUILD FAILED'
        else:
            t = subprocess.run(['./build/compiler', 'test-tape'], cwd=root, capture_output=True, text=True, timeout=1200)
            f = subprocess.run(['python3', '-I', fuzzer, clean, os.path.join(root, 'build/compiler'), '77', '120'], capture_output=True, text=True, timeout=3000)
            fuzz_line = f.stdout.strip().split('\n')[-1] if f.stdout.strip() else f.stderr.strip()[-200:]
            caught_tape = t.returncode != 0
            caught_fuzz = 'DIFF' in f.stdout
            verdict = ('caught by test-tape' if caught_tape else 'test-tape passed') + '; ' + ('caught by the fuzzer' if caught_fuzz else 'the fuzzer saw nothing') + ' (' + fuzz_line[:120] + ')'
            if caught_tape:
                verdict += ' [' + (t.stderr.strip().split('\n') or [''])[0][:140] + ']'
        subprocess.run(['git', 'checkout', '--', F], cwd=root, check=True)
    with open(log, 'a') as out:
        out.write('%s: %s\n' % (name, verdict))
print(open(log).read())
