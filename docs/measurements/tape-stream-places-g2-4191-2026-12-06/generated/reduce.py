#!/usr/bin/env python3
# reduce.py IN.c OUT.c: shrink a unit while test-tape-stream keeps failing the same way (and clang accepts it).
import sys, subprocess, re, os, tempfile
C = '/home/user/buster/build/compiler'
def verdict(text):
    for line in text.split('\n'):
        m = re.search(r': fn: (the tape\'s stream differs|tier0_validate refuses the tape\'s stream at entry \d+: (.*))', line)
        if m: return 'differs' if m.group(2) is None else m.group(2)
    return None
tmp = tempfile.mkdtemp()
def run(src):
    p = os.path.join(tmp, 'u.c'); open(p, 'w').write(src)
    if subprocess.run(['clang', '-fsyntax-only', '-w', p], capture_output=True).returncode != 0: return None
    r = subprocess.run([C, 'test-tape-stream', '-w', p], capture_output=True, text=True)
    return verdict(r.stdout + r.stderr)
src = open(sys.argv[1]).read()
want = run(src)
assert want, 'not failing'
head, body = src.split('{\n', 1) if '\n{\n' in src else (None, None)
def pairs(s, o, c):
    st, out = [], []
    for i, ch in enumerate(s):
        if ch == o: st.append(i)
        elif ch == c and st: out.append((st.pop(), i))
    return out
def candidates(s):
    i0 = s.index('\n{\n')
    for a, b in sorted(pairs(s, '{', '}'), key=lambda p: p[0] - p[1]):
        if a <= i0 + 1: continue
        yield s[:a] + '{ }' + s[b + 1:]
        yield s[:a] + s[a + 1:b] + s[b + 1:]
    # statements: text between ; { } at the same nesting
    for m in re.finditer(r'(?<=[;{}])\s*[^;{}]*;', s[i0 + 3:]):
        a, b = m.start() + i0 + 3, m.end() + i0 + 3
        if 'return' in m.group(0) and s.count('return') == 1: continue
        yield s[:a] + s[b:]
    for a, b in sorted(pairs(s, '(', ')'), key=lambda p: p[0] - p[1]):
        if a <= i0: continue
        inner = s[a + 1:b]
        for rep in ['a', '1', '0']:
            if inner != rep: yield s[:a] + rep + s[b + 1:]
        yield s[:a] + inner + s[b + 1:]
        for part in re.split(r'\s(?:&&|\|\||[-+*&|^<>]|==|!=|<=|>=)\s', inner):
            if part != inner and part.count('(') == part.count(')'): yield s[:a] + '(' + part + ')' + s[b + 1:]
    for m in re.finditer(r'\b(if|while)\b', s[i0:]):
        pass
    for line in s[:i0].split('\n'):
        if line.startswith(('int g', 'int arr', 'struct S gs', 'struct S sarr', 'extern')):
            yield s.replace(line + '\n', '', 1)
progress = True
while progress:
    progress = False
    for cand in candidates(src):
        if len(cand) < len(src) and run(cand) == want:
            src = cand; progress = True; break
open(sys.argv[2], 'w').write(src)
print(want)
print(src)
