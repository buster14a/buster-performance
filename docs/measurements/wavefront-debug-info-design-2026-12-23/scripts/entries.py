# The entry prototype (entries.c) on sqlite3.c: records the events of clang's functions, scopes, parameters and locals,
# writes them, and reads every entry, name, line and location list back with llvm-dwarfdump.
# The names, scopes, lines and addresses are clang's. The homes are made up: up to five registers a function, in the
# proportions of the engine's own object (engine.py), and every entry has the type int.
#   python3 -I entries.py [--no-count]
import array
import collections
import os
import random
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import DWARFDUMP, HERE, VECTOR, assemble, must, path, put, run, sqlite_object

P_REG, P_MEM, P_STK, L_REG, L_MEM, OPEN, CLOSE, FUNC = range(8)
IN = [(5, 'RDI'), (4, 'RSI'), (1, 'RDX'), (2, 'RCX'), (8, 'R8'), (9, 'R9')]
HOME = [(3, 'RBX'), (13, 'R13'), (14, 'R14'), (15, 'R15'), (12, 'R12')]
DIE = re.compile(r'^0x[0-9a-f]+:( +)(DW_TAG_\w+|NULL)((?:\n(?!0x)[^\n]*)*)', re.M)


def attribute(text, name, pattern):
    m = re.search(name + r'\s+\(' + pattern + r'\)', text)
    return m.group(1) if m else None


names, blob = {}, bytearray()


def name_id(s):
    if s not in names:
        names[s] = (len(names), len(blob), len(s))
        blob.extend(s.encode() + b'\0')
    return names[s][0]


events, want = [], [('compile_unit', 'sqlite3.c', 0), ('base_type', 'int', 0)]
chance = random.Random(1)
left_out = 0
stack = []  # what each open entry is: a function, a scope or something else
fn = None
for m in DIE.finditer(run([DWARFDUMP, '--debug-info', sqlite_object('-g')])):
    tag, a = m.group(2), m.group(3)
    if tag == 'NULL':
        top = stack.pop() if stack else None
        if top in ('function', 'scope'):
            events.append((CLOSE, 0, 0, 0, 0, 0, 0))
            used.pop(), ranges.pop()
            fn = None if top == 'function' else fn
        continue
    follow = re.match(r'\n0x[0-9a-f]+:( +)', m.string[m.end():m.end() + 80])
    children = bool(follow and len(follow.group(1)) > len(m.group(1)))
    name, line = attribute(a, 'DW_AT_name', '"([^"]*)"'), attribute(a, 'DW_AT_decl_line', r'(\d+)')
    lo, hi = attribute(a, 'DW_AT_low_pc', '(0x[0-9a-f]+)'), attribute(a, 'DW_AT_high_pc', '(0x[0-9a-f]+)')
    kind = 'other'
    if tag == 'DW_TAG_subprogram' and lo:
        fn = (int(lo, 16), int(hi, 16))
        used, ranges, params, slot, kind = [0], [fn], 0, -56, 'function'
        events.append((FUNC, name_id(name), int(line), 0, fn[0], fn[0], fn[1]))
        want.append(('subprogram', name, int(line)))
        if not children:
            events.append((CLOSE, 0, 0, 0, 0, 0, 0))
            fn = None
    elif fn and tag == 'DW_TAG_formal_parameter' and name:
        params += 1
        store = fn[0] + 8 + 4 * params
        if params > 6:
            events.append((P_STK, name_id(name), int(line), 8 * (params - 7), fn[0], fn[0], fn[1]))
        elif used[-1] < 5 and chance.random() < 0.8:
            events.append((P_REG, name_id(name), int(line), used[-1] | (params - 1) << 8, fn[0], store, fn[1] - 2))
            used[-1] += 1
        else:
            slot -= 8
            events.append((P_MEM, name_id(name), int(line), slot & 0xffffff | (params - 1) << 24, fn[0], store, fn[1]))
        want.append(('formal_parameter', name, int(line)))
    elif fn and tag == 'DW_TAG_variable' and name and 'fbreg' in a:
        l, h = ranges[-1]
        if used[-1] < 5 and chance.random() < 0.62:
            store = min(l + 12, h - 1)
            events.append((L_REG, name_id(name), int(line), used[-1], store, store, h))
            used[-1] += 1
        else:
            slot -= 8
            events.append((L_MEM, name_id(name), int(line), slot & 0xffffff, 0, 0, 0))
        want.append(('variable', name, int(line)))
    elif fn and tag == 'DW_TAG_lexical_block' and children:
        if lo and hi:
            kind = 'scope'
            r = (int(lo, 16), int(hi, 16))
            events.append((OPEN, 0, 0, 0, r[0], r[0], r[1]))
            used.append(used[-1]), ranges.append(r)
            want.append(('lexical_block', '', 0))
        else:
            left_out += 1  # clang splits it into several ranges; what it declares is kept
    if children:
        stack.append(kind)

print('events', len(events), dict(collections.Counter('P_REG P_MEM P_STK L_REG L_MEM OPEN CLOSE FUNC'.split()[e[0]] for e in events)), '| names', len(names),
      '| longest', max(l for _, _, l in names.values()), '| scopes with several ranges, left out:', left_out)
