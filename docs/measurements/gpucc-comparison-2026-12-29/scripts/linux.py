# linux.py ARM JOBS TREE CMDS OUT [FILTER]: compiles each file of CMDS (from lincmds.py) with its own -I/-D/-U/-include/-std options and nothing else.
import subprocess, sys, os, concurrent.futures as cf, resource
arm, jobs, tree, cmds, out = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4], sys.argv[5]
resource.setrlimit(resource.RLIMIT_CORE, (1, 1))
R = os.path.dirname(os.path.dirname(os.path.abspath(cmds)))
C = {"cc": [R + "/bin/buster-cc", "-w", "-c"], "opt": [R + "/bin/buster-opt", "--wf-opt", "-O2", "-w", "-c"],
     "clang": ["clang", "-w", "-O2", "-fsyntax-only"], "clang-uchar": ["clang", "-w", "-O2", "-fsyntax-only", "-funsigned-char", "-mcmodel=kernel", "-mno-sse"]}[arm]
def one(l):
    w = l.rstrip("\n").split("\t")
    o = [] if arm.startswith("clang") else ["-o", "/dev/null"]
    try: p = subprocess.run(C + w[1:] + [w[0]] + o, cwd=tree, capture_output=True, timeout=60)
    except subprocess.TimeoutExpired: return f"TIMEOUT\t{w[0]}\t"
    e = p.stderr.decode(errors="replace").splitlines()
    m = next((x for x in e if "error" in x), e[0] if e else "")
    return f"{'ok' if p.returncode == 0 else 'FAIL' + str(p.returncode)}\t{w[0]}\t{m[:300]}"
L = open(cmds).readlines()
with cf.ThreadPoolExecutor(jobs) as x, open(out, "w") as f:
    n = ok = 0
    for r in x.map(one, L): f.write(r + "\n"); n += 1; ok += r.startswith("ok")
print(arm, ok, "of", n)
