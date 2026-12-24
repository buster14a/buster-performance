#!/usr/bin/env python3
# onlyopt.py CC OPT: every unit of both operand tables that only OPT refuses: does clang refuse it as well?
import sys,subprocess,re,multiprocessing as mp,os
S='/tmp/claude-0/s/895168080754/scratchpad'; sys.path.insert(0,S+'/tools'); cc,opt=sys.argv[1:3]; sys.argv=['x','a','b']
import errmat,errmat2
D=S+'/oo'; os.makedirs(D,exist_ok=True); J=[(errmat.PRE,)+u for u in errmat.units()]+[(errmat2.PRE,)+u for u in errmat2.units()]
def one(j):
    pre,name,body,ret=j; p=f'{D}/w{mp.current_process()._identity[0]}.c'
    m=re.match(r'(.*\(\*)(\).*)',ret); hd=(m.group(1)+'t0(void)'+m.group(2)) if m else ret+' t0(void)'
    open(p,'w').write(pre+hd+' { '+body+(' return 0;' if ret=='int' and not body.startswith('return') else '')+' }\n')
    if subprocess.run([opt,'-O2','-w','-c',p,'-o',p+'.o'],capture_output=True).returncode==0: return None
    if subprocess.run([cc,'-w','-c',p,'-o',p+'.o'],capture_output=True).returncode!=0: return None
    return body,ret,subprocess.run(['clang','-std=gnu17','-w','-fsyntax-only',p],capture_output=True).returncode
with mp.Pool(4) as pool: R=[r for r in pool.map(one,J,chunksize=64) if r]
print(len(R),'units that only buster-wf-opt refuses; clang accepts',sum(1 for r in R if r[2]==0))
for r in [r for r in R if r[2]==0][:20]: print('  ',r)
