# Reduces found.txt's bad objects to the fewest splices, then the shortest text, whose output still depends on them.
# usage: reduce.py CC DIR FOUND LIMIT PART PARTS
import ast, os, re, subprocess, sys
sys.argv, a = sys.argv[:1], sys.argv[1:]
cc, d, found, limit, part, parts = a[0], a[1], a[2], int(a[3]), int(a[4]), int(a[5])
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'fuzz.py')).read()
ns = {}; exec(re.search(r'def objects.*?(?=^HEAD)', src, re.S | re.M)[0], globals()); exec(re.search(r'^HEAD.*$', src, re.M)[0], globals())
os.makedirs(d, exist_ok=True); os.chdir(d)
J = lambda t: t.replace('\\\r\n','').replace('\\\n','')
def out(compiler, lines, nl): return build(compiler, nl.join(HEAD)+nl+nl.join(lines)+nl, f'r{part}')[0]
def bad(lines, nl):
    w = out(cc, lines, nl); j = out(cc, [J(x) for x in lines], nl)
    if w == j or j is None: return False
    return out('clang', lines, nl) == out('clang', [J(x) for x in lines], nl) != None
seen = {}
items = [l for l in open(found) if l.startswith('bad')][:limit][part::parts]
for l in items:
    lines = ast.literal_eval(l[l.index('['):]); nl = '\r\n' if '\r\n' in ''.join(lines) else '\n'
    lines = [x.replace('\r\n','\n') for x in lines]
    if nl == '\r\n' and bad(lines, '\n'): nl = '\n'
    if nl == '\r\n': lines = [x.replace('\n','\r\n') for x in lines]
    toks = [re.findall(r'\\\r?\n|[^\\]|\\', x) for x in lines]
    size = max(len(t) for t in toks)//2
    if not bad(lines, nl): print('not reproduced alone', lines); continue
    while size:
        for li in range(len(toks)):
            i = 0
            while i < len(toks[li]):
                t = [list(x) for x in toks]; del t[li][i:i+size]
                if bad([''.join(x) for x in t], nl): toks = t
                else: i += size
        size //= 2
    print(('CRLF ' if nl != '\n' else 'LF   ')+repr([''.join(x) for x in toks]), flush=True)
