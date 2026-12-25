import math, statistics, sys
def mean(d): return "%+5.1f%% (%.1f)"%(100*statistics.mean(d),200*statistics.stdev(d)/len(d)**.5)
for name in sys.argv[1:]:
    rounds={}
    for line in open(name):
        if line.startswith("daemon "):
            w=dict(x.split("=") for x in line.split()[1:]); logs=sorted(math.log(int(t)) for t in w["wall_ns"].split(","))
            rounds.setdefault(int(w["round"]),{})[int(w["run"])]=(int(w["files"]),statistics.mean(logs[1:4]))
    full=[r for r in rounds.values() if len(r)==4]; arms=[[] for _ in range(4)]; sets=[[] for _ in range(4)]
    for r in full:
        m=statistics.mean(v for _,v in r.values())
        for arm,(s,v) in r.items(): arms[arm].append(v-m); sets[s].append(v-m)
    print(name.split('/')[-1][:-4],len(full),"rounds\n  by daemon: "+"  ".join(map(mean,arms))+"\n  by files:  "+"  ".join(map(mean,sets)))
