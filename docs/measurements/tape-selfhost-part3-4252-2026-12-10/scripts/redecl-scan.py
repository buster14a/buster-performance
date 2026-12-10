#!/usr/bin/env python3
# scan.py FLAGS.argv SOURCES.argv OUT: each unit's clang -E text, and in it each file-scope declaration of a function
# with an attribute (__attribute__, [[...]]) after that function's definition in the unit (#4252: the kinds record).
import sys, re, subprocess, os
flags_path, sources_path, out = sys.argv[1:4]
flags = [f for f in open(flags_path, 'rb').read().decode().split('\0') if f and f not in ('-O3', '-Wall', '-Werror')]
sources = [s for s in open(sources_path, 'rb').read().decode().split('\0') if s]
os.makedirs(out, exist_ok=True)
token = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_][A-Za-z_0-9]*|\d[\w.]*|\[\[|\]\]|\S')
skip = {'__attribute__', '__attribute', '__typeof__', '__typeof', 'typeof', '__asm__', '__asm', 'asm', 'sizeof', '_Alignas', 'alignas', '__declspec', '_Static_assert', 'static_assert', '__extension__'}
def strip_attrs(tokens):
    out = []; i = 0
    while i < len(tokens):
        t = tokens[i]
        if t in ('__attribute__', '__attribute', '__asm__', '__asm', 'asm', '__declspec', '_Alignas', 'alignas') and i + 1 < len(tokens) and tokens[i + 1] == '(':
            d = 0; i += 1
            while i < len(tokens):
                d += tokens[i] == '('; d -= tokens[i] == ')'; i += 1
                if d == 0: break
            continue
        if t == '[[':
            while i < len(tokens) and tokens[i] != ']]': i += 1
            i += 1; continue
        out.append(t); i += 1
    return out
def function_name(tokens):
    t = strip_attrs(tokens)
    if '=' in t or (t and t[0] in ('typedef', '_Static_assert', 'static_assert')): return None
    for i in range(len(t) - 1):
        if re.match(r'[A-Za-z_]', t[i]) and t[i] not in skip and t[i + 1] == '(':
            # (the declarator's name: an identifier just before a '(' at paren depth 0)
            if t[:i].count('(') == t[:i].count(')'): return t[i]
    return None
total = 0
for source in sources:
    text = subprocess.run(['clang'] + flags + ['-E', source], capture_output=True, text=True).stdout
    lines = [l for l in text.split('\n') if not l.startswith('#')]
    tokens = token.findall('\n'.join(lines))
    defined = set(); hits = []; depth = 0; head = []
    for t in tokens:
        if depth == 0:
            if t == '{':
                name = function_name(head) if head and head[-1] == ')' or (head and ')' in head and head[-1] not in ('=',)) else None
                if name is not None and head[-1] == ')' or (name is not None and ')' in head):
                    defined.add(name)
                depth = 1; head = []
                continue
            if t == ';':
                name = function_name(head)
                attributed = any(x in ('__attribute__', '__attribute', '[[') for x in head)
                if name in defined and attributed:
                    hits.append(' '.join(head))
                head = []
                continue
            head.append(t)
        else:
            depth += t == '{'; depth -= t == '}'
            if depth == 0:
                head = []
    total += len(hits)
    with open(os.path.join(out, os.path.basename(source) + '.hits'), 'w') as f:
        for h in hits: f.write(h[:400] + '\n')
    print(f'{os.path.basename(source)}\t{len(defined)} definitions\t{len(hits)} attributed declarations after one')
print('total', total)
