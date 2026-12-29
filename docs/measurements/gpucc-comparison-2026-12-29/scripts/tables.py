# tables.py DIR: writes DIR/results/compile-time.txt from split's rows, and prints the README's table.
import collections, statistics as st, sys, os
S = "/tmp/claude-0/s/222835166050/scratchpad/"; T = collections.defaultdict(list)
for f in ("time-fast.tsv", "time-slow.tsv", "time-ref1.tsv", "time-ref2.tsv"):
    for l in open(S + f): r, a, w, c, m, s = l.split("\t"); T[a.lstrip("*")].append((int(w) / 1000, int(c) / 1000, int(m) / 1024))
N = {"single": "gpucc's own test, 1 file", "zlib": "zlib 1.3.1, 15", "lua": "Lua 5.4.7, 33", "zstdu": "zstd 1.5.6, 31", "mbedtlsu": "mbedTLS 2.28.9, 96", "sqlite": "SQLite 3.47.2, 2", "ffmpegr": "FFmpeg 7.1, 1,891"}
G = {"single": (15.9, 150, 76.7), "zlib": (21.0, 159, 132), "lua": (29.5, 171, 250), "zstdu": (34.4, 198, 1610), "mbedtlsu": (48.7, 319, 368), "sqlite": (62.8, 212, 3839), "ffmpegr": (215, 426, 7490)}
with open(sys.argv[1] + "/results/compile-time.txt", "w") as f:
    f.write("# Ryzen 7 9700X, each file of runs one hold of its lock. ms; cc = buster-cc in one process (.1) or eight (.8), opt = buster-opt -O2, one process a file, on one core or eight\n# gcc 16.2.1 and clang 23.1.1 -O0: one process a file, 15 at a time. RSS: sum over the processes started by the harness (the job runner is the only one for opt, gcc and clang)\n")
    f.write(f"{'arm':24}{'median':>9}{'least':>9}{'most':>9}{'cpu':>10}{'rss MiB':>9}{'runs':>6}\n")
    for a in sorted(T, key=lambda a: (list(N).index(a.split(".")[0]), a)):
        w = [x[0] for x in T[a]]; f.write(f"{a:24}{st.median(w):9.2f}{min(w):9.2f}{max(w):9.2f}{st.median(x[1] for x in T[a]):10.1f}{st.median(x[2] for x in T[a]):9.0f}{len(w):6}\n")
m = lambda a: st.median(x[0] for x in T[a]) if a in T else None
s = lambda v: "" if v is None else (f"{v:.1f}" if v < 100 else f"{v:,.0f}")
print("| Files | buster -O0, one core | eight | buster -O2, one core | eight | gcc -O0, 15 threads | gpucc, daemon | gpucc, new process | gcc -O0 over buster, over gpucc |\n| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
for k in N:
    c1, c8, g = m(k + ".cc.1"), m(k + ".cc.8"), m(k + ".gcc-O0.j15"); b = min(c1, c8)
    print(f"| {N[k]} | {'**' if c1 < G[k][0] else ''}{s(c1)}{'**' if c1 < G[k][0] else ''} | {'' if k == 'single' else '**' + s(c8) + '**'} | {s(m(k + '.opt.1'))} | {'' if k == 'single' else s(m(k + '.opt.8'))} | {s(g)} | {s(G[k][0])} | {s(G[k][1])} | {'' if g is None else f'{g / b:.0f}'}, {G[k][2] / G[k][0]:.0f} |")
