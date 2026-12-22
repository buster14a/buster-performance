import sys,collections
d=collections.defaultdict(list)
for l in open(sys.argv[1]):
    f=l.split()
    if len(f)==6: d[f[0],f[1]].append([float(x) for x in f[2:]])
arms=[]; loads=[]
for l,a in d:
    if a not in arms: arms.append(a)
    if l not in loads: loads.append(l)
m={k:[sum(x)/len(x) for x in zip(*v)] for k,v in d.items()}
for l in loads:
    for a in arms: print(f"{l:7}{a:4} instr {m[l,a][0]/m[l,arms[0]][0]:.5f} ({m[l,a][0]/1e6:.2f}M) miss {m[l,a][1]/m[l,arms[0]][1]:.4f} cyc {m[l,a][2]/m[l,arms[0]][2]:.4f} br {m[l,a][3]/m[l,arms[0]][3]:.4f}")
