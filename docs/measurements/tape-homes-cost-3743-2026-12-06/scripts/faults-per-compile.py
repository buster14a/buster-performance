import resource, subprocess, sys
n = int(sys.argv[1]); sep = sys.argv.index('--'); ccs = sys.argv[2:sep]; args = sys.argv[sep + 1:]
for cc in ccs:
    a = resource.getrusage(resource.RUSAGE_CHILDREN).ru_minflt
    for _ in range(n): subprocess.run([cc] + args + ['-o', '/tmp/claude-0/s/370650980237/scratchpad/dbg/e.o'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    print(cc.split('/')[-1], (resource.getrusage(resource.RUSAGE_CHILDREN).ru_minflt - a) / n)
