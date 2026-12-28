import collections,sys
d=collections.OrderedDict()
for l in open(sys.argv[1]):
    f=l.split()
    if len(f)==5 and f[0] in('base','head'): d.setdefault(f[1],{})[f[0]]=[float(x) for x in f[2:]]
old={}
for l in open(sys.argv[2]):
    f=l.split()
    if len(f)==5 and f[0] in('base','head'): old.setdefault(f[1],{})[f[0]]=float(f[2])
print('%-16s %12s %9s %8s %9s'%('unit','base instr','now','%','before'))
sb=sh=0
for k,v in d.items():
    b,h=v['base'],v['head']; o=old.get(k,{}); lua=k.startswith('l') and k!='lnk'
    if lua: sb+=b[0]; sh+=h[0]
    print('%-16s %12.0f %+9.0f %+7.2f%% %+9.0f'%(k,b[0],h[0]-b[0],100*(h[0]/b[0]-1),o.get('head',0)-o.get('base',0)))
print('Lua %+.3f%%'%(100*(sh/sb-1)))
