# relinks.py FILE...: head against main for each edit. A daemon is one sample: the median of its ten relinks. A set's difference is
# that of the means of its two daemons of each build, and the interval is over the sets, by Student's t.
import sys,math,collections,statistics as st
names={0:"synth_o",1:"buster_self",2:"synthcpp_g"}; edits={0:"a function's byte",1:"an unwind record",2:"a letter of a string of its own"}
D=collections.defaultdict(lambda: collections.defaultdict(list))
for f in sys.argv[1:]:
    for l in open(f):
        i,e,s,r,a,w,ins,cu,ck=map(int,l.split())
        if ins: D[(i,e)][(f,s,a)].append((w/1000,ins,cu,ck))
def t95(n): return {5:2.57,8:2.31,10:2.23,15:2.13,20:2.09,30:2.04,60:2.0}[min((5,8,10,15,20,30,60),key=lambda k:abs(k-n))]
for k in sorted(D):
    d={x:[st.median(v[m] for v in y) for m in range(4)] for x,y in D[k].items() if len(y)>=5}
    sets=sorted({x[:2] for x in d}); sets=[s for s in sets if all(s+(a,) in d for a in range(4))]
    print(f"{edits[k[1]]}, {names[k[0]]}: {len(sets)} sets")
    for m,n in enumerate(("wall, us","daemon's user instructions","daemon's user cycles","daemon's kernel cycles")):
        lg=[[math.log(d[s+(a,)][m]) for a in range(4)] for s in sets]
        diff=[(x[1]+x[3]-x[0]-x[2])/2 for x in lg]; one=[(x[2]-x[0]) for x in lg]
        mean=st.mean(diff); half=t95(len(diff)-1)*st.stdev(diff)/math.sqrt(len(diff))
        main=math.exp(st.mean((x[0]+x[2])/2 for x in lg))
        print(f"   {n:28s} main {main:12.1f}  head/main {math.exp(mean):.4f} [{math.exp(mean-half):.4f} {math.exp(mean+half):.4f}]  two of main's daemons differ by {100*st.pstdev(one,0):.1f}% (sd)")
