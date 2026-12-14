import sys
# group annotated lines into runs of nonzero-count instructions; print runs whose total exceeds a threshold
lines = open(sys.argv[1]).read().splitlines()
th = int(sys.argv[2])
run = []
def flush():
    if run:
        tot = sum(c for c, _ in run)
        if tot >= th:
            print('=== run total %d, %d instrs, start %s' % (tot, len(run), run[0][1].split(':')[0].strip()))
            for c, l in run:
                print('%12d %s' % (c, l.split(':', 1)[1] if ':' in l else l))
    run.clear()
for l in lines:
    c = int(l[:12])
    rest = l[14:]
    if c > 0:
        run.append((c, rest))
    else:
        flush()
flush()
