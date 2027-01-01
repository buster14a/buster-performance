#!/usr/bin/env python3
"""copies.py IN.i OUT.c K J [GROUP [NAMES]]: preprocessed C with K copies of each function definition behind it (GROUP > 1: behind each run of
GROUP definitions), named NAME__rN. The first J are external, so the compiler lowers them. The others are `static inline` and never used: it
reads and keeps them and lowers none. So all J of one K have the same text but for that word, and differ in the work of lowering alone.
NAMES is a file of function names, one a line: only their copies are lowered, and a definition that it lacks is copied as kept text.
With EMPTY=1 in the environment every copy's body is {}."""
import os, re, sys

sys.dont_write_bytecode = True

TOKEN = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_]\w*|[{}();=]|\n#[^\n]*')
NO_NAME = {'__attribute__', '__attribute', '__declspec', '__asm__', 'asm', '__typeof__', 'typeof', '_Alignas', '_Static_assert'}
WORDS = re.compile(r'\b(static|extern|inline|__inline|__inline__|__forceinline)\b')


def definitions(src):
    """(start, name, name's start, name's end, start of the body, end) of each function definition at file scope"""
    depth = par = start = body = 0
    name = last = None
    assigned = inner = function = False
    for m in TOKEN.finditer(src):
        t = m.group(0)
        if t[0] == '\n':
            if depth == 0 and par == 0 and name is None:
                start = m.end()
        elif t[0] in '"\'':
            pass
        elif t == '{':
            if depth == 0 and par == 0:
                function = name is not None and not assigned
                body = m.start()
            depth += 1
        elif t == '}':
            depth -= 1
            if depth == 0 and par == 0 and function:
                yield start, name[0], name[1], name[2], body, m.end()
                start = m.end()
                name = last = None
                assigned = False
        elif depth == 0:
            if t == '(':
                starred = re.match(r'\s*\*', src[m.end():m.end() + 8]) is not None  # a function that returns a pointer to a function
                if name is None and not starred and last and (par == 0 or inner) and last[0] not in NO_NAME:
                    name = last
                if par == 0:
                    inner = starred
                par += 1
            elif t == ')':
                par -= 1
            elif t == ';' and par == 0:
                start = m.end()
                name = last = None
                assigned = False
            elif t == '=' and par == 0:
                assigned = True
            elif (par == 0 or inner) and name is None and re.match(r'\w', t):
                last = (t, m.start(), m.end())


def scan(src):
    """every definition, and whether it may be copied"""
    return [(d, re.search(r'always_inline|\bconstructor\b|\balias\b', src[d[0]:d[4]]) is None) for d in definitions(src)]


def make(src, scanned, path, copies, lowered, group=1, names=None, empty=False, only=None):
    out, waiting, at = [], [], 0

    def write_copies():
        for r in range(1, copies + 1):
            for start, name, ns, ne, body, end in waiting:
                head = ' '.join(WORDS.sub('', src[start:ns]).split())
                word = '              ' if r <= lowered and (names is None or name in names) else 'static inline '
                out.append('\n%s%s %s__r%d%s\n' % (word, head, name, r, src[ne:body] + '{}' if empty else src[ne:end]))
        waiting.clear()

    for d, may in scanned:
        out.append(src[at:d[5]])
        at = d[5]
        if may and (only is None or d[1] in only):
            waiting.append(d)
        if len(waiting) >= group:
            write_copies()
    write_copies()
    out.append(src[at:])
    with open(path, 'w') as f:
        f.write(''.join(out))


def main():
    src = open(sys.argv[1]).read()
    scanned = scan(src)
    make(src, scanned, sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), int(sys.argv[5]) if len(sys.argv) > 5 else 1,
         set(open(sys.argv[6]).read().split()) if len(sys.argv) > 6 else None, os.environ.get('EMPTY') == '1')
    print(len(scanned), 'definitions,', sum(not may for d, may in scanned), 'not copied', file=sys.stderr)


if __name__ == '__main__':
    main()
