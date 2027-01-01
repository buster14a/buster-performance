#!/usr/bin/env python3
"""groups.py IN.i NAMES OUTDIR [COUNT]: cuts the functions of NAMES into COUNT (12) groups of about equal tokens, by the share of their body's
tokens that the replay of 21 December left out. Writes OUTDIR/gNN.txt (names) and OUTDIR/groups.tsv (group, functions, simple, other)."""
import re, sys
sys.dont_write_bytecode = True
from copies import definitions

TOKEN = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_]\w*|\.?\d(?:[eEpP][+-]|[\w.])*|\.\.\.|->|\+\+|--|<<=|>>=|<<|>>|[-+*/%&|^<>=!]=|&&|\|\||\S')
TYPES = set('void char short int long float double signed unsigned _Bool _Complex struct union enum const volatile static extern register auto '
            'typedef inline restrict _Alignas _Atomic _Thread_local __thread __typeof__ typeof __extension__ __int128 __signed__ __const '
            '__volatile__ __inline __inline__ __restrict __attribute__ _Static_assert'.split())
OPEN, CLOSE = set('([{'), set(')]}')


def split(tokens, typedefs):
    """tokens of simple statements, and all others, of a body without its outer braces"""
    simple = other = i = 0
    n = len(tokens)

    def through(i, ends):  # behind the first of ends outside of brackets
        depth = 0
        while i < n:
            t = tokens[i]
            i += 1
            if t in OPEN:
                depth += 1
            elif t in CLOSE:
                depth -= 1
            if depth == 0 and t in ends:
                break
        return i

    while i < n:
        t = tokens[i]
        behind = tokens[i + 1] if i + 1 < n else ''
        if t in ('if', 'while'):
            j = through(i + 1, {')'})
            simple += j - i
        elif t in ('for', 'switch'):
            j = through(i + 1, {')'})
            other += j - i
        elif t in ('{', '}', 'else', 'do', ';'):
            j = i + 1
            other += 1
        elif t in ('case', 'default'):
            j = through(i, {':'})
            other += j - i
        elif behind == ':' and re.match(r'[A-Za-z_]', t):
            j = i + 2
            other += 2
        elif t in TYPES or t in ('goto', 'break', 'continue', 'asm', '__asm__') or \
                (t in typedefs and (behind == '*' or re.match(r'[A-Za-z_]', behind))):
            j = through(i, {';'})
            other += j - i
        else:
            j = through(i, {';'})
            simple += j - i
        i = j
    return simple, other


def main():
    src = open(sys.argv[1]).read()
    names = set(open(sys.argv[2]).read().split())
    count = int(sys.argv[4]) if len(sys.argv) > 4 else 12
    typedefs = set(re.findall(r'(\w+)\s*(?:\[[^]]*\])?\s*;', '\n'.join(re.findall(r'\btypedef\b[^;{]*(?:\{[^{}]*\}[^;{]*)?;', src))))
    typedefs |= set(re.findall(r'\btypedef\b[^;{}]*\(\s*\*\s*(\w+)\s*\)', src))
    rows = []
    for start, name, ns, ne, body, end in definitions(src):
        if name in names and not re.search(r'always_inline|\bconstructor\b|\balias\b', src[start:body]):
            simple, other = split(TOKEN.findall(src[body + 1:end - 1]), typedefs)
            rows.append((other / max(1, simple + other), name, simple, other))
    # A function with more tokens than a group stands apart, as "big": it is too long for the predictor to keep, and would be a group alone.
    most = sum(r[2] + r[3] for r in rows) // count
    big = [r for r in rows if r[2] + r[3] > most]
    rows = sorted(r for r in rows if r[2] + r[3] <= most)
    total = sum(r[2] + r[3] for r in rows)
    groups, passed = [[] for _ in range(count)], 0
    for r in rows:
        groups[min(count - 1, passed * count // max(1, total))].append(r)
        passed += r[2] + r[3]
    with open(sys.argv[3] + '/groups.tsv', 'w') as table:
        for name, members in [('g%02d' % g, m) for g, m in enumerate(groups)] + [('big', big)] * bool(big):
            open('%s/%s.txt' % (sys.argv[3], name), 'w').write(''.join(r[1] + '\n' for r in members))
            print(name, len(members), sum(r[2] for r in members), sum(r[3] for r in members), sep='\t', file=table)
    rows += big
    total = sum(r[2] + r[3] for r in rows)
    print(len(rows), 'functions,', len(big), 'of them big,', total, 'body tokens,', '%.1f%%' % (100 * sum(r[3] for r in rows) / max(1, total)), 'of them left out in December', file=sys.stderr)


if __name__ == '__main__':
    main()
