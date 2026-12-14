#!/usr/bin/env python3
# For each line of a runset list: the unit's preprocessed tokens (a regular expression's count), its main file's
# bytes and the bytes of the distinct files it reads (from -E's line markers). usage: tokens.py LIST COMPILER
import os, re, subprocess, sys
tok = re.compile(rb'''[A-Za-z_$][A-Za-z_0-9$]*|\.?[0-9](?:[eEpP][+-]|[A-Za-z_0-9.])*|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'|<<=|>>=|\.\.\.|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|##|[^\s]''')
marker = re.compile(rb'^# \d+ "((?:\\.|[^"\\])*)"', re.M)
tokens = main = distinct = units = failed = 0
for line in open(sys.argv[1]):
    f = line.rstrip('\n').split('\t')
    cwd, args = f[0], f[1:]
    o = args.index('-o'); del args[o:o + 2]
    args[args.index('-c')] = '-E'
    src = [a for a in args if a.endswith('.c')][-1]
    r = subprocess.run([sys.argv[2]] + args, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    if r.returncode != 0: failed += 1; continue
    text = r.stdout
    files = set(m.group(1) for m in marker.finditer(text))
    body = re.sub(rb'^#.*$', b'', text, flags=re.M)
    tokens += len(tok.findall(body)); units += 1
    main += os.path.getsize(os.path.join(cwd, src))
    for name in files:
        p = os.path.join(cwd, name.decode())
        if os.path.isfile(p): distinct += os.path.getsize(p)
print('%s units=%d failed=%d tokens=%d main-bytes=%d distinct-bytes=%d' % (os.path.basename(sys.argv[1]), units, failed, tokens, main, distinct))
