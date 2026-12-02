#!/usr/bin/env python3
# Faults planted in the lazy object-like macros, one at a time on a committed tree: each built, then test-tape and the
# object-like macros' fuzzer (150 units against the clean tree) run; one of them must fail. A run past its time limit is
# a failure too (test-tape takes 3.4 s).
# Usage: faults_obj.py CHECKOUT CLEAN_COMPILER FUZZER LOG
import os, subprocess, sys
root, clean, fuzzer, log = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
F = 'src/buster/compiler/c_tape_front.c'
faults = [
    ('any byte after an object-like name',
     "    ok = ok && (function || *q == ' ' || *q == '\\t' || *q == '\\n');\n",
     "    ok = ok && (function || *q != '(');\n"),
    ('a splice right after the name taken',
     "    ok = ok && (function || *q == ' ' || *q == '\\t' || *q == '\\n');\n",
     "    ok = ok && (function || *q == ' ' || *q == '\\t' || *q == '\\n' || *q == '\\\\');\n"),
    ('a lazy macro stands unread',
     "    if (__builtin_expect((F->macros[m].flags & (BUSTER_FRONT_MACRO_LAZY | BUSTER_FRONT_MACRO_FUNCTION)) == BUSTER_FRONT_MACRO_LAZY, 0))\n    {\n        front_macro_read(F, m);\n    }\n    return (F->macros[m].flags & (BUSTER_FRONT_MACRO_FUNCTION | BUSTER_FRONT_MACRO_BUILTIN | BUSTER_FRONT_MACRO_SIMPLE | BUSTER_FRONT_MACRO_LAZY)) == 0",
     "    return (F->macros[m].flags & (BUSTER_FRONT_MACRO_FUNCTION | BUSTER_FRONT_MACRO_BUILTIN | BUSTER_FRONT_MACRO_SIMPLE)) == 0"),
    ('every macro token rewritten',
     "        const __mmask16 named = _mm512_mask_cmpeq_epi32_mask(live, _mm512_maskz_loadu_epi32(live, data + i), want);\n",
     "        const __mmask16 named = live;\n"),
    ('no simplification at the read (speed only)',
     "                front_macro_simplify(F, lazy);\n                if ((macro->flags & BUSTER_FRONT_MACRO_SIMPLE) != 0)\n",
     "                if ((macro->flags & BUSTER_FRONT_MACRO_SIMPLE) != 0)\n"),
    ('the raw tokens not rewritten (speed only)',
     "                    front_raw_simplified(F, macro->ident);\n",
     "                    (void)0;\n"),
    ('stale hits taken (speed only)',
     "(F->raw.hits[F->raw_hit] < F->raw_pos || F->raw.kinds[F->raw.hits[F->raw_hit]] < TAPE_FRONT_FIRST))",
     "(F->raw.hits[F->raw_hit] < F->raw_pos))"),
]
def run(cmd, cwd, limit):
    try:
        p = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, timeout=limit)
        return p.returncode, p.stdout, p.stderr
    except subprocess.TimeoutExpired:
        return 'timeout', '', 'ran past %d s' % limit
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
            t = run(['./build/compiler', 'test-tape'], root, 120)
            f = run(['python3', '-I', fuzzer, clean, os.path.join(root, 'build/compiler'), '77', '150'], None, 3000)
            fuzz_line = [l for l in f[1].split('\n') if l.startswith('seed ')]
            fuzz_line = fuzz_line[0] if fuzz_line else (f[2].strip()[-160:] if f[2] else str(f[0]))
            caught_tape = t[0] != 0
            caught_fuzz = 'DIFFER' in f[1] or f[0] == 'timeout'
            verdict = ('caught by test-tape' if caught_tape else 'test-tape passed') + '; ' + ('caught by the fuzzer' if caught_fuzz else 'the fuzzer saw nothing') + ' (' + fuzz_line[:140] + ')'
            if caught_tape:
                verdict += ' [' + ((t[2].strip().split('\n') or [''])[0][:140] if t[0] != 'timeout' else 'test-tape ' + t[2]) + ']'
        subprocess.run(['git', 'checkout', '--', F], cwd=root, check=True)
    with open(log, 'a') as out:
        out.write('%s: %s\n' % (name, verdict))
print(open(log).read())