u32 = lambda n, values: put(n, array.array('I', values).tobytes())
columns = [u32('column%d' % c, [e[c] for e in events]) for c in range(7)]
order = sorted(names.values())
exe, out = path('entries'), path('entries.out')
must(['clang', '-O3', '-std=gnu17', '-Wall', '-Wextra', *VECTOR, os.path.join(HERE, 'entries.c'), '-o', exe])
INT = 0x48  # the offset of `int` in the unit below; the check of the names' types would show a wrong one
print(must([exe, *columns, put('names', bytes(blob) + bytes(64)), u32('offsets', [o for _, o, _ in order]), u32('lengths', [l for _, _, l in order]), out, str(INT),
            *([] if '--no-count' in sys.argv else ['--count'])]).decode(), end='')

with open(out, 'rb') as f:
    data = f.read()
info, lists, rngs, nl, nr = array.array('I', data[:20])
parts, at = [], 20
for size in (info, lists, rngs, 4 * nl, 4 * nr):
    parts.append(data[at:at + size])
    at += size


def table(offsets, n):
    """DWARF counts a list's offset from the offset table, the writer from the first list."""
    return array.array('I', [v + 4 * n for v in array.array('I', offsets)]).tobytes()


obj = assemble('''\t.text
.Lt:\t.zero %d
.Lte:
\t.section .debug_abbrev,"",@progbits
.Lab:\t.byte 1,0x11,1,0x74,0x17
\t.uleb128 0x8c
\t.byte 0x17,0x11,1,0x12,6,0x13,5,0x25,8,3,8,0,0
\t.byte 2,0x24,0,0x3e,0xb,0xb,0xb,3,8,0,0
\t.byte 5,0x2e,1,0x49,0x13,0x3b,0xf,0x55,0x23,0x40,0x18,3,8,0,0
\t.byte 7,5,0,0x49,0x13,0x3b,0xf,2,0x22,3,8,0,0
\t.byte 8,5,0,0x49,0x13,0x3b,0xf,2,0x18,3,8,0,0
\t.byte 9,0x34,0,0x49,0x13,0x3b,0xf,2,0x22,3,8,0,0
\t.byte 10,0x34,0,0x49,0x13,0x3b,0xf,2,0x18,3,8,0,0
\t.byte 11,0xb,1,0x55,0x23,0,0
\t.byte 0
\t.section .debug_info,"",@progbits
.Lcu:\t.long .Le-.Ls
.Ls:\t.short 5
\t.byte 1,8
\t.long .Lab
\t.byte 1
\t.long .Lrb,.Llb
\t.quad .Lt
\t.long .Lte-.Lt
\t.short 0x1d
\t.string "buster wavefront prototype"
\t.string "sqlite3.c"
.Lint:\t.byte 2,5,4
\t.string "int"
\t.incbin "%s"
\t.byte 0
.Le:
\t.section .debug_loclists,"",@progbits
\t.long .Lle-.Lls
.Lls:\t.short 5
\t.byte 8,0
\t.long %d
.Llb:\t.incbin "%s"
\t.incbin "%s"
.Lle:
\t.section .debug_rnglists,"",@progbits
\t.long .Lre-.Lrs
.Lrs:\t.short 5
\t.byte 8,0
\t.long %d
.Lrb:\t.incbin "%s"
\t.incbin "%s"
.Lre:
''' % (max(e[6] for e in events) + 16, put('info', parts[0]), nl, put('list_at', table(parts[3], nl)), put('lists', parts[1]), nr,
       put('range_at', table(parts[4], nr)), put('ranges', parts[2])), 'entries.o')
print('llvm-dwarfdump --verify:', run([DWARFDUMP, '--verify', obj]).splitlines()[-1])
text = run([DWARFDUMP, '--debug-info', obj])
got, types = [], set()
for m in DIE.finditer(text):
    if m.group(2) != 'NULL':
        got.append((m.group(2)[7:], attribute(m.group(3), 'DW_AT_name', '"([^"]*)"') or '', int(attribute(m.group(3), 'DW_AT_decl_line', r'(\d+)') or 0)))
        types.add(attribute(m.group(3), 'DW_AT_type', r'0x[0-9a-f]+ "([^"]*)"'))
print('entries, names and lines read back:', got == want, len(got), '| types named:', types - {None})

expect = []
for kind, _, _, home, start, store, end in events:
    if kind == P_REG:
        expect.append([(start, store, 'DW_OP_reg%d %s' % IN[home >> 8]), (store, end, 'DW_OP_reg%d %s' % HOME[home & 7])])
    elif kind == P_MEM:
        expect.append([(start, store, 'DW_OP_reg%d %s' % IN[home >> 24]), (store, end, 'DW_OP_fbreg -%d' % (0x1000000 - (home & 0xffffff)))])
    elif kind == L_REG:
        expect.append([(store, end, 'DW_OP_reg%d %s' % HOME[home & 7])])
found = [[(int(a, 16), int(b, 16), x) for a, b, x in re.findall(r'\[(0x[0-9a-f]+), +(0x[0-9a-f]+)\): ([^\n)]*)', m.group(0))]
         for m in re.finditer(r'DW_AT_location\s+\(indexed[^\n]*((?:\n +\[0x[^\n]*)+)', text)]
print('location lists read back:', found == expect, len(found))
