#!/usr/bin/env python3
# casemat.py CC OPT [MAINOPT]: switches on each type, with each pair of case values and ranges: the verdicts (duplicates after the conversion)
# against buster-wf-cc and clang, one unit each, and which arm each of 40 values takes against clang, the accepted ones in one file.
import sys,os,subprocess,itertools,concurrent.futures as F,collections,re,tempfile,shutil
S=tempfile.mkdtemp(dir='/tmp/claude-0/s/895168080754/scratchpad/t')+'/'
T=['int','unsigned','long','unsigned long','char','unsigned char','short','unsigned short','_Bool','enum E','long long','unsigned __int128','__int128']
V=['0','1','-1','5','255','256','-128','0x7fffffff','0x80000000','0xffffffff','0x100000000','0x100000005','0x7fffffffffffffff','0x8000000000000000','0xffffffffffffffff',"'a'",'1.0 == 1','(char)200','(unsigned char)200']
R=[(a,b) for a,b in itertools.product(['0','5','-3','0x7ffffffe','0xfffffffe','0x100000000','0x7ffffffffffffffe','0xfffffffffffffffe'],['0','3','7','-1','0x80000001','0x100000001','0x8000000000000001','0xffffffffffffffff'])]
X='0,1,2,3,4,5,6,7,8,-1,-2,-3,-4,97,127,128,200,255,256,-56,-128,-129,0x7ffffffe,0x7fffffff,0x80000000,0x80000001,0x80000002,0xfffffffe,0xffffffff,0x100000000,0x100000001,0x100000005,0x100000006,0x7ffffffffffffffe,0x7fffffffffffffff,0x8000000000000000,0x8000000000000001,0x8000000000000002,0xfffffffffffffffe,0xffffffffffffffff'
units=[]
for t in T:
    for a,b in itertools.combinations_with_replacement(V,2): units.append((t,f'case {a}: return 1; case {b}: return 2;'))
    for a,b in R:
        units.append((t,f'case {a} ... {b}: return 1;'))
        for v in ('0','6','-1','0x80000000','0x8000000000000000','-3 ... 10','2 ... 1'): units.append((t,f'case {a} ... {b}: return 1; case {v}: return 2;'))
E='enum E { E0, E1 };\n'
def fn(i): return f'int f{i}({units[i][0]} x) {{ switch (x) {{ {units[i][1]} default: return 0; }} }}\n'
cs=[('cc',[sys.argv[1]]),('opt',[sys.argv[2],'-O2'])]+([('main',[sys.argv[3],'-O2'])] if len(sys.argv)>3 else [])
def msg(e):
    m=[l for l in e.split('\n') if 'error' in l][:1]; return (m[0].split('): ',1)[-1] if m else '')[:80]
def one(i):
    p=f'{S}{i}.c'; open(p,'w').write(E+fn(i)); r={}
    for k,c in cs:
        try: q=subprocess.run(c+['-w','-c',p,'-o',f'{p}.{k}.o'],capture_output=True,text=True,timeout=30); r[k]=(q.returncode,msg(q.stderr))
        except subprocess.TimeoutExpired: r[k]=(99,'timeout')
    for f in [p]+[f'{p}.{k}.o' for k,_ in cs]:
        if os.path.exists(f): os.remove(f)
    return r
with F.ThreadPoolExecutor(4) as ex: Q=list(ex.map(one,range(len(units))))
open(S+'all.c','w').write(E+''.join(fn(i) for i in range(len(units))))
bad={int(m)-2 for m in re.findall(r'all\.c:(\d+):\d+: error',subprocess.run(['clang','-w','-ferror-limit=0','-fsyntax-only',S+'all.c'],capture_output=True,text=True).stderr)}
good=[i for i in range(len(units)) if i not in bad and Q[i]['opt'][0]==0]
D=E+'int printf(const char*, ...);\nstatic const unsigned long x[] = { '+X+' };\n'+''.join(f'int f{i}({units[i][0]});\n' for i in good)+'int main(void) {\n'+''.join(f'for (int k = 0; k < 40; k++) printf("%d", f{i}(({units[i][0]})({"long" if "signed" not in units[i][0] else "unsigned long"})x[k]));\nprintf("\\n");\n' for i in good)+'return 0; }\n'
open(S+'m.c','w').write(D); subprocess.run(['clang','-O0','-w','-c',S+'m.c','-o',S+'m.o'],check=True); v={}
for k,c in cs+[('clang',['clang','-O1'])]:
    ok=[i for i in good if k=='clang' or Q[i][k][0]==0]; open(S+k+'.c','w').write(E+''.join(fn(i) if i in set(ok) else f'int f{i}({units[i][0]} x) {{ return 9; }}\n' for i in good) if len(ok)<len(good) else E+''.join(fn(i) for i in good))
    q=subprocess.run(c+['-w','-c',S+k+'.c','-o',S+k+'.o'],capture_output=True,text=True)
    if q.returncode: print(k,'does not compile the whole file:',msg(q.stderr)); v[k]=['']*len(good); continue
    subprocess.run(['clang',S+'m.o',S+k+'.o','-o',S+k],check=True); v[k]=subprocess.run([S+k],capture_output=True,text=True).stdout.split('\n')
v={k:dict(zip(good,l)) for k,l in v.items()}
c=collections.Counter(); ex={}
for i,r in enumerate(Q):
    t,b=units[i]; k=None; x={n:v[n].get(i) for n in v}
    if r['cc'][0] and not r['opt'][0]: k='LOST '+r['cc'][1]+(' (clang refuses)' if i in bad else ' (clang accepts)')
    elif r['opt'][0] not in (0,1): k='CRASH'
    elif r['opt'][0] and not r['cc'][0]: k='only opt refuses '+r['opt'][1]
    elif r['cc']!=r['opt']: k='message'
    elif i in x and 0: pass
    elif i in v['clang'] and x['opt']!=x['clang']: k='WRONG VALUE from opt'+(', cc right' if x['cc']==x['clang'] else ', cc wrong too')
    elif i in v['clang'] and x['cc']!=x['clang']: k='wrong value from cc'
    elif bool(r['cc'][0])!=(i in bad): k='both '+('refuse, clang accepts: '+r['cc'][1] if r['cc'][0] else 'accept, clang refuses')
    if k: k+=' | '+('range' if '...' in b else 'values')+(' | '+t if k.startswith('WRONG') or '128' in t else ''); c[k]+=1; ex.setdefault(k,[]).append((t,b,x))
print(len(Q),'units,',sum(1 for r in Q if r['cc'][0]==1),'refused by cc,',len(bad),'by clang,',len(good),'run')
for k,n in c.most_common():
    print(n,k)
    for t,b,x in ex[k][:int(os.environ.get('N','2'))]: print('     ',t,'|',b,'|',x.get('opt') or '',x.get('clang') or '')
shutil.rmtree(S)
