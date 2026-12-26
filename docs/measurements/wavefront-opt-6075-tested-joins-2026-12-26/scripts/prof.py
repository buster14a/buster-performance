import sys,collections,re
D=collections.defaultdict(float); A=[]
for l in open(sys.argv[1]):
    p=re.sub(r':u:?',':u ',l,count=1).split()
    if len(p)==4:
        s=re.sub(r'\.(\d+|cold|constprop\.\d+|isra\.\d+)+$','',p[2]); D[(p[0],p[1].strip(':'),s)]+=float(p[3])/80; A+=[p[0]] if p[0] not in A else []
E=sorted({k[1] for k in D}); S={k[2] for k in D}; B=sys.argv[2]; O=[a for a in A if a!=B]
for e in E: print(e,*('%s %.2f M'%(a,sum(v for k,v in D.items() if k[0]==a and k[1]==e)/1e6) for a in A))
for e in E:
    print('--',e,'base',B,'others',O)
    for s in sorted(S,key=lambda s:-max(abs(D[(a,e,s)]-D[(B,e,s)]) for a in O))[:int(sys.argv[3])]: print('  %-46s %8.0f k'%(s,D[(B,e,s)]/1e3),*('%+7.0f k'%((D[(a,e,s)]-D[(B,e,s)])/1e3) for a in O))
