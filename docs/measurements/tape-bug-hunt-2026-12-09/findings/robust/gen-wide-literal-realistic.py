import sys, subprocess, os, random
B='/home/user/buster/build/tapehunt/compiler-release'
def run(src):
    open('t.c', 'w').write(src)
    return subprocess.run([B, '-c', 't.c', '-o', 't.o'], capture_output=True).returncode
r = random.Random(int(sys.argv[1]))
for funcs, files in ((8, 300), (20, 300), (60, 300), (1500, 60)):
    hits = 0
    for it in range(files):
        s = ['typedef int wchar_t;\nunsigned long wcslen(const wchar_t *);\n']
        for i in range(funcs):
            name = 'handler_' + 'x' * r.randrange(0, 12) + str(i)
            s.append('static unsigned long %s(int code)\n{\n    const wchar_t *message = code > %d ? L"value %d is too large" : L"ok";\n    return wcslen(message) + %d;\n}\n\n' % (name, r.randrange(1000), i, i))
        s.append('unsigned long total(int c) { return (unsigned long)c; }\n')
        src = ''.join(s)
        rc = run(src)
        if rc < 0:
            hits += 1
            if hits == 1: open('real-%d.c' % funcs, 'w').write(src)
    print(funcs, 'functions:', hits, 'of', files, 'files crash', flush=True)
