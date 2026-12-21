#!/usr/bin/env python3
"""profile.py STUDY OUT.md: join the 9700X's cycle samples (prof/CFG.PROG.ips.zst, user cycles every 100,003) with
each executable's disassembly.

Per configuration and program: the share of samples by kind of instruction (the sampled address is the instruction
after the one that was waiting, so kinds are approximate; chains are not, a chain being many instructions long), the
share inside linear switch chains (four or more consecutive `cmp $imm,%reg32; je` on one register) and the top
functions.
"""
import bisect
import collections
import re
import subprocess
import sys

PROG = {'st': 'speedtest1', 'rad': 'radbin'}


def kind(txt):
    mn = txt.split()[0]
    ops = txt[len(mn):].strip()
    if mn in ('push', 'pop'):
        return 'push/pop'
    if mn in ('call', 'ret', 'leave'):
        return 'call/ret/leave'
    if mn.startswith('j'):
        return 'branch'
    frame = re.search(r'\((%rbp|%rsp)[,)]', ops)
    if frame:
        dst = ops.rsplit(',', 1)[-1] if not ops.endswith(')') else ops
        if mn.startswith(('cmp', 'test')):
            return 'frame load'
        return 'frame store' if re.search(r'\((%rbp|%rsp)', ops.split(',')[-1] if ops.endswith(')') else '') else 'frame load'
    if '(' in ops:
        if mn.startswith(('cmp', 'test', 'lea')):
            return 'lea' if mn == 'lea' else 'other load'
        return 'other store' if ops.endswith(')') else 'other load'
    return 'register only'


def main():
    root, out = sys.argv[1], sys.argv[2]
    w = ['# Cycle samples by kind of instruction, switch chains and functions', '']
    for prog in ('st', 'rad'):
        rows = {}
        for cfg in ('wf', 'clang-O0', '0.0', 'clang-O2'):
            exe = '%s/bin/%s/%s' % (root, cfg, PROG[prog])
            dis = subprocess.run(['objdump', '-dw', '--no-show-raw-insn', exe], stdout=subprocess.PIPE, text=True).stdout
            addrs, txts, funcs = [], [], []
            fn = '?'
            for line in dis.splitlines():
                m = re.match(r'^[0-9a-f]+ <(.*)>:$', line)
                if m:
                    fn = m.group(1)
                    continue
                m = re.match(r'^\s*([0-9a-f]+):\t(.*)$', line)
                if m:
                    addrs.append(int(m.group(1), 16))
                    txts.append(re.sub(r'^(rex(\.[WRXB]+)?\s+)+', '', m.group(2).strip()))
                    funcs.append(fn)
            chain = [False] * len(addrs)
            i = 0
            nchain = 0
            while i + 1 < len(addrs):
                j = i
                reg = None
                while j + 1 < len(addrs):
                    m = re.match(r'^cmp\s+\$0x[0-9a-f]+,(%e[a-z][a-z]|%r\d+d)$', txts[j])
                    if not m or not txts[j + 1].startswith('je ') or (reg and m.group(1) != reg):
                        break
                    reg = m.group(1)
                    j += 2
                if j - i >= 8:
                    nchain += 1
                    for k in range(i, j):
                        chain[k] = True
                i = j if j > i else i + 1
            ips = subprocess.run(['zstd', '-dc', '%s/prof/%s.%s.ips.zst' % (root, cfg, prog)], stdout=subprocess.PIPE, text=True).stdout.split('\n')
            kinds = collections.Counter()
            byfn = collections.Counter()
            chfn = collections.Counter()
            total = 0
            for line in ips:
                p = line.split()
                if not p:
                    continue
                total += 1
                ip = int(p[0], 16)
                k = bisect.bisect_right(addrs, ip) - 1
                if k < 0 or ip > addrs[-1] + 16:
                    kinds['outside the executable (libc, kernel entry)'] += 1
                    continue
                byfn[funcs[k]] += 1
                if chain[k]:
                    kinds['switch chain'] += 1
                    chfn[funcs[k]] += 1
                else:
                    kinds[kind(txts[k])] += 1
            rows[cfg] = (total, kinds, byfn, chfn, nchain)
        w.append('## %s' % PROG[prog])
        w.append('')
        names = ['switch chain', 'frame store', 'frame load', 'push/pop', 'call/ret/leave', 'branch', 'other load', 'other store', 'lea', 'register only',
                 'outside the executable (libc, kernel entry)']
        w.append('| kind | ' + ' | '.join(rows) + ' |')
        w.append('| --- |' + ' ---: |' * len(rows))
        w.append('| samples | ' + ' | '.join(str(rows[c][0]) for c in rows) + ' |')
        w.append('| chains of 4 or more cases in the executable | ' + ' | '.join(str(rows[c][4]) for c in rows) + ' |')
        for n in names:
            w.append('| %s | ' % n + ' | '.join('%.1f%%' % (100.0 * rows[c][1][n] / rows[c][0]) for c in rows) + ' |')
        w.append('')
        for c in rows:
            total, kinds, byfn, chfn, _n = rows[c]
            w.append('%s, top functions: ' % c + ', '.join('%s %.1f%%' % (f, 100.0 * n / total) for f, n in byfn.most_common(8)))
            if chfn:
                w.append('')
                w.append('%s, switch chains by function: ' % c + ', '.join('%s %.2f%%' % (f, 100.0 * n / total) for f, n in chfn.most_common(6)))
            w.append('')
    open(out, 'w').write('\n'.join(w) + '\n')


main()
