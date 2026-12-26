import subprocess,re,sys
def get(f):
    r=subprocess.run(['callgrind_annotate','--threshold=100','--auto=no',f],capture_output=True,text=True).stdout; D={}
    for l in r.split('\n'):
        m=re.match(r'\s*([\d,]+) \([ \d.]+%\)\s+([\d,]+)? ?(?:\([ \d.]+%\))?.*?\s(\S*):(\S+)( \[.*)?$',l)
        if m:
            n=m.group(4).split("'")[0]; D[n]=D.get(n,0)+int(m.group(1).replace(',',''))
    return D
A=[get(S+'/cg.st.1') for S in sys.argv[1:5]]
print('totals M',' '.join('%.1f'%(sum(d.values())/1e6) for d in A))
K=set().union(*A); R=[]
for k in K:
    ot,oq,nt,nh=[d.get(k,0)/1e6 for d in A]; R.append((((nh-nt)-(oq-ot)),k,ot,oq,nt,nh))
R.sort(key=lambda r:-abs(r[0])); print('%-32s %9s %9s %9s %9s  change of the gain'%('function','old main','old st4','new main','new st4'))
for r in R[:26]: print('%-32s %9.1f %9.1f %9.1f %9.1f  %+7.1f'%(r[1],r[2],r[3],r[4],r[5],r[0]))
