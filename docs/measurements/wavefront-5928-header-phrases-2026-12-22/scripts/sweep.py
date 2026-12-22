# sweep.py HEAD BASE "PADS" "CORPORA": head/base after-itself ratios of pair.sh's raw files, a row a placement, with means and the base's own spread over placements.
import subprocess,sys,statistics as st
H,B,P,C=sys.argv[1],sys.argv[2],sys.argv[3].split(),sys.argv[4].split(); R={}
for p in P:
    fs=['out/bcold/pair_%s_%s_%s_%s_%s.raw'%(H,p,c,B,p) for c in C]
    o=subprocess.run(['python3','bench/rawsum.py']+fs,capture_output=True,text=True).stdout.strip('\n').split('\n')
    for c,l in zip(C,o): R[p,c]=(float(__import__('re').findall(r'\(x([\d.]+)',l)[1]),l)
print('%-6s'%'pad'+' '.join('%8s'%c for c in C)+'     mean')
for p in P: print('%-6s'%p+' '.join('%8.4f'%R[p,c][0] for c in C)+' %8.4f'%st.mean(R[p,c][0] for c in C))
print('%-6s'%'mean'+' '.join('%8.4f'%st.mean(R[p,c][0] for p in P) for c in C)+' %8.4f'%st.mean(R[p,c][0] for p in P for c in C))
print('%-6s'%'worst'+' '.join('%8.4f'%max(R[p,c][0] for p in P) for c in C))
