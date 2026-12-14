#!/usr/bin/env python3
# Token counts of the function bodies of a preprocessed C file: a crude tokenizer (names, numbers, literals,
# punctuators), bodies as the braces at depth 0 that follow a ')'.
import re, sys
text = open(sys.argv[1], errors='replace').read()
text = re.sub(r'^#.*$', '', text, flags=re.M)
tok = re.compile(r'[A-Za-z_]\w*|\.?\d(?:[\w.]|[eEpP][+-])*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\.\.\.|[^\s\w]')
tokens = tok.findall(text)
depth = 0; start = None; sizes = []; addr = []; prev = ''
names = 0; taken = 0
for i, t in enumerate(tokens):
    if t == '{':
        if depth == 0 and prev == ')': start = i
        depth += 1
    elif t == '}':
        depth -= 1
        if depth == 0 and start is not None:
            sizes.append(i - start + 1); start = None
    prev = t
total = len(tokens); body = sum(sizes)
sizes.sort()
print('tokens', total, 'function bodies', len(sizes), 'tokens in bodies', body)
for limit in (1024, 4096, 8192, 16384, 32768):
    big = [s for s in sizes if s > limit]
    print(f'bodies over {limit:6d} tokens: {len(big):4d}, holding {sum(big):7d} tokens ({100.0*sum(big)/body:.1f}% of the bodies\')')
print('largest', sizes[-5:])
