# batch_lists.py BINDIR SEED: units whose lists declare names, compiled one a process and many in one, with and without a shared header: the objects must be the same.
import re,subprocess,sys,tempfile,os,random,filecmp
src=open('/root/t4/lists_rand.py').read()
B,seed=sys.argv[1],int(sys.argv[2]); sys.argv=['x',B,'1',str(seed)]
exec(src[:src.index('bad=differ=no')],globals())
D=tempfile.mkdtemp(dir='/dev/shm'); os.chdir(D)
def valid(f): return subprocess.run(['clang','-w','-c',f,'-o','/dev/null'],capture_output=True).returncode==0 and subprocess.run(['gcc','-w','-c',f,'-o','/dev/null'],capture_output=True).returncode==0
hdr=[]
for h in range(2):
    # a header: functions with names of their own in their lists, or none at all
    open('h%d.h'%h,'w').write('#ifndef H%d\n#define H%d\n#include <stddef.h>\n#include <stdint.h>\nstruct HS { char c; }; enum { HA = 5 };\nint hp(struct HS *, enum { HQ = 3 } x);\n'%(h,h)+
      ('static inline int hf(struct HS { long b[3]; } *p, enum { HA = 1l << 33 } x) { return sizeof(struct HS) + sizeof(x) + (HA >> 33); }\nstatic inline __attribute__((always_inline)) int hg(struct HL *p) { struct HL { int q[7]; } v; return sizeof v; }\n' if h==0 else 'static inline int hf(void *p, int x) { return sizeof(struct HS) + HA; }\nstatic inline int hg(void *p) { return 1; }\n')+
      ''.join('int proto%d(struct HS *, int, const char *);\n'%i for i in range(120))+'#endif\n')
units=[]
i=0
while len(units)<60:
    s=unit(); k=len(units)%3
    s=s.replace('int main(void)','int main%d(void)'%i)
    if k<2: s='#include "h%d.h"\n'%k+s.replace('{ ','{ s += hf(0, 0) + hg(0) + sizeof(struct HS) + HA; ',1) if False else '#include "h%d.h"\n'%k+s+'int extra%d(void) { return hf(0, 0) + hg(0) + sizeof(struct HS) + HA; }\n'%i
    f='u%d.c'%i; open(f,'w').write(s); i+=1
    if valid(f): units.append(f)
bad=0
for drv,args in (('buster-cc',[]),('buster-opt',['--wf-opt','-O2'])):
    for f in units: subprocess.run([B+'/'+drv]+args+['-w','-c',f,'-o','one_'+f+'.o'],check=True)
    for order in (units,units[::-1],sorted(units,key=lambda f:int(f[1:-2])%3)):
        r=subprocess.run([B+'/'+drv]+args+['-w','-c']+order,capture_output=True,text=True)
        d=[f for f in units if r.returncode or not filecmp.cmp('one_'+f+'.o',f[:-2]+'.o',False)]
        bad+=len(d); print(drv,len(units),'units in one process:',len(d),'objects differ',r.stderr[:200])
print('bad',bad,D)
