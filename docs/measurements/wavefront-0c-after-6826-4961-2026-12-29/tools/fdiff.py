import sys,os,importlib.util
W=os.environ['WF_SCRATCH']; sp=importlib.util.spec_from_file_location('spmu',W+'/tools/spmu.py'); m=importlib.util.module_from_spec(sp); sp.loader.exec_module(m)
b,n,c,k=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4]); P=lambda v:.235*v[0]+29.4*v[4]
f,t=m.load(f'{W}/bin/{b}/buster-cc',f'{W}/out/{b}.{c}'); g,u=m.load(f'{W}/bin/{n}/buster-cc',f'{W}/out/{n}.{c}')
D=sorted(((P(g.get(x,[0]*8))-P(f.get(x,[0]*8)),x) for x in set(f)|set(g)),key=lambda x:-abs(x[0]))[:k]
print(c,'%.0fK -> %.0fK'%(P(t)/1e3,P(u)/1e3))
for d,x in D: print('  %+7.0fK  %s  ins %d -> %d  misp %d -> %d'%(d/1e3,x,f.get(x,[0]*8)[0],g.get(x,[0]*8)[0],f.get(x,[0]*8)[4],g.get(x,[0]*8)[4]))
