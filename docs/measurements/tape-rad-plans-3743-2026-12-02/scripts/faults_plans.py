#!/usr/bin/env python3
# Planted faults in #3743's plan uses in the text (front_expand_fast's simple invocations and masked scan, the plain
# plan's one pass, the short copies, front_resolve's registers), one at a time in /home/user/buster-flt (a committed
# tree: each is taken out with git checkout): build, then invoke_fuzz.py against main's compiler over three seeds, and
# test-tape. A fault found prints a DIFFER count above zero or a failing test-tape.
# Usage: faults_plans.py [NAME...]
import os, subprocess, sys

tree = '/home/user/buster-flt'
src = os.path.join(tree, 'src/buster/compiler/c_tape_front.c')
here = os.path.dirname(os.path.abspath(__file__))
base = os.path.join(here, '..', 'zbase', 'build', 'compiler')
FAULTS = {
    # An argument's edge one argument off.
    'P1-edge-off': ('return simple ? base + (uint32_t)_tzcnt_u64(_pdep_u64(UINT64_C(1) << p, mask)) : edges[p];',
                    'return simple ? base + (uint32_t)_tzcnt_u64(_pdep_u64(UINT64_C(1) << (p ^ 1u), mask)) : edges[p];'),
    # The first argument's start forgotten.
    'P2-first-start': ('done = front_plan_use_plain(F, m, NULL, NULL, (separators << 1) | 1u, bounds, base, (uint32_t)_tzcnt_u64(shut), true, tape_count);',
                       'done = front_plan_use_plain(F, m, NULL, NULL, (separators << 1) | 2u, bounds, base, (uint32_t)_tzcnt_u64(shut), true, tape_count);'),
    # A parenthesis before the `)` let through.
    'P3-nested': ('((_mm512_cmpeq_epi8_mask(head, lparen) | _mm512_movepi8_mask(head)) & inside) == 0',
                  '((_mm512_movepi8_mask(head)) & inside) == 0'),
    # A macro's name in an argument let through.
    'P4-fronts': ('((_mm512_cmpeq_epi8_mask(head, lparen) | _mm512_movepi8_mask(head)) & inside) == 0',
                  '((_mm512_cmpeq_epi8_mask(head, lparen)) & inside) == 0'),
    # The `)` left unread.
    'P5-close': ('*next = base + (uint32_t)_tzcnt_u64(shut) + 1u;', '*next = base + (uint32_t)_tzcnt_u64(shut);'),
    # Any count of arguments taken.
    'P6-count': ('(given == parameters || (parameters == 0 && shut == 1u));', '(given <= parameters || (parameters == 0 && shut == 1u));'),
    # A copy of 17 tokens as one store.
    'P7-copy-17': ('    if (count <= 16u)\n    {\n        _mm_storeu_si128', '    if (count <= 17u)\n    {\n        _mm_storeu_si128'),
    # The plan's tail not copied.
    'P8-tail': ('        front_tokens_copy(kinds + out, data + out, plan_kinds + from, plan_data + from, length - from);\n        out += length - from;\n        *count = out;',
                '        out += 0;\n        *count = out;'),
    # The general scan's refusal asked only where no argument holds a macro's name.
    'P9-refuses': ('else if (fronted != 0 && front_plan_refuses(F, m, starts, ends, fronts))', 'else if (fronted == 0 && front_plan_refuses(F, m, starts, ends, fronts))'),
    # The tape's count not read back after the engine.
    'P10-engine-count': ('                hit = F->raw_hit;\n                count = tape->count;', '                hit = F->raw_hit;'),
    # The cursor not written through before a hit (a lazy macro's read rewrites raw tokens from F->raw_pos).
    'P11-raw-pos': ('        pos = next;\n        F->raw_pos = pos;', '        pos = next;'),
}
names = sys.argv[1:] or [n for n in FAULTS if n != 'P1-edge-off']
for name in names:
    old, new = FAULTS[name]
    text = open(src).read()
    if text.count(old) != 1:
        print('%s: the text to change is there %d times' % (name, text.count(old)), flush=True)
        continue
    open(src, 'w').write(text.replace(old, new))
    b = subprocess.run(['./build.sh'], cwd=tree, capture_output=True, text=True)
    if b.returncode != 0:
        print('%s: build failed: %s' % (name, (b.stdout[-400:] + b.stderr[-400:]).replace('\n', ' | ')), flush=True)
    else:
        # One seed at a time, each stopping at its first difference: a fault that runs away takes gigabytes a compile.
        env = dict(os.environ, BUSTER_FUZZ_STOP='1', BUSTER_FUZZ_TIMEOUT='20')
        total = 0
        lines = []
        for seed in (51, 52, 53):
            f = subprocess.run(['python3', os.path.join(here, 'invoke_fuzz.py'), base, os.path.join(tree, 'build/compiler'), str(seed), '300'], env=env, capture_output=True, text=True, timeout=7200)
            summary = [l for l in f.stdout.splitlines() if l.startswith('seed')]
            lines += summary
            for l in summary:
                total += int(l.split(' differ')[0].split(', ')[-1])
        try:
            t = subprocess.run([os.path.join(tree, 'build/compiler'), 'test-tape'], capture_output=True, text=True, timeout=600)
            out = (t.stdout + t.stderr).strip()
            tape = 'passes' if t.returncode == 0 else 'FAILS (%s)' % (out.splitlines()[-1][:160] if out else 'status %d' % t.returncode)
        except subprocess.TimeoutExpired:
            tape = 'FAILS (timeout)'
        print('%s: %d differ, test-tape %s   (%s)' % (name, total, tape, ' / '.join(lines)), flush=True)
    subprocess.run(['git', 'checkout', '--', 'src/buster/compiler/c_tape_front.c'], cwd=tree)
    if subprocess.run(['git', 'diff', '--quiet'], cwd=tree).returncode != 0:
        print('%s: the tree did not come back clean' % name, flush=True)
        break
