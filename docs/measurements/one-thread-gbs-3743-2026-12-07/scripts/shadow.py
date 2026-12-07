#!/usr/bin/env python3
# The headers' ceiling: for the units of a prelude list, a copy of every header they enter (the control) and a
# copy with nothing but its directive lines (what the headers cost if no declaration in them were read), and the
# lists that compile the same preludes against each. usage: shadow.py NAME LIST COMPILER COPY_ROOT SHADOW_ROOT
import os, re, subprocess, sys
name, lst, compiler, copy_root, shadow_root = sys.argv[1:6]
marker = re.compile(rb'^# \d+ "((?:\\.|[^"\\])*)"', re.M)

def directives_only(data):
    # comments to blanks (newlines kept), literals kept; then every line that is not a directive's becomes empty
    out = bytearray(data); i = 0; n = len(data)
    while i < n:
        c = data[i]
        if c == 0x2f and i + 1 < n and data[i + 1] == 0x2a:
            j = data.find(b'*/', i + 2); j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != 0x0a: out[k] = 0x20
            i = j
        elif c == 0x2f and i + 1 < n and data[i + 1] == 0x2f:
            j = data.find(b'\n', i); j = n if j < 0 else j
            while j < n and data[j - 1] == 0x5c: 
                j2 = data.find(b'\n', j + 1); j = n if j2 < 0 else j2
            for k in range(i, j):
                if out[k] != 0x0a: out[k] = 0x20
            i = j
        elif c == 0x22 or c == 0x27:
            j = i + 1
            while j < n and data[j] != c and data[j] != 0x0a:
                j += 2 if data[j] == 0x5c else 1
            i = j + 1
        else:
            i += 1
    lines = bytes(out).split(b'\n'); res = []; cont = False
    for l in lines:
        keep = cont or l.lstrip().startswith(b'#')
        cont = keep and l.rstrip().endswith(b'\\')
        res.append(l if keep else b'')
    return b'\n'.join(res)

entered = set(); units = []
for line in open(lst):
    f = line.rstrip('\n').split('\t'); cwd, args = f[0], f[1:]
    dep = '/dev/shm/opencode-gbs/shadow.d'
    r = subprocess.run([compiler] + list(args) + ['-MD', '-MF', dep], cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    src = [x for x in args if x.endswith('.c')][-1]
    if r.returncode != 0 or not os.path.exists(dep): print('no dependencies for', src); continue
    words = open(dep).read().replace('\\\n', ' ').split()
    os.remove(dep)
    for w in words[1:]:
        p = os.path.normpath(os.path.join(cwd, w))
        if os.path.isfile(p) and p != os.path.normpath(os.path.join(cwd, src)): entered.add(p)
    units.append((cwd, args))
kept = dropped = 0
for p in sorted(entered):
    data = open(p, 'rb').read()
    for root, text in ((copy_root, data), (shadow_root, directives_only(data))):
        q = root + p; os.makedirs(os.path.dirname(q), exist_ok=True); open(q, 'wb').write(text)
    kept += len(data); dropped += len(data) - len(directives_only(data).replace(b'\n', b'')) - data.count(b'\n')
print(name, 'headers', len(entered), 'bytes', kept)
system = ['/usr/lib/clang/23/include', '/usr/local/include', '/usr/include']
for arm, root in (('copy', copy_root), ('shadow', shadow_root)):
    out = []
    for cwd, args in units:
        a = []; k = 0; nostdinc = '-nostdinc' in args
        while k < len(args):
            x = args[k]
            if x in ('-I', '-isystem', '-idirafter') and k + 1 < len(args):
                a += [x, root + os.path.normpath(os.path.join(cwd, args[k + 1]))]; k += 2; continue
            if x.startswith('-I') and len(x) > 2: a.append('-I' + root + os.path.normpath(os.path.join(cwd, x[2:])))
            else: a.append(x)
            k += 1
        if not nostdinc:
            extra = ['-nostdinc']
            for s in system: extra += ['-isystem', root + s]
            a = extra + a
        out.append('\t'.join([cwd] + a) + '\n')
    open('lists/%s-%s.list' % (name, arm), 'w').write(''.join(out))
