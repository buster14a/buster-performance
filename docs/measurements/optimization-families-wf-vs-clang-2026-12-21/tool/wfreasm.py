#!/usr/bin/env python3
"""wfreasm.py MODE IN.o OUT.s: turn a Wavefront object back into assembly, optionally addressing locals off %rsp.

MODE id    the same instructions, reassembled (the control: every difference from the object is the assembler's)
MODE rsp   every D(%rbp) operand becomes (D+K)(%rsp), K being %rbp - %rsp at that instruction; the frame pointer's
           push, mov and leave stay
MODE nofp  as rsp, and the frame pointer goes: push %rbp -> sub $8,%rsp; mov %rsp,%rbp deleted; leave -> add
MODE+sw    also: each chain of four or more `cmp $imm,%reg32; je` on one register whose values are at least 10% dense
           becomes a bounds check and a jump through a table of 32-bit offsets (%rax and %r11 as scratch)
MODE+cp    also: `mov $N,%ecx; rep movsb` with 16 <= N <= 256 becomes 16-byte loads and stores through %xmm15
           (the last one overlapping), leaving %rsi, %rdi and %rcx unchanged

Wavefront's code has no jump tables and no computed jumps, so objdump's text and the relocations are enough. K comes
from a walk of each function in address order (push, pop, sub/add $N,%rsp), checked at every direct jump: a function
whose jumps disagree, or which writes %rsp in another way, keeps its %rbp operands (counted on stderr).
.eh_frame is dropped (none of the measured programs unwinds).
"""
import re
import struct
import subprocess
import sys

SHT_SYMTAB, SHT_RELA, SHT_NOBITS = 2, 4, 8
R_64, R_PC32, R_PLT32, R_GOTTPOFF = 1, 2, 4, 22


