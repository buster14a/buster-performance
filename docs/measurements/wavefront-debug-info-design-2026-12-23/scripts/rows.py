# The line-table prototype (rows.c) on sqlite3.c. Clang's instructions, jumps and positions stand in for the engine's
# micro-ops, with functions in source order, as the engine emits them. Checks the rows, lines, columns and marks that the
# prototype returns, reads its line program back with llvm-dwarfdump, compares its marks with clang's and counts its
# instructions.
#   python3 -I rows.py [CONFIGURATION...] [--no-count]
import array
import bisect
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import DWARFDUMP, HERE, OBJDUMP, VECTOR, assemble, jumps, line_rows, must, path, put, run, sqlite, sqlite_object
from dwarf import line_program

# name: (whether plain reads of locals give up their own rows, build flags)
CONFIGURATIONS = {'design': (False, []), 'wide-windows': (False, ['-DWIDE=1']), 'folded-reads': (True, [])}
PLAIN = re.compile(r'mov(l|q|slq|zbl|sbl|zwl|swl|ss|sd|sbq|zbq|swq|zwq|b|w)$')
MARK, PROLOGUE_END, EPILOGUE_BEGIN = 0x10000, 0x0a00, 0x0b00
u32 = lambda values: array.array('I', values)


def clang():
    """Clang's rows as (address, position, flags), its instructions, its jumps, and the source's line starts."""
    src, obj = sqlite(), sqlite_object('-g')
    starts = [0] + [m.end() for m in re.finditer(b'\n', src)]
    # A function's first row has no column and gets the first. Code without a line (joins of && and ||, and jumps between
    # blocks) gets the position of the row after it.
    rows, following = [], None
    for a, line, column, flags in reversed(line_rows(obj)):
        following = starts[line - 1] + max(column, 1) - 1 if line else following
        rows.append((a, following, flags + ([] if line else ['no line'])))
    rows.reverse()
    code = re.findall(r'^\s*([0-9a-f]+):\s+(\S+)[ \t]*([^\n]*)$', run([OBJDUMP, '-d', '--no-show-raw-insn', obj]), re.M)
    code = [(int(a, 16), bool(PLAIN.match(op) and re.match(r'-?0x[0-9a-f]+\(%rbp\), %', args))) for a, op, args in code]
    # clang emits static functions when they are first used: move them all to the order of the source
    info = run([DWARFDUMP, '--debug-info', obj])
    functions = sorted((int(a, 16), int(b, 16)) for a, b in re.findall(r'DW_TAG_subprogram\n\s+DW_AT_low_pc\s+\((0x[0-9a-f]+)\)\n\s+DW_AT_high_pc\s+\((0x[0-9a-f]+)\)', info))
    lows, at = [f[0] for f in functions], [r[0] for r in rows]
    moved, end = {}, 0
    for lo, hi in sorted(functions, key=lambda f: rows[bisect.bisect_left(at, f[0])][1]):
        moved[lo] = end - lo
        end += (hi - lo + 15) & ~15
    move = lambda a: a + moved[lows[bisect.bisect_right(lows, a) - 1]]
    return (src, starts, sorted((move(a), p, f) for a, p, f in rows), sorted((move(a), plain) for a, plain in code if a < functions[-1][1]),
            [(move(a), move(t)) for a, t in jumps(obj)[0]])


SOURCE, STARTS, CLANG, CODE, JUMPS = clang()
AT_CLANG = [r[0] for r in CLANG]


def row_of(at, a):
    return bisect.bisect_right(at, a) - 1


