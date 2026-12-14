#!/usr/bin/env python3
# function-diff.py BASE.o HEAD.o [--show]: the functions whose instructions differ between two objects (objdump -d), with
# branch targets, symbol addresses, relocation addends and int3 padding normalized away; --show prints each diff.
import subprocess, re, sys, difflib
def functions(path):
    out = subprocess.check_output(['objdump', '-d', '--no-show-raw-insn', '-r', path], text=True)
    result = {}
    current = None
    for line in out.splitlines():
        m = re.match(r'^[0-9a-f]+ <(.+)>:$', line)
        if m:
            current = m.group(1)
            result[current] = []
            continue
        if current and line.strip():
            text = line.split('\t', 1)[1] if '\t' in line else line
            text = re.sub(r'\b[0-9a-f]+ <[^>]*>', '<j>', text)
            text = re.sub(r'#.*', '', text)
            text = re.sub(r'(\.text|\.rodata[.\w]*|\.data[.\w]*|\.bss[.\w]*)[+-]0x[0-9a-f]+', r'\1+X', text)
            text = re.sub(r'^\s*[0-9a-f]+:\s*', '', text).strip()
            if text != 'int3' and not text.startswith('R_X86'):
                result[current].append(text)
    return result
a = functions(sys.argv[1])
b = functions(sys.argv[2])
changed = [k for k in a if a[k] != b.get(k)]
print(f'{sys.argv[1]} -> {sys.argv[2]}: {len(a)} functions, {len(changed)} changed, their instructions {sum(len(a[k]) for k in changed)} -> {sum(len(b.get(k, [])) for k in changed)}')
for k in changed:
    print(f'  {k}: {len(a[k])} -> {len(b.get(k, []))}')
    if '--show' in sys.argv:
        for line in list(difflib.unified_diff(a[k], b.get(k, []), lineterm='', n=0))[2:]:
            if not line.startswith('@@'):
                print('    ' + line)
