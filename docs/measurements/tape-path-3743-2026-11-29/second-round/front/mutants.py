#!/usr/bin/env python3
# mutants.py [NAME...]: each fault put into a copy of the front's plan code, built as front-mNAME, and the plan
# fuzzer run with it (FRONT=...): a fault the fuzzer doesn't find is printed as SURVIVED.
import subprocess, sys, os, shutil
SRC = '/home/user/buster/src/buster/compiler/c_tape_front.c'
MUT = {
 'operand': ("                    ok = (F->cache_kinds[record + 4u] & BUSTER_FRONT_DYNAMIC_OPERAND) == 0;\n", "                    ok = true;\n"),
 'written': ("ok = ((plain >> data) & 1u) == 0 || !front_kind_is_name(operands[side].kind) || front_macro_of(F, operands[side].data) == 0;", "ok = true;"),
 'whole': ("    return whole && depth == 0;\n", "    return whole || !whole || depth == 0;\n"),
 'peek': ("                if (F->planning && front_kind_is_marker(kind))\n", "                if (false && F->planning && front_kind_is_marker(kind))\n"),
 'one': ("                    ok = ok && length <= 1;\n", ""),
 'met': ("           (F->macros[m].cache_met & active) == 0 && front_kept_is_whole(F, m);", "           front_kept_is_whole(F, m);"),
 'reread': ("                if (named != 0)\n                {\n                    ok = (F->cache_kinds", "                if (named != 0 && false)\n                {\n                    ok = (F->cache_kinds"),
 'flag-run': ("                    if (F->trial)\n                    {\n                        // What the trial gives holds while the name is no macro", "                    if (false)\n                    {\n                        // What the trial gives holds while the name is no macro"),
 'flag-arg': ("                            if (F->trial && front_kind_is_name(tok->kind))\n", "                            if (false)\n"),
 'nested': ("            ok = !F->bailed && !(variadic && F->plan_nested);", "            ok = !F->bailed;"),
 'stringify': ("                    if (F->planning)\n                    {\n                        // What # gives", "                    if (false)\n                    {\n                        // What # gives"),
 'unexpanded': ("                    ok = inner != 0 && front_kept_stands(F, inner, 0);", "                    ok = inner != 0 && (F->macros[inner].flags & BUSTER_FRONT_MACRO_BUILTIN) == 0 && front_macro_isolated(F, inner);"),
}
names = sys.argv[1:] or list(MUT)
orig = open(SRC).read()
procs = []
try:
    for name in names:
        old, new = MUT[name]
        assert orig.count(old) == 1, (name, orig.count(old))
        open(SRC, 'w').write(orig.replace(old, new))
        r = subprocess.run(['clang', '-O2', '-march=native', '-I/home/user/buster/src', '-fwrapv', '-funsigned-char', '-fno-strict-aliasing', '-w', 'front_main.c', '-o', 'front-m' + name], capture_output=True, text=True)
        if r.returncode != 0: print(name, 'does not build', r.stderr[:300]); continue
finally:
    open(SRC, 'w').write(orig)
seeds = os.environ.get('SEEDS', '1 2').split()
count = os.environ.get('COUNT', '150')
for name in names:
    for seed in seeds:
        env = dict(os.environ, FRONT=os.path.abspath('front-m' + name), TAG=name + '_')
        procs.append((name, seed, subprocess.Popen(['python3', 'planfuzz.py', seed, count], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env)))
        if len(procs) % 4 == 0:
            for p in procs[-4:]: p[2].wait()
found = {}
for name, seed, p in procs:
    out = p.communicate()[0]
    found[name] = found.get(name, 0) + out.count('FAIL')
for name in names: print(name, 'found %d times' % found[name] if found[name] else 'SURVIVED')
