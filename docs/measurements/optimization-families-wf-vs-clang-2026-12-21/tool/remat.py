#!/usr/bin/env python3
"""remat.py [--rsp] IN.s OUT.s: after every call, recompute the frame pointer from the stack pointer.

With --rsp, instead: keep the frame pointer's push, set-up and pop, but address every local off the stack pointer
("-D(%rbp)" becomes "(K-D)(%rsp)"), so that the instruction count stays and only the base register changes.

clang -O0's frame is "pushq %rbp; movq %rsp, %rbp; [pushq callee-saved]...; [subq $N, %rsp]", and the stack pointer
then stays put until the epilogue. The callee's "popq %rbp" loads the caller's frame pointer from memory, and every
%rbp-relative access after the return waits for that load. "leaq K(%rsp), %rbp" after the call gives the same value
from the stack pointer, which the stack engine tracks without a load. Functions whose stack pointer moves in the body
(variable-length arrays, realignment) are left alone. Prints the counts of functions patched, skipped and calls.
"""
import re
import sys


def main():
    rsp_mode = sys.argv[1] == '--rsp'
    if rsp_mode:
        del sys.argv[1]
    src = open(sys.argv[1]).read().split('\n')
    out = []
    i = 0
    n = len(src)
    patched = skipped = calls = noframe = 0
    while i < n:
        line = src[i]
        m = re.match(r'^([A-Za-z_.$][\w.$]*):', line)
        # A function starts at a label followed (after directives) by "pushq %rbp".
        if m and not line.startswith('.L'):
            j = i + 1
            while j < n and (src[j].strip().startswith('.') or src[j].strip().startswith('#') or src[j].strip() == ''):
                if re.match(r'^\s*\.(type|size|section|text|globl|p2align)', src[j]) and '.cfi' not in src[j] and j > i + 1:
                    break
                j += 1
            end = i + 1
            while end < n and not re.match(r'^\s*\.size\s', src[end]) and not re.match(r'^\s*\.cfi_endproc', src[end]):
                end += 1
            body = src[i:end]
            ins = [(k, re.sub(r'\s+', ' ', s.split('#')[0].strip())) for k, s in enumerate(body)]
            ins = [(k, s) for k, s in ins if s and not s.startswith('.') and not s.endswith(':')]
            if len(ins) >= 2 and ins[0][1] == 'pushq %rbp' and ins[1][1] == 'movq %rsp, %rbp':
                p = 2
                k_off = 0
                while p < len(ins) and ins[p][1].startswith('pushq %r'):
                    k_off += 8
                    p += 1
                frame = 0
                if p < len(ins):
                    mm = re.match(r'subq \$(\d+|0x[0-9a-fA-F]+), %rsp$', ins[p][1])
                    if mm:
                        frame = int(mm.group(1), 0)
                        p += 1
                ok = True
                for _, s in ins[p:]:
                    if s.startswith('pushq') or re.match(r'(subq|andq|leaq|movq|xchgq) .*, %rsp$', s):
                        ok = False
                    mm = re.match(r'addq \$(\d+|0x[0-9a-fA-F]+), %rsp$', s)
                    if mm and int(mm.group(1), 0) != frame:
                        ok = False
                if ok and rsp_mode:
                    # Every use of %rbp after the prologue must be as a base register (or the epilogue's pop).
                    for _, s in ins[p:]:
                        rest = re.sub(r'-?(?:0x[0-9a-fA-F]+|\d+)?\(%rbp', '', s)
                        if '%rbp' in rest and s != 'popq %rbp':
                            ok = False
                if ok:
                    patched += 1
                    callset = {k for k, s in ins[p:] if s.startswith('callq')}
                    calls += len(callset)
                    first = ins[p][0] if p < len(ins) else len(body)
                    for k, s in enumerate(body):
                        if rsp_mode and k >= first:
                            s = re.sub(r'(-?(?:0x[0-9a-fA-F]+|\d+))?\(%rbp',
                                       lambda m: '%d(%%rsp' % (int(m.group(1) or '0', 0) + frame + k_off), s)
                        out.append(s)
                        if k in callset and not rsp_mode:
                            out.append('\tleaq\t%d(%%rsp), %%rbp' % (frame + k_off))
                    i = end
                    continue
                skipped += 1
            else:
                noframe += 1
        out.append(line)
        i += 1
    open(sys.argv[2], 'w').write('\n'.join(out))
    sys.stderr.write('patched %d skipped %d noframe-labels %d calls %d\n' % (patched, skipped, noframe, calls))


main()
