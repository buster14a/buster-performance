#!/usr/bin/env python3
# Faults planted in the kept expansions and the epoch's flags, one at a time on a committed tree: each built, then
# test-tape and the kept-expansion fuzzer (120 units against the clean tree) run; one of them must fail.
# Usage: faults.py CHECKOUT CLEAN_COMPILER FUZZER LOG
import os, subprocess, sys
root, clean, fuzzer, log = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
F = 'src/buster/compiler/c_tape_front.c'
faults = [
    ('a stale kept expansion copied', "    else if ((macro->flags & (BUSTER_FRONT_MACRO_FUNCTION | BUSTER_FRONT_MACRO_BUILTIN)) == 0 && macro->cache_epoch != F->epoch)\n    {", "    else if ((macro->flags & (BUSTER_FRONT_MACRO_FUNCTION | BUSTER_FRONT_MACRO_BUILTIN)) == 0 && macro->cache_epoch != F->epoch && macro->cache_count == UINT32_MAX)\n    {"),
    ('met macros not checked', "        if ((macro->cache_met & active) == 0 && front_tape_reserve(F, macro->cache_count))", "        if ((macro->cache_met & active & 0) == 0 && front_tape_reserve(F, macro->cache_count))"),
    ('wanted never made', "            (void)front_macro_isolated(F, F->kept_wanted[i]);", "            (void)F->kept_wanted[i];"),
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
