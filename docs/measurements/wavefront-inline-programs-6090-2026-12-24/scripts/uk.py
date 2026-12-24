import sys,glob,collections,statistics as st
d=collections.defaultdict(lambda: collections.defaultdict(lambda: collections.defaultdict(list)))
bad=0
for f in sys.argv[1:]:
    p=f.split('.'); c,pad=p[-4],p[-2]
    for l in open(f):
        v=l.split()
        if l[0]=='#':
            bad+='FAIL' in l; continue
        if v[2]!='0': bad+=1
        if v[1]=='0' or len(v)<8: continue
        d[c][pad][v[0]].append(tuple(int(x) for x in v[3:8]))
for c in d:
    arms=list(dict.fromkeys(a for p in d[c] for a in d[c][p])); print(c,'placements',len(d[c]))
    base=arms[0] if 'm' not in arms else 'm'
    tot={a:[st.median(x[0]+x[1] for x in d[c][p][a]) for p in d[c]] for a in arms}
    for a in sorted(arms):
        u=st.mean(st.median(x[0] for x in d[c][p][a]) for p in d[c])/1e6; k=st.mean(st.median(x[1] for x in d[c][p][a]) for p in d[c])/1e6
        i=st.mean(st.median(x[2] for x in d[c][p][a]) for p in d[c])/1e6; b=st.mean(st.median(x[4] for x in d[c][p][a]) for p in d[c])/1e6
        r=[tot[a][j]/tot[base][j] for j in range(len(tot[a]))]
        print(f'  {a:3} user {u:8.2f} kernel {k:6.2f} sum {u+k:8.2f} to {base} {st.mean(r):.4f} ({min(r):.4f} to {max(r):.4f}) insn {i:8.1f} bmiss {b:5.2f}')
print('failures',bad)
