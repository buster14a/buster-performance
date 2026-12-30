# messages.py SEED SECONDS A B: broken units of nestfuzz.py: the same exit code and message from both drivers
import re,subprocess,sys,time,random
S='/tmp/claude-0/s/848741719886/scratchpad/'
seed,secs,A,B=sys.argv[1],float(sys.argv[2]),sys.argv[3],sys.argv[4]
src=open(S+'c4/nestfuzz.py').read(); i=src.index("C=collections.Counter()"); sys.argv=['x',seed,'60','b6',A]; g={}; exec(src[:i],g)
R=random.Random(int(seed)+5); f='/dev/shm/m%s.c'%seed; t=time.time(); n=bad=no=tw=0
def brk(s):
    T=re.findall(r'\w+|\s+|.',s,re.S)
    for _ in range(R.choice([1,1,2])):
        k=[i for i,x in enumerate(T) if x.strip() and i>30]
        i=R.choice(k); r=R.random()
        if r<.45 and re.match(r'\d+$|[A-Z]\d+$|k\d+$',T[i]): T[i]='nowhere%d'%R.randint(0,3)
        elif r<.6: T[i]=''
        elif r<.75: T[i]=R.choice(['(',')','+','*','int','[',']','{','}','?',':',','])
        elif r<.9: T[i]='(struct Unknown){ 1 }'
        else: T[i]=T[i]+' '+T[i]
    return ''.join(T)
while time.time()-t<secs:
    s=brk(g['gen'](g['P'](.75))); open(f,'w').write(s); n+=1
    r=[subprocess.run([S+d+'/buster-cc','-w','-c',f,'-o',f+'.o'],capture_output=True,text=True) for d in (A,B)]
    no+=r[0].returncode!=0
    if (r[0].returncode,r[0].stderr)!=(r[1].returncode,r[1].stderr):
        cl=subprocess.run(['clang','-std=gnu17','-w','-fsyntax-only',f],capture_output=True,text=True)
        if 'defined twice' in r[1].stderr and 'redefinition' in cl.stderr: tw+=1; continue
        bad+=1
        if cl.returncode==0 and r[1].returncode: print('VALID UNIT REFUSED')
        if bad<9: open('/dev/shm/md-%s-%d.c'%(seed,bad),'w').write(s); print('----',r[0].returncode,r[0].stderr.strip()[:160],' | ',r[1].returncode,r[1].stderr.strip()[:160])
print(seed,n,'units',no,'refused',bad,'differ, and',tw,'that define a tag twice')
