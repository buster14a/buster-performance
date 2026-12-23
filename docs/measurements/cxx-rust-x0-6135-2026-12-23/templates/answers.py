"""Compares the reader's answers with clang's. usage: answers.py UNIT TAPE KEY READ_CHECK_OUTPUT [list|every|classes]

For every expression that both have (the same first and last token) in a template's body: does its type wait for the
template's arguments? Prints one line; with `list` also the differences by clang's class with examples, with `every` each difference on a line of
its own, and with `classes` how many expressions of each class were compared.
"""
import collections
import sys

sys.path.insert(0, __file__.rsplit('/', 1)[0])
from tape import read

KINDS = ['name', 'literal', 'member', 'call', 'operator', 'cast', 'construct', 'braced list', 'lambda', 'this', 'other']


def main():
    unit, tape, key, got = sys.argv[1:5]
    mode = sys.argv[5] if len(sys.argv) > 5 else ''
    listed = mode == 'list'
    mine = {}
    covered = {}
    body = None
    for line in open(got):
        f = line.split()
        if f[0] == 'F':
            body = int(f[1])
            covered[body] = (int(f[2]), f[3] == '1')
        else:
            mine.setdefault((int(f[1]), int(f[2])), []).append((int(f[3]), f[4] == '1', f[5] == '1', int(f[6])))
    tokens = read_tokens = 0
    functions = missing_functions = 0
    seen = both = differ = value_differ = 0
    bound = wrongly_bound = 0
    by_class = collections.Counter()
    all_class = collections.Counter()
    examples = collections.defaultdict(list)
    absent = collections.Counter()
    ok = False
    kinds, data, text = read(tape)

    def words(a, b):
        return ' '.join(text[data[i]] if kinds[i] == 1 else f'<{kinds[i]}>' for i in range(a, min(b, a + 14)))

    for line in open(key):
        f = line.split()
        if f[0] == 'F':
            first, last = int(f[2]), int(f[3])
            functions += 1
            tokens += last - first + 1
            ok = first in covered and covered[first][1] and covered[first][0] == last
            read_tokens += last - first + 1 if ok else 0
            if not ok:
                missing_functions += 1
                if listed and missing_functions < 12:
                    print(f'  function not read: {f[5]} at {first}..{last}: {words(first - 12, first + 2)}')
        elif f[0] == 'E' and ok:
            seen += 1
            place = (int(f[1]), int(f[2]))
            found = mine.get(place)
            if found is None:
                absent[f[3]] += 1
                if listed and len(examples['absent ' + f[3]]) < 4:
                    examples['absent ' + f[3]].append(f'{place[0]}..{place[1]} {words(place[0], place[1] + 1)}')
                continue
            both += 1
            waits = f[4] == '1'
            all_class[f[3]] += 1
            if all(m[1] != waits for m in found):
                differ += 1
                name = f'{f[3]}: clang {"waits" if waits else "settled"}, here {"settled" if waits else "waits"}'
                by_class[name] += 1
                if mode == 'every':
                    print(f'{unit}\t{f[3]}\t{"waits" if waits else "settled"}\t{"settled" if waits else "waits"}\t{place[0]}\t{place[1]}\t{words(place[0], place[1] + 1)}')
                if listed and len(examples[name]) < 6:
                    examples[name].append(f'{place[0]}..{place[1]} {words(place[0], place[1] + 1)}')
            elif all((m[1] or m[2]) != (f[6] == '1') for m in found):
                value_differ += 1
                by_class[f'{f[3]}: only what waits inside differs, clang {f[6]}'] += 1
                if listed and len(examples['v' + f[3] + f[6]]) < 3:
                    examples['v' + f[3] + f[6]].append(f'{place[0]}..{place[1]} {words(place[0], place[1] + 1)}')
            if int(f[7]) >= 0 and any(m[3] >= 0 for m in found):
                bound += 1
                if all(m[3] != int(f[7]) for m in found if m[3] >= 0):
                    wrongly_bound += 1
                    if listed and len(examples['bound']) < 12:
                        examples['bound'].append(f'{place[0]} {words(place[0], place[1] + 1)}: clang {f[7]}, here {[m[3] for m in found]}')
    if mode == 'classes':
        wrong = collections.Counter()
        for name, n in by_class.items():
            if ': clang' in name:
                wrong[name.split(':')[0]] += n
        for name in sorted(set(all_class) | set(absent)):
            print(f'{unit}\t{name}\t{all_class[name] + absent[name]}\t{all_class[name]}\t{wrong[name]}')
    if mode in ('classes', 'every'):
        return
    print(f'{unit}\t{functions}\t{functions - missing_functions}\t{tokens}\t{100 * read_tokens / tokens:.2f}\t{seen}\t{100 * both / max(1, seen):.2f}\t{differ}\t'
          f'{100 * differ / max(1, both):.3f}\t{value_differ}\t{bound}\t{wrongly_bound}')
    if listed:
        for name, n in by_class.most_common(60):
            print(f'  {n:6} {name}')
            for e in examples.get(name, []):
                print(f'           {e}')
        for name, n in absent.most_common(16):
            print(f'  {n:6} not found here: {name}')
            for e in examples['absent ' + name]:
                print(f'           {e}')
        for e in examples['bound']:
            print(f'  bound: {e}')
        for name in examples:
            if name.startswith('v'):
                print(f'  inside {name[1:]}: {examples[name]}')


main()
