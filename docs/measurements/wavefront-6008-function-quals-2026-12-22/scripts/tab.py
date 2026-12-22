import re,statistics as st,collections,sys
C='sqlite shell radbin lnk lua musl raddbg'.split(); P=sys.argv[1:]
def r(p,c):
    d=collections.defaultdict(list)
    for l in open('pair_%s_%s.raw'%(p,c)):
        m=re.match(r'sample round=(\d+) .*label=(\S+) .*state=self wall_ns=(\d+).*copy=(\d+) prev',l)
        if m and int(m.group(1))>0: d[m.group(2),int(m.group(4))].append(int(m.group(3)))
    a={k:[st.median(v)/1e6 for q,v in sorted(d.items()) if q[0]==k] for k in('base','head')}
    return st.mean(a['head'])/st.mean(a['base']),st.mean(a['base']),st.mean(a['head'])
R={(p,c):r(p,c) for p in P for c in C}
print('pad    '+' '.join('%8s'%c for c in C)+'     mean')
for p in P: print('%-6s '%p+' '.join('%8.4f'%R[p,c][0] for c in C)+' %8.4f'%st.mean(R[p,c][0] for c in C))
print('mean   '+' '.join('%8.4f'%st.mean(R[p,c][0] for p in P) for c in C)+' %8.4f'%st.mean(v[0] for v in R.values()))
print('worst  '+' '.join('%8.4f'%max(R[p,c][0] for p in P) for c in C)); print()
for c in C: print('%-7s base %.3f ms, head %.3f ms'%(c,st.mean(R[p,c][1] for p in P),st.mean(R[p,c][2] for p in P)))
