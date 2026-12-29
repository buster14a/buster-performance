# rtbench.py ROUNDS OUT: least user time of gpucc's run-time workloads, arms interleaved. Output is compared with gcc -O2's.
import os, random, resource, subprocess, sys, statistics as st
B = "/tmp/claude-0/s/222835166050/scratchpad/rt/"; random.seed(1)
FIB = "local function fib(n) if n<2 then return n end return fib(n-1)+fib(n-2) end print(fib(32))"
W = {"zlib": [], "lua": ["-e", FIB], "zstd": [], "mbedtls": [], "sqlite": [":memory:"]}
arms = [a for a in ("gcc-O0", "gcc-O2", "buster-O0", "buster-O2")]
T, ref = {}, {}
for r in range(int(sys.argv[1]) + 1):
    for w in W:
        order = [a for a in arms if os.path.exists(f"{B}bin/{w}.{a}")]; random.shuffle(order)
        for a in order:
            i = open(B + "q.sql") if w == "sqlite" else subprocess.DEVNULL
            u0 = resource.getrusage(resource.RUSAGE_CHILDREN).ru_utime
            p = subprocess.run(["taskset", "-c", "2", f"{B}bin/{w}.{a}"] + W[w], stdin=i, capture_output=True)
            u = resource.getrusage(resource.RUSAGE_CHILDREN).ru_utime - u0
            assert p.returncode == 0 and ref.setdefault(w, p.stdout) == p.stdout, (w, a)
            if r: T.setdefault((w, a), []).append(u)
with open(sys.argv[2], "w") as f:
    for w in W:
        for a in arms:
            if (w, a) in T:
                b = min(T[w, "gcc-O0"]); m = min(T[w, a]); s = f"{w}\t{a}\t{m*1000:.1f} ms\tover gcc -O0 {m/b:.2f}\tover gcc -O2 {m/min(T[w,"gcc-O2"]):.2f}"; print(s); f.write(s + "\n")
