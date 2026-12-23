# What clang -O0 -g writes for sqlite3.c, and the rules by which it marks statements.
#   python3 -I census.py
import bisect
import collections
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import DWARFDUMP, READELF, SQLITE_DEFS, jumps, line_rows, must, path, put, run, sqlite, sqlite_object
from dwarf import relocations

src = sqlite()
print(run(['clang', '--version']).splitlines()[0])
print('sqlite3.c: %d bytes, %d lines' % (len(src), src.count(b'\n')))
size = {}
for flags in ([], ['-g']):
    t = time.monotonic()
    size[bool(flags)] = os.path.getsize(sqlite_object(*flags))
    print('object%s: %d bytes, %.2f s' % (' with -g' if flags else '', size[bool(flags)], time.monotonic() - t))
obj = sqlite_object('-g')
for name, n in re.findall(r'\]\s+(\.debug_\w+)\s+\S+\s+\S+\s+\S+\s+([0-9a-f]+)', run([READELF, '-SW', obj])):
    print('  %-20s %8d bytes' % (name, int(n, 16)))
count = relocations(run([READELF, '-rW', obj]))
print('debug relocations: %s, in all %d' % (', '.join('%s %d' % c for c in count), sum(n for _, n in count)))

# The bytes these entries take in the design's forms, names inline and included: an abbreviation of 1, a reference of 4,
# a line of 3, a small number of 1 to 3, and 1 for the end of a list of children.
FIXED = {'pointer_type': 5, 'const_type': 5, 'volatile_type': 5, 'restrict_type': 5, 'base_type': 3, 'typedef': 8, 'structure_type': 8, 'union_type': 8, 'member': 10, 'enumeration_type': 10,
         'enumerator': 3, 'array_type': 6, 'subrange_type': 3, 'subroutine_type': 6, 'formal_parameter of a function type': 5, 'unspecified_parameters': 1}
OTHER = {'named variable of static storage': 12, 'label with one range': 12}
region = collections.Counter()
tags = collections.Counter()
for m in re.finditer(r'^0x[0-9a-f]+: +DW_TAG_(\w+)((?:\n(?!0x)[^\n]*)*)', run([DWARFDUMP, '--debug-info', obj]), re.M):
    tag, a = m.group(1), m.group(2)
    if tag == 'variable':
        tag = ('named' if 'DW_AT_name' in a else 'unnamed') + (' variable of static storage' if 'DW_OP_addr' in a else ' variable declared only' if 'DW_AT_declaration' in a else ' local')
    elif tag in ('subprogram', 'lexical_block', 'label'):
        tag += ' with one range' if 'DW_AT_low_pc' in a else ' with several ranges' if 'DW_AT_ranges' in a else ' without an address'
    elif tag == 'formal_parameter':
        tag += ' with a name' if 'DW_AT_name' in a else ' of a function type'
    tags[tag] += 1
    name = re.search(r'DW_AT_name\s+\("([^"]*)"\)', a)
    if tag in FIXED or tag in OTHER:
        region['types' if tag in FIXED else 'globals and labels'] += (FIXED.get(tag) or OTHER[tag]) + (len(name.group(1)) + 1 if name else 0)
print("in the design's forms: %s" % ', '.join('%s %d bytes' % r for r in region.items()))
print('entries: %d' % sum(tags.values()))
for tag, n in tags.most_common(26):
    print('  %-40s %6d' % (tag, n))

rows = line_rows(obj)
why, last, after_zero = collections.Counter(), None, False
changes, entry_line, marked_before = 0, 0, True
for _, line, _, flags in rows:
    marked = 'is_stmt' in flags
    changes += marked != marked_before
    marked_before = marked
    if line == 0:
        why['line 0, %s' % ('marked' if marked else 'not marked')] += 1
        after_zero = True
        continue
    kind = 'prologue_end' if 'prologue_end' in flags else 'line changed' if line != last else 'same line, after a row of line 0' if after_zero else 'same line'
    entry_line += kind == 'prologue_end' and line == last
    why['%s, %s' % (kind, 'marked' if marked else 'not marked')] += 1
    last, after_zero = line, False
print('line rows: %d, marked %d; the mark changes %d times; of the prologue_end rows, %d are on the line of the function\'s first row' % (
    len(rows), sum('is_stmt' in f for *_, f in rows), changes, entry_line))
for k, n in why.most_common():
    print('  %-52s %6d' % (k, n))

# which rows on the line of the row before are marked: those that a jump from another line reaches
small = put('marks.c', '''int one(int a) { return a + 1; }
int ext(int);
int gap(int a, int b)
{
    return (a && b) + ext(a);
}
int loop(int n)
{
    int s = 0;
    while (n > 0) { s += ext(n); n--;
                    s ^= n; }
    for (;;) { if (ext(s)) break;
               s++; }
    return s;
}
''')
must(['clang', '-O0', '-g', '-c', small, '-o', path('marks.o')])
print('a small program with one-line functions and loops:')
for a, line, col, flags in line_rows(path('marks.o')):
    print('  %4x line %2d column %2d %s' % (a, line, col, ' '.join(flags)))

# The rules applied to clang's own rows and jumps, with the marks they predict against clang's.
at = [r[0] for r in rows]
line_at = lambda a: rows[bisect.bisect_right(at, a) - 1][1]
found, direct, tables = jumps(obj)
from_lines = collections.defaultdict(set)  # target: the lines of the jumps to it
for a, target in found:
    from_lines[target].add(line_at(a))
print('direct jumps: %d; switches through a table: %d, with %d entries; targets of all: %d' % (direct, tables, len(found) - direct, len(from_lines)))
last, carried, right, wrong, repeated, previous = None, set(), collections.Counter(), [], 0, None
targets = sorted(from_lines)
for k, (a, line, col, flags) in enumerate(rows):
    marked = 'is_stmt' in flags
    if line == 0:
        # The last block that starts inside this row goes on into the next one. If it starts past the row's own start,
        # code without a line falls into it, and that counts as another line.
        t = bisect.bisect_left(targets, rows[k + 1][0] if k + 1 < len(rows) else a + 1) - 1
        carried = (from_lines[targets[t]] | ({0} if targets[t] > a else set())) if t >= 0 and targets[t] >= a else carried
        assert not marked
        right['4, a row without a line'] += 1
    else:
        rule = ('1, another line' if line != last else '2, prologue_end on the same line' if 'prologue_end' in flags else
                '3, reached from another line' if any(l != line for l in from_lines.get(a, ())) else
                '3, reached in the row without a line before it' if any(l != line for l in carried) else 'none, so not marked')
        if marked == (not rule.startswith('none')):
            right[rule] += 1
        else:
            wrong.append((a, line, col, rule))
        repeated += previous == (line, col)
        last, carried = line, set()
    previous = (line, col)
print('marks predicted by rule: %d of %d right' % (sum(right.values()), len(rows)))
for k, n in sorted(right.items()):
    print('  rule %-48s %6d' % (k, n))
print('rows at the same line and column as the row before: %d' % repeated)
for w in wrong[:6]:
    print('  wrong: %x line %d column %d by rule %s' % w)
