import math, statistics, sys, re, glob, os
for name in sys.argv[1:]:
    rounds={}
    for line in open(name):
        if line.startswith("daemon "):
            w=dict(x.split("=") for x in line.split()[1:])
            logs=sorted(math.log(int(t)) for t in w["wall_ns"].split(","))
            rounds.setdefault(int(w["round"]),{})[int(w["run"])]=statistics.mean(logs[1:4])
    full=[r for r in rounds.values() if len(r)==4]
    out=[]
    for arm in range(4):
        d=[r[arm]-statistics.mean(r.values()) for r in full]
        out.append("%+5.1f%% (%.1f)"%(100*statistics.mean(d),200*statistics.stdev(d)/len(d)**.5))
    parts=name.split('/'); print("%-14s %-24s %4d  "%(parts[-3],parts[-1][:-4],len(full))+"  ".join(out))
