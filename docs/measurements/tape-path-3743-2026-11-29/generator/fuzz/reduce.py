# reduce.py FILE.c [GEN]: lines and brace-balanced blocks removed from a program while it stays interesting: clang
# compiles it, it runs without undefined behaviour (the sanitizer's word), and the generator's program prints
# something else than clang's. Writes FILE.min.c.
import subprocess, sys, os
src = sys.argv[1]; gen = sys.argv[2] if len(sys.argv) > 2 else '../gen-release'
work = src + '.reduce'; os.makedirs(work, exist_ok=True)
def run(cmd, **kw): return subprocess.run(cmd, capture_output=True, timeout=20, **kw)
def interesting(lines):
    c = os.path.join(work, 't.c'); open(c, 'w').write('\n'.join(lines) + '\n')
    try:
        if run(['clang', '-O0', '-fwrapv', '-Werror=implicit-function-declaration', '-Werror=uninitialized', '-Werror=return-type', '-w', '-fsanitize=undefined,float-cast-overflow', '-fno-sanitize-recover=all', c, '-o', work + '/ub', '-lm']).returncode != 0: return False
        if run([work + '/ub']).returncode != 0: return False
        if run(['clang', '-O0', '-fwrapv', '-w', c, '-o', work + '/ref', '-lm']).returncode != 0: return False
        ref = run([work + '/ref'])
        if ref.returncode != 0: return False
        if run(['clang', '-E', '-P', '-w', c, '-o', work + '/t.i']).returncode != 0: return False
        if run([gen, work + '/t.i', '-o', work + '/t.o', '--quiet']).returncode != 0: return False
        if run(['clang', work + '/t.o', '-o', work + '/exe', '-lm']).returncode != 0: return False
        out = run([work + '/exe'])
        return out.returncode != 0 or out.stdout.replace(b'-nan', b'nan') != ref.stdout.replace(b'-nan', b'nan')
    except subprocess.TimeoutExpired:
        return False
lines = open(src).read().split('\n')
assert interesting(lines), 'not interesting to begin with'
changed = True
while changed:
    changed = False
    i = 0
    while i < len(lines):
        # A block: a header line followed by '{' ... '}' (and an else block), or a single line.
        candidates = []
        if i + 1 < len(lines) and lines[i + 1].strip() == '{':
            depth = 0; j = i + 1
            while j < len(lines):
                depth += lines[j].count('{') - lines[j].count('}')
                if depth == 0: break
                j += 1
            if j + 1 < len(lines) and lines[j + 1].strip() == 'else':
                k = j + 2; depth = 0
                while k < len(lines):
                    depth += lines[k].count('{') - lines[k].count('}')
                    if depth == 0: break
                    k += 1
                if not any('return' in l for l in lines[i:k + 1]): candidates.append(lines[:i] + lines[k + 1:])
            if lines[i].startswith('static ') or not any('return' in l for l in lines[i:j + 1]): candidates.append(lines[:i] + lines[j + 1:])
            candidates.append(lines[:i] + lines[i + 2:j] + lines[j + 1:])   # the block's body without its header
        if 'return' not in lines[i]:   # a function that ends without one returns an undefined value
            candidates.append(lines[:i] + lines[i + 1:])
        for c in candidates:
            if interesting(c):
                lines = c; changed = True; break
        else:
            i += 1
# Then parenthesized groups replaced by 1 or 0, and calls by 1, the largest first.
def groups(line):
    stack = []; found = []
    for at, ch in enumerate(line):
        if ch == '(': stack.append(at)
        elif ch == ')' and stack:
            start = stack.pop()
            before = line[:start].rstrip()
            is_call = before[-1:].isalnum() or before[-1:] == '_'
            if is_call:
                name_start = len(before)
                while name_start > 0 and (before[name_start - 1].isalnum() or before[name_start - 1] == '_'): name_start -= 1
                if before[name_start:] not in ('if', 'for', 'switch', 'while', 'printf', 'return') and not line.startswith('static '): found.append((name_start, at + 1))
            else: found.append((start, at + 1))
    return sorted(found, key=lambda g: g[0] - g[1])
changed = True
while changed:
    changed = False
    for i in range(len(lines)):
        again = True
        while again:
            again = False
            for start, end in groups(lines[i]):
                if end - start <= 3: continue
                for value in ('1', '0'):
                    c = lines[:i] + [lines[i][:start] + value + lines[i][end:]] + lines[i + 1:]
                    if interesting(c):
                        lines = c; changed = True; again = True; break
                if again: break
open(src.replace('.c', '.min.c'), 'w').write('\n'.join(lines) + '\n')
print('reduced to', len(lines), 'lines')
