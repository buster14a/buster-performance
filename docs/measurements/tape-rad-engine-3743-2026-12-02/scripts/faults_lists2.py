#!/usr/bin/env python3
# Planted faults in #3743's engine plans and kept-from-second-use, one at a time in /home/user/buster-flt (a committed
# tree: each is taken out with git checkout): build, then lists_fuzz.py against main's compiler over three seeds, and
# the directed program (test-tape's "X-macro lists the engine reads with plans") compiled by --tape and run.
# A fault found prints a DIFFER count above zero or a wrong result. Usage: faults_lists2.py [NAME...]
import os, subprocess, sys

tree = '/home/user/buster-flt'
src = os.path.join(tree, 'src/buster/compiler/c_tape_front.c')
here = os.path.dirname(os.path.abspath(__file__))
FAULTS = {
    'F1-no-active-check': ('(F->macros[m].cache_met & front_lists_active(F)) == 0)', '(F->macros[m].cache_met & front_lists_active(F) & 0) == 0)'),
    'F2-no-lists-enable': ('front_lists_enable(F, true);', '(void)0;'),
    'F3-macro-args': ('clean = tok->kind < TAPE_FRONT_FIRST && (!front_kind_is_name(tok->kind) || front_macro_of(F, tok->data) == 0);', 'clean = tok->kind < TAPE_FRONT_FIRST;'),
    'F4-made-macro': ('ok = ok && !(token && (made[d].kind >= TAPE_FRONT_FIRST || (front_kind_is_name(made[d].kind) && front_macro_of(F, made[d].data) != 0)));', 'ok = ok && !(token && made[d].kind >= TAPE_FRONT_FIRST);'),
    'F5-rest-used': ("const bool rest = variadic && (parameters > 32u || ((F->macros[m].used >> (parameters - 1u)) & 1u) != 0);", 'const bool rest = variadic && false;'),
    'F8-consume': ('context->cur = j + 1u;', 'context->cur = j;'),
    'F9-last-token': ('                for (uint32_t t = starts[data]; t < ends[data]; t += 1)\n                {\n                    tape->kinds[out] = F->xbuf[t].kind;', '                for (uint32_t t = starts[data]; t + (ends[data] - starts[data] > 1u ? 1u : 0u) < ends[data]; t += 1)\n                {\n                    tape->kinds[out] = F->xbuf[t].kind;'),
    'F10-stringify-range': ('if (count == 1 && F->xbuf[start].kind == TAPE_FRONT_PARAMETER && F->dynamic_count < BUSTER_FRONT_DYNAMICS)', 'if (count >= 1 && F->xbuf[start].kind == TAPE_FRONT_PARAMETER && F->dynamic_count < BUSTER_FRONT_DYNAMICS)'),
    'F11-seen-made': ('if (F->macros[m].cache_epoch != F->epoch || F->macros[m].cache_count == BUSTER_FRONT_CACHE_SEEN)\n    {\n        FrontTrial saved;\n        const FrontTok name = { .data = F->macros[m].ident, .spell = 0, .kind = F->macros[m].saved_kind, .flags = 0 };\n        F->macros[m].cache_epoch = F->epoch;\n        F->macros[m].cache_count = UINT32_MAX;\n        front_trial_begin(F, &saved);\n        if (front_context_push', 'if (F->macros[m].cache_epoch != F->epoch)\n    {\n        FrontTrial saved;\n        const FrontTok name = { .data = F->macros[m].ident, .spell = 0, .kind = F->macros[m].saved_kind, .flags = 0 };\n        F->macros[m].cache_epoch = F->epoch;\n        F->macros[m].cache_count = UINT32_MAX;\n        front_trial_begin(F, &saved);\n        if (front_context_push'),
    'F13-pop-disabled': ('            if (spent->macro != 0)\n            {\n                F->macros[spent->macro].flags &= (uint8_t)~BUSTER_FRONT_MACRO_DISABLED;\n            }\n', '            if (spent->macro != 0)\n            {\n                F->macros[spent->macro].flags &= (uint8_t)~0;\n            }\n'),
    'F12-seen-planned': ('static __attribute__((noinline)) bool front_macro_planned(TapeFront* F, uint32_t m)\n{\n    if (F->macros[m].cache_epoch != F->epoch || F->macros[m].cache_count == BUSTER_FRONT_CACHE_SEEN)', 'static __attribute__((noinline)) bool front_macro_planned(TapeFront* F, uint32_t m)\n{\n    if (F->macros[m].cache_epoch != F->epoch)'),
}
names = sys.argv[1:] or list(FAULTS)
for name in names:
    old, new = FAULTS[name]
    text = open(src).read()
    if text.count(old) != 1:
        print('%s: the text to change is there %d times' % (name, text.count(old)))
        continue
    open(src, 'w').write(text.replace(old, new))
    b = subprocess.run(['./build.sh'], cwd=tree, capture_output=True, text=True)
    if b.returncode != 0:
        print('%s: build failed: %s' % (name, b.stdout[-400:] + b.stderr[-400:]))
    else:
        total = 0
        lines = []
        for seed in (21, 22, 23):
            f = subprocess.run(['python3', os.path.join(here, 'lists_fuzz.py'), '/home/user/buster/build/compiler', os.path.join(tree, 'build/compiler'), str(seed), '400'], capture_output=True, text=True, timeout=1800)
            summary = [l for l in f.stdout.splitlines() if l.startswith('seed')]
            lines += summary
            for l in summary:
                total += int(l.split(' differ')[0].split(', ')[-1])
        bails = os.path.join(here, 'flt-bails.txt')
        if os.path.exists(bails):
            os.remove(bails)
        env = dict(os.environ, BUSTER_TEST_TAPE_BAILS=bails)
        c = subprocess.run([os.path.join(tree, 'build/compiler'), '--tape', '-c', os.path.join(here, 'lists_test.c'), '-o', os.path.join(here, 'flt.o')], env=env, capture_output=True, text=True)
        result = 'compile failed'
        if c.returncode == 0:
            l = subprocess.run(['clang', os.path.join(here, 'flt.o'), os.path.join(here, 'main_drv.c'), '-o', os.path.join(here, 'flt')], capture_output=True, text=True)
            result = subprocess.run([os.path.join(here, 'flt')], capture_output=True, text=True).stdout.strip() if l.returncode == 0 else 'link failed'
        left = open(bails).read().split('\t')[0] if os.path.exists(bails) else ''
        directed = 'right' if result == '34427081183999' and left == '' else 'WRONG (%s%s)' % (result, ', left: ' + left if left else '')
        print('%s: %d differ, directed program %s   (%s)' % (name, total, directed, ' / '.join(lines)), flush=True)
    subprocess.run(['git', 'checkout', '--', 'src/buster/compiler/c_tape_front.c'], cwd=tree)
    if subprocess.run(['git', 'diff', '--quiet'], cwd=tree).returncode != 0:
        print('%s: the tree did not come back clean' % name)
        break
