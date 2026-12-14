import os, subprocess, sys
sys.path.insert(0, '.')
from cases import headers, cases
clang = os.path.expanduser('~/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang')
root = '/tmp/opencode/w/rep/root'
os.makedirs(root, exist_ok=True)
for p, t in headers.items():
    os.makedirs(os.path.dirname(os.path.join(root, p)), exist_ok=True)
    open(os.path.join(root, p), 'w', encoding='latin-1').write(t)
def cstr(s):
    out = []
    for line in s.split('\n'):
        out.append(line)
    res = ''
    b = s.encode('latin-1') if isinstance(s, str) else s
    parts = b.split(b'\n')
    lines = []
    for i, part in enumerate(parts):
        last = i == len(parts) - 1
        if last and part == b'': break
        t = ''
        for c in part:
            ch = chr(c)
            if ch == '\\': t += '\\\\'
            elif ch == '"': t += '\\"'
            elif ch == '\t': t += '\\t'
            elif c < 32 or c >= 127: t += '\\x%02x" "' % c
            else: t += ch
        lines.append('"' + t + ('\\n"' if not last else '"'))
    return lines or ['""']
out = []
for name, text, leaves in cases:
    open(os.path.join(root, 'unit.c'), 'w', encoding='latin-1').write(text)
    r = subprocess.run([clang, '-c', '-I' + root + '/inc', '-isystem', root + '/sys', root + '/unit.c', '-o', '/dev/null'], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    assert r.returncode == 0, (name, r.stderr)
    said = r.stderr.decode('latin-1').replace(root, '$R')
    out.append((name, text, said, leaves))
with open('cases.inc', 'w') as f:
    for name, text, said, leaves in out:
        f.write('    {\n        .name = "%s",\n' % name)
        if text.startswith('\n' * 9999):
            f.write('        .blank_lines = 9999,\n'); text = text[9999:]
        f.write('        .source =\n')
        for l in cstr(text): f.write('            %s\n' % l)
        f.write('        ,\n')
        if leaves is None:
            f.write('        .said =\n')
            for l in cstr(said): f.write('            %s\n' % l)
            f.write('        ,\n')
        else:
            f.write('        .leaves = "%s",\n' % leaves.replace('\\', '\\\\').replace('"', '\\"'))
        f.write('    },\n')
print(len(out)); print(open('cases.inc').read()[:1500])
