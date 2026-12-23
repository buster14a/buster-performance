"""Compares the reader's answers with clang's. usage: answers.py UNIT TAPE KEY READ_CHECK_OUTPUT [every|classes|named]

For every expression that both have (the same first and last token) in a template's body: does its type wait for the
template's arguments, and does its value? The two directions are counted apart. FALSELY SETTLED is the dangerous one: clang
lets it wait and the reader doesn't, so that an instance would go without something it needs. FALSELY WAITING costs time only.

Prints one line: functions, those read, their tokens in percent, clang's expressions, the compared share in percent, then
settled and waiting by type, and by type or value or anything inside (clang's instantiation-dependent). `every` prints each
difference, `classes` the counts for clang's classes, and `named` those for the constructs that C++ singles out.
"""
import collections
import sys

sys.path.insert(0, __file__.rsplit('/', 1)[0])
from tape import read

PARAMETER = 11  # read.c's NOTE_PARAMETER

NAMED = {
    'a non-type parameter': lambda c, kinds: PARAMETER in kinds,
    "a member of something that waits (T::x, t.x)": lambda c, kinds: c in ('DependentScopeDeclRefExpr', 'CXXDependentScopeMemberExpr'),
    'sizeof, alignof': lambda c, kinds: c == 'UnaryExprOrTypeTraitExpr',
    'sizeof...(pack)': lambda c, kinds: c == 'SizeOfPackExpr',
    'a type trait, noexcept(...), requires': lambda c, kinds: c in ('TypeTraitExpr', 'CXXNoexceptExpr', 'ConceptSpecializationExpr', 'RequiresExpr'),
    "a member of the template's own class": lambda c, kinds: c in ('MemberExpr', 'UnresolvedMemberExpr'),
    'a call': lambda c, kinds: c in ('CallExpr', 'CXXMemberCallExpr', 'CXXOperatorCallExpr'),
}


def main():
    unit, tape, key, got = sys.argv[1:5]
    mode = sys.argv[5] if len(sys.argv) > 5 else ''
    mine, covered = {}, {}
    for line in open(got):
        f = line.split()
        if f[0] == 'F':
            covered[int(f[1])] = (int(f[2]), f[3] == '1')
        else:
            mine.setdefault((int(f[1]), int(f[2])), []).append((int(f[3]), f[4] == '1', f[4] == '1' or f[5] == '1', int(f[6])))
    kinds, data, text = read(tape)

    def words(a, b):
        return ' '.join(text[data[i]] if kinds[i] == 1 else f'<{kinds[i]}>' for i in range(a, min(b, a + 14)))

    n = collections.Counter()
    classes = collections.defaultdict(collections.Counter)
    named = collections.defaultdict(collections.Counter)
    ok = False
    for line in open(key):
        f = line.split()
        if f[0] == 'F':
            first, last = int(f[2]), int(f[3])
            ok = first in covered and covered[first] == (last, True)
            n['functions'] += 1
            n['functions read'] += ok
            n['tokens'] += last - first + 1
            n['tokens read'] += last - first + 1 if ok else 0
        elif f[0] == 'E' and ok:
            place = (int(f[1]), int(f[2]))
            of_type, of_value, inside = (x == '1' for x in f[4:7])
            found = mine.get(place)
            n['expressions'] += 1
            classes[f[3]]['expressions'] += 1
            if found is None:
                continue
            here_kinds = {m[0] for m in found}
            tallies = [n, classes[f[3]]] + [named[name] for name, test in NAMED.items() if test(f[3], here_kinds)]
            # Where several of the reader's expressions stand in one place, each has to be right.
            for what, clang, here in (('type', of_type, [m[1] for m in found]), ('any', of_type or of_value or inside, [m[2] for m in found])):
                settled = clang and not all(here)
                waiting = not clang and any(here)
                for t in tallies:
                    t[what + ' waits'] += clang
                    t[what + ' settled'] += settled
                    t[what + ' waiting'] += waiting
                if mode == 'every' and (settled or waiting):
                    print(f'{unit}\t{f[3]}\t{"type" if what == "type" else "type or value"}\t{"falsely settled" if settled else "falsely waiting"}\t{place[0]}\t{place[1]}\t{words(place[0], place[1] + 1)}')
            for t in tallies:
                t['compared'] += 1
            if int(f[7]) >= 0 and any(m[3] >= 0 for m in found):
                n['bound'] += 1
                n['bound otherwise'] += all(m[3] != int(f[7]) for m in found if m[3] >= 0)
    columns = ('compared', 'type waits', 'type settled', 'type waiting', 'any waits', 'any settled', 'any waiting')
    if mode == 'classes':
        for name in sorted(classes):
            print('\t'.join([unit, name, str(classes[name]['expressions'])] + [str(classes[name][c]) for c in columns]))
    elif mode == 'named':
        for name in NAMED:
            print('\t'.join([unit, name] + [str(named[name][c]) for c in columns]))
    elif mode != 'every':
        print('\t'.join(map(str, (unit, n['functions'], n['functions read'], n['tokens'], f"{100 * n['tokens read'] / n['tokens']:.2f}", n['expressions'], f"{100 * n['compared'] / max(1, n['expressions']):.2f}",
                                  *(n[c] for c in columns), n['bound'], n['bound otherwise']))))


main()
