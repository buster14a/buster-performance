#!/usr/bin/env python3
# bigdims.py CC OPT [MAINOPT]: array dimensions around 2^31 and 2^32, and more dimensions than the readers have room for, in each place where a body can have
# a type. Lists the units whose verdict, or message, differs from CC's, with clang's verdict and the run's result where both compile.
import sys,os,subprocess,concurrent.futures as F
S='/tmp/claude-0/s/895168080754/scratchpad/bd/'; os.makedirs(S,exist_ok=True)
D=[('2p31m1','[2147483647]'),('2p31','[2147483648]'),('2p32','[4294967296]'),('2p32p4','[4294967300]'),('2p33p2','[8589934594]'),('2p63','[0x7fffffffffffffff]'),('m1','[-1]'),('u2p32','[1ul << 32]'),('cast','[(long)4294967298]'),
   ('two_2p16','[65536][65536]'),('two_2p16p','[65537][65536]'),('three','[4096][4096][256]')]
for n in (7,8,9,10,12): D.append((f'n{n}','[1]'*(n-1)+'[3]')); D.append((f'p{n}','[3]'+'[1]'*(n-1)))
P=[('object','int f(void){ char a%s; a X = 1; return (int)(sizeof a & 0x7fff); }'),
 ('static','int f(void){ static char a%s; return (int)(sizeof a & 0x7fff); }'),
 ('extern','int f(void){ extern char a%s; return (int)(sizeof a & 0x7fff); }'),
 ('pointer','int f(void){ char (*p)%s = 0; return (int)(sizeof *p & 0x7fff); }'),
 ('second','int f(void){ int b = 1; char c, a%s; c = b; return c + (int)(sizeof a & 0x7fff); }'),
 ('typedef','int f(void){ typedef char T%s; return (int)(sizeof(T) & 0x7fff); }'),
 ('sizeof','int f(void){ return (int)(sizeof(char%s) & 0x7fff); }'),
 ('sizeofptr','int f(void){ return (int)(sizeof(*(char(*)%s)0) & 0x7fff); }'),
 ('cast','int f(char* p){ return ((char(*)%s)p) != 0; }'),
 ('member','int f(void){ struct S { char a%s; char b; }; return (int)(sizeof(struct S) & 0x7fff); }'),
 ('alignof','int f(void){ return (int)_Alignof(int%s); }'),
 ('offsetof','struct S; int f(void){ struct S { char a%s; int b; }; return (int)(__builtin_offsetof(struct S, b) & 0x7fff); }'),
 ('typeof','int f(void){ extern char x%s; __typeof__(x)* p = 0; return (int)(sizeof *p & 0x7fff); }'),
 ('proto','int f(void){ int g(char (*)%s); return g(0); }\nint g(char (*p)%s){ return (int)(sizeof *p & 0x7fff); }'),
 ('literal','int f(void){ return ((char%s){ 1 }) != 0; }'),
 ('vaarg','int f(int n, ...){ __builtin_va_list l; __builtin_va_start(l, n); return sizeof *__builtin_va_arg(l, char(*)%s) & 0x7fff; }'),
 ('init','int f(void){ char a%s = { 1 }; return (int)(sizeof a & 0x7fff) + (int)(((char*)a)[0]); }'),
 ('step','int f(int i){ extern char a%s; return (int)((char*)&a[i] - (char*)a); }'),
 ('pstep','int f(char* c){ char (*p)%s = (char(*)%s)c; return (int)((char*)(p + 1) - c) & 0x7fff; }')]
units=[]
for dn,d in D:
    for pn,p in P:
        units.append((pn+'_'+dn,p.replace('%s',d).replace('a X = 1; ','')))
def run(x):
    n,u=x; b=S+n; open(b+'.c','w').write(u+'\n'); r=[]
    for k,c in cs:
        o=f'{b}.{k}.o'
        if os.path.exists(o): os.remove(o)
        try: q=subprocess.run(c+['-w','-c',b+'.c','-o',o],capture_output=True,text=True,timeout=30,errors='replace'); m=[l for l in q.stderr.split('\n') if 'error' in l][:1]; r.append((q.returncode,(m[0].split('): ')[-1].split('error: ')[-1] if m else '')[:110]))
        except subprocess.TimeoutExpired: r.append((99,'timeout'))
    return n,u,r
cs=[('cc',[sys.argv[1]]),('opt',[sys.argv[2],'-O2'])]+([('main',[sys.argv[3],'-O2'])] if len(sys.argv)>3 else [])+[('clang',['clang','-O1'])]
main='int f(); int printf(const char*, ...); int main(void){ char c[4]; printf("%d", RUN); return 0; }'
def value(n,k):
    call='f(c)' if n.startswith(('cast','pstep')) else 'f(1,(char*)0)' if n.startswith('vaarg') else 'f(2)' if n.startswith('step') else 'f()'
    b=S+n; open(b+'.m.c','w').write(main.replace('RUN',call)+('\nchar a[1], x[1];' if n.startswith(('extern','typeof','step')) else '')+'\n')
    if subprocess.run(['clang','-w','-mcmodel=large',b+'.m.c',f'{b}.{k}.o','-o',f'{b}.{k}'],capture_output=True).returncode: return 'link'
    try: q=subprocess.run([f'{b}.{k}'],capture_output=True,text=True,timeout=10); return q.stdout if q.returncode==0 else f'exit {q.returncode}'
    except subprocess.TimeoutExpired: return 'timeout'
bad=0
with F.ThreadPoolExecutor(4) as ex: R=list(ex.map(run,units))
for n,u,r in R:
    names=[k for k,_ in cs]; cc,opt=r[0],r[1]; line=None
    if cc!=opt: line='verdict'
    elif cc[0]==0:
        v={k:value(n,k) for k,x in zip(names,r) if x[0]==0}
        if len({v[k] for k in v if k!='clang'})>1 or ('clang' in v and v['opt']!=v['clang']): line='value '+str(v)
    if line: bad+=1; print(f'{n:18} {line} | '+' | '.join(f'{k} {x[0]} {x[1]}' for k,x in zip(names,r)))
print(len(units),'units,',bad,'differ;',sum(1 for _,_,r in R if r[0][0]==1),'refused by cc,',sum(1 for _,_,r in R if r[-1][0]!=0),'by clang')
