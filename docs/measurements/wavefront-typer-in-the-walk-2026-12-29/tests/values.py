# values.py SEED SECONDS DRIVERDIR [-O2]: units of nestfuzz.py whose values differ from clang's, saved
import subprocess,sys,time
S='/tmp/claude-0/s/848741719886/scratchpad/'
seed,secs,new=sys.argv[1],float(sys.argv[2]),sys.argv[3]; O2='-O2' in sys.argv
src=open(S+'c4/nestfuzz.py').read(); i=src.index("C=collections.Counter()"); sys.argv=['x',seed,'60',new,new]+(['-O2'] if O2 else []); g={}; exec(src[:i],g)
f=g['T']+'/u.c'; t=time.time(); n=b=0
while time.time()-t<secs:
    s=g['gen'](g['P'](.75)); n+=1; open(f,'w').write(s)
    m=g['run'](g['D'][0],f)
    if m[0]!='ok': continue
    c=g['run'](['clang','-std=gnu17','-w'],f)
    if c[0]=='ok' and c!=m: b+=1; open('/dev/shm/val-%s-%d.c'%(seed,b),'w').write(s); print('VALUE',seed,b,'clang',c[1],'| ours',m[1])
print(seed,n,'units',b,'with other values')
