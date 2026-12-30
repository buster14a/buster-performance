# dsrun.py DRV RESULT: runs the cases of a worker's list: clang and gcc against both drivers, accept or refuse and the program's exit code
import sys,re,subprocess,os
S=os.environ['S']; D=S+'/'+sys.argv[1]; T=S+'/t/dsr'; os.makedirs(T,exist_ok=True); bad=0; n=0
def go(c,src):
    open(T+'/a.c','w').write(src+'\n'); r=subprocess.run(c+['-w','-c',T+'/a.c','-o',T+'/a.o'],capture_output=True,text=True)
    if r.returncode: return 'E '+(r.stderr.split('error: ')[-1].split('\n')[0][:70] if 'error' in r.stderr else r.stderr[:60])
    l=subprocess.run(['clang',T+'/a.o','-lm','-o',T+'/a.x'],capture_output=True,text=True)
    if l.returncode: return 'ok, no link' if 'main' in l.stderr and 'undefined reference to `main' in l.stderr else 'LINK '+l.stderr[-150:].replace('\n',' ')
    q=subprocess.run(['timeout','-s','KILL','3',T+'/a.x'],capture_output=True,text=True); return f'ok {q.returncode} {q.stdout[:40]}'
for l in open(sys.argv[2]):
    m=re.search(r'`(.*?)`\s*(?:\|\||[-–—|:]|\*\*|,|\()',l) or re.search(r'`(.*)`',l)
    if not m or ('(' not in m[1] and ';' not in m[1]): continue
    src=m[1].replace('\\n','\n'); n+=1
    R=[go(c,src) for c in (['clang','-std=gnu17'],['gcc','-std=gnu17'],[D+'/buster-cc'],[D+'/buster-opt','-O2'])]
    k=[r[0]=='E' for r in R]
    if k[2]!=k[0] or k[3]!=k[0] or (not k[0] and (R[2]!=R[0] or R[3]!=R[0])): bad+=1; print(n,src[:260].replace('\n','\\n'),'\n    clang:',R[0],'| gcc:',R[1],'\n    cc:',R[2],'| opt:',R[3])
print(n,'cases,',bad,'differ from clang')