class Elf:
    def __init__(self, path):
        d = self.d = open(path, 'rb').read()
        shoff, = struct.unpack_from('<Q', d, 0x28)
        shentsize, shnum, shstrndx = struct.unpack_from('<HHH', d, 0x3a)
        self.sec = []
        for i in range(shnum):
            name, typ, flags, addr, off, size, link, info, align, entsize = struct.unpack_from('<IIQQQQIIQQ', d, shoff + i * shentsize)
            self.sec.append(dict(name=name, type=typ, flags=flags, off=off, size=size, link=link, info=info, align=align))
        strs = self.sec[shstrndx]
        for s in self.sec:
            s['name'] = self.cstr(strs['off'] + s['name'])
        self.byname = {s['name']: i for i, s in enumerate(self.sec)}
        self.sym = []
        for s in self.sec:
            if s['type'] == SHT_SYMTAB:
                st = self.sec[s['link']]
                for k in range(s['size'] // 24):
                    name, info, other, shndx, value, size = struct.unpack_from('<IBBHQQ', d, s['off'] + 24 * k)
                    self.sym.append(dict(name=self.cstr(st['off'] + name), bind=info >> 4, type=info & 15, shndx=shndx, value=value, size=size))
        self.rela = {}
        for s in self.sec:
            if s['type'] == SHT_RELA:
                rs = []
                for k in range(s['size'] // 24):
                    off, info, add = struct.unpack_from('<QQq', d, s['off'] + 24 * k)
                    rs.append((off, info >> 32, info & 0xffffffff, add))
                self.rela[self.sec[s['info']]['name']] = sorted(rs)

    def cstr(self, off):
        return self.d[off:self.d.index(b'\0', off)].decode()

    def data(self, name):
        s = self.sec[self.byname[name]]
        return self.d[s['off']:s['off'] + s['size']]


def main():
    mode, src, dst = sys.argv[1:4]
    parts = mode.split('+')
    mode = parts[0]
    switches = 'sw' in parts
    copies = 'cp' in parts
    e = Elf(src)
    text_idx = e.byname['.text']
    text_size = e.sec[text_idx]['size']
    targets = set()

    def sec_label(idx):
        return '.Lsec_' + e.sec[idx]['name'].strip('.').replace('.', '_')

    def expr(symi, add):
        """An assembler expression for symbol symi plus add."""
        s = e.sym[symi]
        if s['shndx'] == 0:
            return s['name'] + ('%+d' % add if add else '')
        if s['type'] == 6:  # TLS
            return s['name'] + ('%+d' % add if add else '')
        if s['shndx'] == text_idx:
            targets.add(s['value'] + add)
            return '.Lt_%x' % (s['value'] + add)
        return '%s+%d' % (sec_label(s['shndx']), s['value'] + add)

    dis = subprocess.run(['objdump', '-dw', '--no-show-raw-insn', '-j', '.text', src], stdout=subprocess.PIPE, text=True, check=True).stdout
    insns = []
    for line in dis.splitlines():
        m = re.match(r'^\s*([0-9a-f]+):\t(.*)$', line)
        if m:
            insns.append([int(m.group(1), 16), m.group(2).strip()])
    rel = e.rela.get('.text', [])
    ri = 0
    out_insns = []
    for k, (addr, txt) in enumerate(insns):
        nxt = insns[k + 1][0] if k + 1 < len(insns) else text_size
        mine = []
        while ri < len(rel) and rel[ri][0] < nxt:
            mine.append(rel[ri])
            ri += 1
        txt = re.sub(r'^(rex(\.[WRXB]+)?\s+)+', '', txt)
        comment_target = None
        m = re.search(r'#\s*([0-9a-f]+)\s*<', txt)
        if m:
            comment_target = int(m.group(1), 16)
        txt = re.sub(r'\s*#.*$', '', txt)
        m = re.match(r'^(j\w+|call)\s+([0-9a-f]+)\s+<[^>]*>$', txt)
        if m:
            if mine:
                off, symi, typ, add = mine.pop()
                assert typ in (R_PC32, R_PLT32), (hex(addr), txt, typ)
                op = expr(symi, add + (nxt - off))
            else:
                t = int(m.group(2), 16)
                targets.add(t)
                op = '.Lt_%x' % t
            txt = '%s\t%s' % (m.group(1), op)
        elif '(%rip)' in txt:
            if mine:
                off, symi, typ, add = mine.pop()
                if typ == R_GOTTPOFF:
                    assert add == -4 and off + 4 == nxt, (hex(addr), txt)
                    op = e.sym[symi]['name'] + '@gottpoff'
                else:
                    assert typ in (R_PC32, R_PLT32), (hex(addr), txt, typ)
                    op = expr(symi, add + (nxt - off))
            else:
                assert comment_target is not None, (hex(addr), txt)
                targets.add(comment_target)
                op = '.Lt_%x' % comment_target
            txt, n = re.subn(r'(-?0x[0-9a-f]+)?\(%rip\)', lambda _m: op + '(%rip)', txt)
            assert n == 1, (hex(addr), txt)
        elif mine:
            off, symi, typ, add = mine.pop()
            assert typ == R_64 and txt.startswith('movabs'), (hex(addr), txt, typ)
            txt, n = re.subn(r'\$0x[0-9a-f]+', lambda _m: '$' + expr(symi, add), txt, count=1)
            assert n == 1
        assert not mine, (hex(addr), txt, mine)
        out_insns.append((addr, txt))
    assert ri == len(rel)

    # functions: FUNC symbols in .text
    funcs = sorted((s['value'], s['name'], s['bind']) for s in e.sym if s['type'] == 2 and s['shndx'] == text_idx)
    starts = [f[0] for f in funcs] + [text_size]
    index = {a: i for i, (a, _t) in enumerate(out_insns)}
    rewritten = {}
    stats = dict(functions=len(funcs), kept=0, operands=0)
    if mode in ('rsp', 'nofp'):
        for fi, (fa, fname, _b) in enumerate(funcs):
            lo, hi = index[fa], index.get(starts[fi + 1], len(out_insns))
            K = None
            ks = {}
            ok = True
            new = {}
            for i in range(lo, hi):
                addr, txt = out_insns[i]
                ks[addr] = K
                mn = txt.split()[0]
                ops = txt[len(mn):].strip()
                t2 = txt
                if '(%rbp' in ops:
                    if K is None or mn in ('push', 'pop') or '(%rbp,' in ops or ',%rbp' in ops.split('(%rbp)')[0][-6:]:
                        ok = False
                        break
                    def sub(m, K=K):
                        d = int(m.group(1), 16) if m.group(1) else 0
                        v = d + K
                        if v < 0:
                            raise ValueError
                        return ('0x%x' % v if v else '') + '(%rsp)'
                    try:
                        t2, n = re.subn(r'(-?0x[0-9a-f]+)?\(%rbp\)', sub, txt)
                    except ValueError:
                        ok = False
                        break
                    stats['operands'] += n
                if re.match(r'^push\s+%rbp$', txt) and i == lo:
                    if mode == 'nofp':
                        t2 = 'sub\t$8,%rsp'
                elif re.match(r'^mov\s+%rsp,%rbp$', txt) and i == lo + 1:
                    K = 0
                    if mode == 'nofp':
                        t2 = None
                elif mn == 'push':
                    K = None if K is None else K + 8
                elif mn == 'pop':
                    if ops == '%rbp' or K is None:
                        ok = False
                        break
                    K -= 8
                elif mn == 'leave':
                    if K is None:
                        ok = False
                        break
                    if mode == 'nofp':
                        t2 = 'add\t$%d,%%rsp' % (K + 8)
                    K = None
                elif ops.endswith(',%rsp'):
                    m = re.match(r'^\$0x([0-9a-f]+),%rsp$', ops)
                    if K is None or not m or mn not in ('sub', 'add'):
                        ok = False
                        break
                    K += int(m.group(1), 16) if mn == 'sub' else -int(m.group(1), 16)
                elif '%rbp' in ops and '(%rbp)' not in ops:
                    ok = False
                    break
                new[i] = t2
            if ok:
                for i in range(lo, hi):
                    addr, txt = out_insns[i]
                    m = re.match(r'^(j\w+)\s+\.Lt_([0-9a-f]+)$', txt)
                    if m:
                        t = int(m.group(2), 16)
                        if not (fa <= t < starts[fi + 1]) or ks.get(t, 'x') != ks[addr]:
                            ok = False
                            break
            if ok:
                rewritten.update(new)
            else:
                stats['kept'] += 1
                sys.stderr.write('kept %s\n' % fname)

    for nm in ('.rodata', '.data', '.tdata'):
        for off, symi, typ, add in e.rela.get(nm, []):
            expr(symi, add)  # registers the code addresses data points at, before the text is written
    w = []
    w.append('\t.text')
    w.append('.Lsec_text:')
    names = {}
    seen = set()
    for s in e.sym:
        if s['shndx'] == text_idx and s['type'] == 2 and s['name']:
            names.setdefault(s['value'], []).append(s)
    runs = {}
    skip = set()
    tables = []
    if switches:
        named = set(names)
        i = 0
        while i + 1 < len(out_insns):
            cases = []
            reg = None
            j = i
            while j + 1 < len(out_insns):
                m = re.match(r'^cmp\s+\$(0x[0-9a-f]+),(%e[a-z][a-z]|%r\d+d)$', out_insns[j][1])
                m2 = re.match(r'^je\s+(\.Lt_[0-9a-f]+)$', out_insns[j + 1][1])
                inner = j > i and (out_insns[j][0] in targets or out_insns[j][0] in named)
                if not m or not m2 or inner or (reg is not None and m.group(2) != reg) or out_insns[j + 1][0] in targets:
                    break
                reg = m.group(2)
                cases.append((int(m.group(1), 16), m2.group(1)))
                j += 2
            vals = [c for c, _l in cases]
            if len(cases) >= 4 and len(set(vals)) == len(vals) and max(vals) - min(vals) + 1 <= 10 * len(cases):
                runs[i] = (reg, cases)
                skip.update(range(i + 1, j))
                stats['chains'] = stats.get('chains', 0) + 1
                stats['cases'] = stats.get('cases', 0) + len(cases)
            i = j if j > i else i + 1
    for i, (addr, txt) in enumerate(out_insns):
        if i in skip:
            continue
        for s in names.get(addr, []):
            nm = s['name']
            if nm in seen:
                continue
            seen.add(nm)
            if s['bind'] == 1:
                w.append('\t.globl\t' + nm)
            w.append('\t.type\t%s,@function' % nm)
            w.append(nm + ':')
        if addr in targets:
            w.append('.Lt_%x:' % addr)
        if i in runs:
            reg, cases = runs[i]
            lo = min(c for c, _l in cases)
            hi = max(c for c, _l in cases)
            n = len(tables)
            r64 = {'%eax': '%rax', '%ebx': '%rbx', '%ecx': '%rcx', '%edx': '%rdx', '%esi': '%rsi', '%edi': '%rdi'}.get(reg, reg[:-1])
            w.append('\tlea\t%d(%s),%%eax' % (-lo, r64))
            w.append('\tcmp\t$%d,%%eax' % (hi - lo))
            w.append('\tja\t.Lsw_%d' % n)
            w.append('\tlea\t.Ljt_%d(%%rip),%%r11' % n)
            w.append('\tmovslq\t(%r11,%rax,4),%rax')
            w.append('\tadd\t%r11,%rax')
            w.append('\tjmp\t*%rax')
            w.append('.Lsw_%d:' % n)
            by = dict(cases)
            tables.append([by.get(v, '.Lsw_%d' % n) for v in range(lo, hi + 1)])
            continue
        if copies and i + 1 < len(out_insns) and out_insns[i + 1][1].startswith('rep movsb') and out_insns[i + 1][0] not in targets:
            m = re.match(r'^mov\s+\$(0x[0-9a-f]+),%ecx$', txt)
            if m and 16 <= int(m.group(1), 16) <= 256:
                size = int(m.group(1), 16)
                offs = list(range(0, size - 15, 16)) + ([size - 16] if size % 16 else [])
                for o in offs:
                    w.append('\tmovups\t%d(%%rsi),%%xmm15' % o)
                    w.append('\tmovups\t%%xmm15,%d(%%rdi)' % o)
                skip.add(i + 1)
                stats['copies'] = stats.get('copies', 0) + 1
                continue
        t = rewritten.get(i, txt) if i in rewritten else txt
        if t is not None:
            w.append('\t' + t)
    if text_size in targets:
        w.append('.Lt_%x:' % text_size)
    missing = targets - set(index) - {text_size}
    assert not missing, sorted(hex(x) for x in missing)[:5]

    for idx, s in enumerate(e.sec):
        nm = s['name']
        if nm not in ('.rodata', '.data', '.bss', '.tbss', '.tdata'):
            continue
        flags = {'.rodata': '"a",@progbits', '.data': '"aw",@progbits', '.bss': '"aw",@nobits', '.tbss': '"awT",@nobits', '.tdata': '"awT",@progbits'}[nm]
        w.append('\t.section\t%s,%s' % (nm, flags))
        w.append('\t.balign\t%d' % max(1, s['align']))
        w.append(sec_label(idx) + ':')
        labels = {}
        for sy in e.sym:
            if sy['shndx'] == idx and sy['bind'] == 1 and sy['name']:
                labels.setdefault(sy['value'], []).append(sy)
        relocs = {r[0]: r for r in e.rela.get(nm, [])}
        events = sorted(set(labels) | set(relocs) | {s['size']})
        nobits = s['type'] == SHT_NOBITS
        data = b'' if nobits else e.data(nm)
        pos = 0

        def fill(a, b):
            if b <= a:
                return
            if nobits:
                w.append('\t.zero\t%d' % (b - a))
            else:
                for c in range(a, b, 32):
                    w.append('\t.byte\t' + ','.join(str(x) for x in data[c:min(b, c + 32)]))

        for ev in events:
            fill(pos, ev)
            pos = max(pos, ev)
            for sy in labels.get(ev, []):
                w.append('\t.globl\t' + sy['name'])
                w.append('\t.type\t%s,%s' % (sy['name'], '@tls_object' if sy['type'] == 6 else '@object'))
                if sy['size']:
                    w.append('\t.size\t%s,%d' % (sy['name'], sy['size']))
                w.append(sy['name'] + ':')
            if ev in relocs:
                off, symi, typ, add = relocs[ev]
                assert typ == R_64, (nm, hex(off), typ)
                w.append('\t.quad\t' + expr(symi, add))
                pos = ev + 8
    if tables:
        w.append('\t.section\t.rodata,"a",@progbits')
        for n, tab in enumerate(tables):
            w.append('\t.balign\t4')
            w.append('.Ljt_%d:' % n)
            for t in tab:
                w.append('\t.long\t%s-.Ljt_%d' % (t, n))
    w.append('\t.section\t.note.GNU-stack,"",@progbits')
    open(dst, 'w').write('\n'.join(w) + '\n')
    sys.stderr.write('%s %s: %d functions, %d kept on %%rbp, %d operands rewritten, %d chains with %d cases became tables, %d rep movsb copies became moves\n' % ('+'.join(parts), src.split('/')[-1], stats['functions'], stats['kept'], stats['operands'], stats.get('chains', 0), stats.get('cases', 0), stats.get('copies', 0)))


main()
