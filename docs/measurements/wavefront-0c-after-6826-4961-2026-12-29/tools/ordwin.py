#!/usr/bin/env python3
# ordwin.py FNSET ORDER...: 64 KiB windows of code that a process touches, for orders of the functions (files with one name a line; "now" for the binary's own)
import sys,pickle
S,D=pickle.load(open(sys.argv[1],'rb')); size={n:s for _,s,n in S}; now=[n for _,_,n in S]
def place(o):
    at=0; P={}; seen=set()
    for n in list(o)+[x for x in now if x.startswith('wf_') or True]:
        if n in size and n not in seen: seen.add(n); P[n]=at; at+=(size[n]+63)&~63
    return P
def windows(P):
    r={}
    for row,L in D.items():
        w=[len({(P[f]+l*64)>>16 for f,v in F.items() for l in v}) for _,F in L]; p=[len({(P[f]+l*64)>>12 for f,v in F.items() for l in v}) for _,F in L]; r[row]=(sum(w)/len(w),sum(p)/len(p))
    return r
if __name__=='__main__':
    for a in sys.argv[2:]:
        if a=='now': b=S[0][0]&~0xffff; P={n:x-b for x,_,n in S}
        else: P=place([l.strip() for l in open(a) if l.strip()])
        print('%-40s'%a[-40:],'  '.join('%s %.1f windows %.0f pages'%(k,*v) for k,v in windows(P).items()))
