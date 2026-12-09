import sys, subprocess, os
B='/home/user/buster/build/tapehunt/compiler-release'
lits = {'u8s': ('const char *p = u8"abc";', 'p[1]'), 'Lc': ('int p = L\'x\';', 'p'), 'Ls': ('const int *p = (const int*)L"abc";', 'p[1]'), 'Us': ('const unsigned *p = U"abc";', 'p[1]'), 'us': ('const unsigned short *p = u"abc";', 'p[1]'), 'Uc': ('unsigned p = U\'x\';', 'p'), 'cat': ('const char *p = "a" u8"bc";', 'p[1]')}
res = {}
for name, (decl, use) in lits.items():
    for n in range(0, 300):
        src = 'int printf(const char*, ...);\nint main(void) {' + ';' * n + decl + ' printf("%d\\n", (int)' + use + '); return 0; }\n'
        open('t.c', 'w').write(src)
        t = subprocess.run([B, '-c', 't.c', '-o', 't.o'], capture_output=True)
        nt = subprocess.run([B, '-c', '--no-tape', 't.c', '-o', 'n.o'], capture_output=True)
        v = 'same'
        if t.returncode != nt.returncode or t.stderr != nt.stderr:
            v = 'DIFF t=%d n=%d %r' % (t.returncode, nt.returncode, t.stderr[:100])
            open('hit-%s-%d.c' % (name, n), 'w').write(src)
        elif t.returncode == 0:
            subprocess.run(['cc', 't.o', '-o', 't.exe'], capture_output=True); subprocess.run(['cc', 'n.o', '-o', 'n.exe'], capture_output=True)
            a = subprocess.run(['./t.exe'], capture_output=True).stdout; b = subprocess.run(['./n.exe'], capture_output=True).stdout
            if a != b:
                v = 'RUNDIFF %r %r' % (a, b); open('hit-%s-%d.c' % (name, n), 'w').write(src)
        if v != 'same': print(name, n, v, flush=True)
        res[v.split()[0]] = res.get(v.split()[0], 0) + 1
print(res)
