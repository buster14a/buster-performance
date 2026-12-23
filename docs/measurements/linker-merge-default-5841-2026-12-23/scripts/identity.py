# identity.py HEAD_LD MAIN_LD: the head's default links against main's with both options, and the head's with both off
# against main's default, byte for byte, by clang's driver, over C and C++ programs of every kind of output.
import subprocess,sys,os,itertools,hashlib
head,main=map(os.path.abspath,sys.argv[1:3]); W='/home/user/buster/build/5841/id'; os.makedirs(W,exist_ok=True); os.chdir(W)
def run(a): 
    r=subprocess.run(a,capture_output=True,text=True); return r.returncode,r.stderr
B='/home/user/buster/'
units={'daemon':(['clang'],[B+'tests/foreign/daemon.c'],[]),
 'style':(['clang'],[B+'tools/ci/style.c'],['-lm']),
 'single':(['clang'],[B+'tools/ci/single_return.c'],['-lm']),
 'dco':(['clang'],[B+'tools/dco/dco.c'],['-lm'])}
open('a.cc','w').write('''#include <iostream>
#include <map>
#include <string>
#include <stdexcept>
int other(const char*);
int main(int c,char**v){std::map<std::string,int> m{{"one literal",1},{"two literals",2}};try{m.at("three literals");}catch(const std::exception& e){std::cout<<"one literal "<<e.what()<<other("two literals")<<1.5*c<<"\\n";}return 0;}
''')
open('b.cc','w').write('''#include <vector>
#include <stdexcept>
#include <cstring>
int other(const char* t){std::vector<int> v{1,2,3};try{v.at(9);}catch(std::out_of_range&){return (int)std::strlen(t)+(int)(v.size()*1.5)+(std::strcmp(t,"one literal")!=0);}return 0;}
''')
units['cxx']=(['clang++'],['a.cc','b.cc'],[])
kinds={'pie':['-pie'],'no-pie':['-no-pie'],'static':['-static'],'static-pie':['-static-pie'],'shared':['-shared']}
extras={'':[], 'gc':['-Wl,--gc-sections'],'relocs':['-Wl,--emit-relocs'],'incremental':['-Wl,--incremental'],'strip':['-s']}
flags=['-O2','-g','-fPIC','-Wno-everything','-I'+B+'src','-std=gnu17']; n=bad=same=0
on=['-Wl,--merge-strings,--dedup-unwind']; off=['-Wl,--no-merge-strings,--no-dedup-unwind']
def h(p): return hashlib.sha256(open(p,'rb').read()).hexdigest()
for u,(cc,src,libs) in units.items():
    objs=[]
    for s in src:
        o=u+'-'+os.path.basename(s)+'.o'; f=[x for x in flags if not (cc[0]=='clang++' and x.startswith('-std'))]
        c,e=run(cc+f+['-c',s,'-o',o]); assert c==0,(u,e[:600]); objs.append(o)
    for k,e in itertools.product(kinds,extras):
        outs={}
        for tag,ld,opt in (('head',head,[]),('main+',main,on),('head-',head,off),('main',main,[])):
            c,err=run(cc+kinds[k]+['--ld-path='+ld]+objs+libs+extras[e]+opt+['-o','out']); outs[tag]=(c,h('out') if c==0 else err[:200])
            if tag=='head' and c==0 and k!='shared' and u=='cxx':
                r=subprocess.run(['./out'],capture_output=True,text=True); assert r.returncode==0 and 'one literal' in r.stdout,(u,k,e,r)
        n+=2; ok=outs['head']==outs['main+'] and outs['head-']==outs['main'] and outs['head'][0]==0
        same+=outs['head']==outs['head-']
        if not ok: bad+=1; print('DIFFERS',u,k,e,outs)
print(n,'comparisons,',bad,'programs that differ; the default equals no merging in',same)
