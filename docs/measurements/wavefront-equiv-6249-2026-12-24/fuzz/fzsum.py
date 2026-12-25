# fzsum.py FILE: the sum of fzall.sh's lines; a proof "with reads in another order" may behave differently, since a call may change what is read
import re,sys
S="/tmp/claude-0/s/784911910304/scratchpad/t/"; runs=p=d=0; wrong=[]; moved=0; cur=None
for l in open(sys.argv[1]):
    m=re.match(r"(fz\d) (\d+) (\w+): (\d+) proved, of these (\d+) differ when run; (\d+) differ",l)
    if m: runs+=1; p+=int(m[4]); d+=int(m[6]); cur=m; continue
    w=re.match(r"fz\d WRONG PROOF: (f\d+)",l)
    if w:
        v=[x for x in open(f"{S}{cur[1]}/{cur[2]}.{cur[3]}/v.txt") if f"\t{w[1]}\t" in x]
        if v and "another order" in v[0]: moved+=1
        else: wrong.append((cur[1],cur[2],cur[3],w[1],v))
    elif l.strip(): print("??",l.strip()[:150])
print(runs,"runs,",p,"proved,",d,"differ;",moved,"behave differently in an order that C leaves open; wrong proofs:",len(wrong)); [print(w) for w in wrong]
