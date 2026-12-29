# plan.py R: writes the manifests and the arm files for split. Units go to processes by source size + 40 KiB, largest first.
import os, subprocess, sys, shutil
R = sys.argv[1]; T = "/dev/shm/gpucc-study"; M = R + "/man"; os.makedirs(M, exist_ok=True)
def proj(n):
    o = subprocess.run(["bash", "-c", f'R={R}; . {R}/proj.sh; proj {n}; echo "$D"; echo "$FLAGS"; echo $FILES'], capture_output=True, text=True, check=True).stdout.split("\n")
    return o[0], o[1], o[2].split()
def man(path, src, out):
    with open(path, "w") as f:
        f.write("#buster-wf-manifest-v1\n")
        for s in src: f.write(f"job {s}\nsrc {s}\nobj {out}/{s.replace('/', '__')}.o\ndep \ntarget \n")
A = {"fast": [], "slow": [], "ref": []}
C = {"cc": f"{R}/bin/buster-cc -w -c", "opt": f"{R}/bin/buster-opt --wf-opt -O2 -w -c"}
for n in sys.argv[2].split(","):
    d, fl, src = proj(n)
    for k in (1, 8):
        parts, load = [[] for _ in range(k)], [0] * k
        for s in sorted(src, key=lambda s: -os.path.getsize(f"{d}/{s}")):
            i = load.index(min(load)); parts[i].append(s); load[i] += os.path.getsize(f"{d}/{s}") + 40960
        parts = [sorted(p) for p in parts if p]
        out = f"{T}/cc.{n}"; os.makedirs(out, exist_ok=True); cm = []
        for i, p in enumerate(parts):
            m = f"{M}/{n}.cc.{k}.{i}"; man(m, p, out); cm.append(f"{C['cc']} {fl} @{m}")
        A["fast"].append("\t".join([f"{n}.cc.{k}", d, out] + cm))
        out = f"{T}/opt.{n}"; os.makedirs(out, exist_ok=True)
        with open(f"{M}/{n}.opt", "w") as f:
            for s in sorted(src, key=lambda s: -os.path.getsize(f"{d}/{s}")): f.write(f"{C['opt']} {fl} {s} -o {out}/{s.replace('/', '__')}.o\n")
        A["slow" if n == "ffmpegr" else "fast"].append("\t".join([f"*{n}.opt.{k}", d, out, f"/usr/bin/taskset -c {'2' if k == 1 else '0-7'} {R}/bin/par {k} {M}/{n}.opt"]))
    for g in ("gcc", "clang"):
        out = f"{T}/{g}.{n}"; os.makedirs(out, exist_ok=True)
        with open(f"{M}/{n}.{g}", "w") as f:
            for s in sorted(src, key=lambda s: -os.path.getsize(f"{d}/{s}")): f.write(f"/usr/bin/{g} -O0 -w -std=gnu17 -c {fl.replace('-U__GNUC__', '')} {s} -o {out}/{s.replace('/', '__')}.o\n")
        A["ref"].append("\t".join([f"*{n}.{g}-O0.j15", d, out, f"{R}/bin/par 15 {M}/{n}.{g}"]))
for k, v in A.items(): open(f"{R}/{k}.arms", "w").write("\n".join(v) + "\n")