def one(name, count):
    folded, build = CONFIGURATIONS[name]
    print('== %s%s' % (name, ''.join(' ' + f for f in build)))
    position = [CLANG[row_of(AT_CLANG, a)][1] for a, _ in CODE]
    if folded:
        lines = [bisect.bisect_right(STARTS, p) for p in position]
        n = 0
        for k in range(len(CODE) - 2, -1, -1):
            if CODE[k][1] and lines[k] == lines[k + 1] and position[k] != position[k + 1]:
                position[k] = position[k + 1]
                n += 1
        print('plain reads of locals: %d of %d instructions; %d take the position of what follows' % (sum(p for _, p in CODE), len(CODE), n))

    # Labels are numbered as their first jump is met. A prologue's end and an epilogue's start have one too, since rows
    # start there whatever their positions.
    label, goes = {}, {}
    for a, t in JUMPS:
        goes.setdefault(a, []).append(label.setdefault(t, len(label)))
    for a, _, flags in CLANG:
        if 'prologue_end' in flags or 'epilogue_begin' in flags:
            label.setdefault(a, len(label))
    ops = []  # offset, length, position, argument
    for k, (a, _) in enumerate(CODE):
        if a in label:
            ops.append((a, 0, position[k - 1] if k else 0, label[a]))
        to = goes.get(a, [])
        ops.append((a, CODE[k + 1][0] - a if k + 1 < len(CODE) else 1, position[k], to[0] | 1 << 31 if to else 0))
        ops.extend((a, 0, position[k], t | 1 << 31) for t in to[1:])  # the further entries of a switch's table
    flags = [(a, MARK | PROLOGUE_END if 'prologue_end' in f else EPILOGUE_BEGIN) for a, _, f in CLANG if 'prologue_end' in f or 'epilogue_begin' in f]

    exe, out = path('rows-' + name), path('rows-' + name + '.out')
    must(['clang', '-O3', '-std=gnu17', '-fno-pie', '-no-pie', '-Wall', '-Wextra', *VECTOR, *build, os.path.join(HERE, 'rows.c'), '-o', exe])
    files = [put('source', SOURCE), *(put('ops%d' % k, u32(column).tobytes()) for k, column in enumerate(zip(*ops))), put('flags', u32(v for f in flags for v in f).tobytes())]
    print(must([exe, *files, out, *(['--count'] if count else [])]).decode(), end='')
    with open(out, 'rb') as f:
        data = f.read()
    n, size = array.array('I', data[:8])
    offset, found, line, column = (array.array('I', data[8 + 4 * n * k:8 + 4 * n * (k + 1)]) for k in range(4))
    program = data[8 + 16 * n:8 + 16 * n + size]

    # what it should have found, worked out one row at a time
    want, last = [], None
    for a, length, p, _ in ops:
        if length and (p != last or a in label):
            want.append((a, p))
            last = p
    at = [a for a, _ in want]
    lines = [bisect.bisect_right(STARTS, p) for _, p in want]
    marks = [l != before for l, before in zip(lines, [1] + lines)]
    for a, t in JUMPS:
        marks[row_of(at, t)] |= lines[row_of(at, a)] != lines[row_of(at, t)]
    for a, f in flags:
        marks[row_of(at, a)] |= f & MARK != 0
    places = [(a, l, p - STARTS[l - 1] + 1) for (a, p), l in zip(want, lines)]
    print('rows found: %s | lines and columns: %s | of %d' % (list(zip(offset, found)) == want, list(zip(offset, line, column)) == places, len(want)))
    head, tail = line_program('a.c', [], '.Lend', '.Lt').split('\t.quad .Lt\n')
    end = tail.index('\t.byte 0,1,1')
    text = '\t.text\n.Lt:\t.zero %d\n.Lend:\n%s\t.quad .Lt\n\t.incbin "%s"\n\t.byte 2\n\t.uleb128 16\n%s' % (CODE[-1][0] + 64, head, put('program', program), tail[end:])
    got = line_rows(assemble(text, 'rows.o'))
    print('llvm-dwarfdump reads back: rows %s | marks %s, %d | prologue_end %d | epilogue_begin %d | %.2f bytes a row' % (
        [r[:3] for r in got] == places, ['is_stmt' in f for *_, f in got] == marks, sum(marks), sum('prologue_end' in f for *_, f in got), sum('epilogue_begin' in f for *_, f in got), size / n))

    # Clang marks the first row with a line after code without one; here that row starts where the code does.
    ours, theirs = {a for a, _, _, f in got if 'is_stmt' in f}, {a for a, _, f in CLANG if 'is_stmt' in f}
    after = {b: a for (a, _, f), (b, _, g) in zip(CLANG, CLANG[1:]) if 'no line' in f and 'no line' not in g}
    moved = {a for a in theirs - ours if any(after.get(a, a) <= o < a for o in ours - theirs)}
    extra = ours - theirs
    print("clang's marks: %d; at the same address here %d, on the code without a line before it %d, missing %d" % (len(theirs), len(theirs & ours), len(moved), len(theirs - ours - moved)))
    print("marks only here: %d, of which on code that clang gives no line %d" % (len(extra), sum('no line' in CLANG[row_of(AT_CLANG, a)][2] for a in extra)))


for name in [a for a in sys.argv[1:] if not a.startswith('--')] or CONFIGURATIONS:
    one(name, '--no-count' not in sys.argv)
