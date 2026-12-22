#!/usr/bin/env python3
# Links each case with both builds and compares exit codes, messages and output bytes. An output is read only after a
# link that succeeded, so nothing has to be deleted between links.
import concurrent.futures as cf, hashlib, itertools, os, subprocess, sys
S = "/tmp/claude-0/s/373848037899/scratchpad"
W = S + "/eq10"
os.makedirs(W, exist_ok=True)
G, U = "/usr/lib/gcc/x86_64-linux-gnu/13", "/usr/lib/x86_64-linux-gnu"
def sh(c, d): subprocess.run(c, shell=True, check=True, cwd=d, stderr=subprocess.DEVNULL)
def link(build, args, d, out):
    p = subprocess.run([f"{S}/{build}-ld"] + args + ["-o", out], cwd=d, capture_output=True, text=True)
    h = hashlib.sha256(open(os.path.join(d, out), "rb").read()).hexdigest() if p.returncode == 0 else ""
    return p.returncode, p.stdout + p.stderr, h
def case(job):
    n, name, args, d = job
    a, b = (link(x, args, d, f"o{os.getpid()}_{n % 8}") for x in ("m10", "n10"))
    return name, a == b, a[0] == 0, " ".join(args)[:160]
jobs = []
I = ["-dynamic-linker", "/lib64/ld-linux-x86-64.so.2"]
for k, cc in enumerate(["gcc -O1 -fPIC", "clang -O0 -g -fPIC", "gcc -O1 -fPIC -mtls-dialect=gnu2", "clang -O2 -fPIC -mtls-dialect=gnu2", "gcc -O2 -fno-pic -fno-pie"]):
    d = f"{W}/tls{k}"; os.makedirs(d, exist_ok=True)
    for x in "abc": sh(f"{cc} -w -c {S}/id2/{x}.c -o {x}.o", d)
    sh(f"cp {S}/id3/g.o .", d)
    for l, e, far, o in itertools.product(("1", "4"), ("", "--gc-sections", "--emit-relocs", "-s", "-E", "--merge-strings --dedup-unwind"), ("0x7000000000", "1"), ("a.o b.o", "a.o c.o", "a.o b.o g.o", "c.o a.o b.o")):
        if l == "4" and e == "--emit-relocs": continue
        c = ["--lanes", l] + e.split() + [f"--defsym=far1={far}", "--defsym=near1=2"]; o = o.split(); L = ["-L" + G, "-L" + U]
        st = ["--start-group", "-lgcc", "-lgcc_eh", "-lc", "--end-group"]
        jobs += [("tls", ["-pie"] + I + c + [U + "/Scrt1.o", U + "/crti.o", G + "/crtbeginS.o"] + L + o + ["-lgcc", "-lc", G + "/crtendS.o", U + "/crtn.o"], d),
                 ("tls", ["-static"] + c + [U + "/crt1.o", U + "/crti.o", G + "/crtbeginT.o"] + L + o + st + [G + "/crtend.o", U + "/crtn.o"], d),
                 ("tls", ["-shared"] + c + o, d), ("tls", ["-r", "--lanes", l] + o, d)]
d = W + "/ver"; os.makedirs(d, exist_ok=True)
src = {"d": 'int foo_v1(void){return 1;} int foo_v2(void){return 2;} __asm__(".symver foo_v1,foo@V1"); __asm__(".symver foo_v2,foo@@V2"); int bar_i(void){return 5;} __asm__(".symver bar_i,bar@V1");',
       "e": 'int foo_w(void){return 4;} __asm__(".symver foo_w,foo@V1");', "plain": "int foo(void){return 7;}",
       "u": "__attribute__((weak)) int foo(void); int bar(void); int u(void){return foo()+bar();}", "s": "int foo(void); int s(void){return foo();}",
       "w": "__attribute__((weak)) int foo(void){return 3;} __thread int bar;", "t": "extern __thread int bar; int t(void){return bar;}"}
for x, c in src.items():
    open(f"{d}/{x}.c", "w").write(c + "\n"); sh(f"gcc -fPIC -O1 -c {x}.c -o {x}.o", d)
open(d + "/v.map", "w").write("V1 { global: foo; bar; }; V2 { global: foo; } V1;\n")
for m in ("-shared --version-script=v.map", "-shared", "-r", "-static -e u", "-shared -z muldefs", "-shared -Bsymbolic", "-shared --gc-sections"):
    for r in (1, 2, 3):
        for o in itertools.permutations(src, r):
            for l in ("1", "4"): jobs.append(("versioned", ["--lanes", l] + m.split() + [x + ".o" for x in o], d))
jobs = [(n,) + j for n, j in enumerate(jobs)]
tot = {}
with cf.ProcessPoolExecutor(4) as ex:
    for name, same, ok, a in ex.map(case, jobs, chunksize=16):
        t = tot.setdefault(name, [0, 0, 0]); t[0] += 1; t[1] += ok; t[2] += not same
        if not same: print("DIFF", a)
for k, v in tot.items(): print(k, "links %d, linked %d, different %d" % tuple(v))
