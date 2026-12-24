#!/usr/bin/env python3
# limits.py CC OPT [MAIN]: programs at and above the limits of -O0's reader. The verdicts of each driver, and the value of main() against clang's.
import sys,subprocess,re,os,multiprocessing as mp
S='/tmp/claude-0/s/895168080754/scratchpad'; D=S+'/li'; os.makedirs(D,exist_ok=True); a=sys.argv[1:]
P='__attribute__((noinline)) int id(int x) { __asm__(""); return x; }\n#include <stdarg.h>\n'
def var(n): return P+'__attribute__((noinline)) int v(int n, ...) { va_list a; va_start(a, n); int s = 0; for (int i = 0; i < n; i++) s = s * 3 + va_arg(a, int); va_end(a); return s & 127; }\nint main(void) { return v(%d%s); }\n'%(n,''.join(f', id({i})' for i in range(n)))
def par(n): return P+'__attribute__((noinline)) int v(%s) { return (%s) & 127; }\nint main(void) { return v(%s); }\n'%(', '.join(f'int a{i}' for i in range(n)),' + '.join(f'a{i} * {i%5+1}' for i in range(n)),', '.join(f'id({i})' for i in range(n)))
def wrap(n,l,r,mid='id(5)'): return P+'int g = 3; int arr[8] = { 1, 2, 3, 4, 5, 6, 7, 0 };\nint main(void) { int x = id(1); return (%s) & 127; }\n'%(l*n+mid+r*n)
def nest(n,l,r='',mid='s++;'): return P+'int main(void) { int s = 0, x = id(1); %s%s%s return s & 127; }\n'%(l*n,mid,r*n)
def rep(n,f,pre='',post='return s & 127;'): return P+'int main(void) { int s = 0, x = id(3); %s %s %s }\n'%(pre,' '.join(f(i) for i in range(n)),post)
U={}
for n in (5,13,14,30,62,63,64,65,80,127,128,129,200,300): U[f'variadic {n}']=var(n); U[f'params {n}']=par(n)
for n in (50,100,126,127,128,200,250,254,255,256,300,500,1000,2000,5000):
    U[f'paren {n}']=wrap(n,'(',')'); U[f'neg {n}']=wrap(n,'-(',')'); U[f'not {n}']=wrap(n,'!',''); U[f'tern {n}']=wrap(n,'x ? 2 : (',')'); U[f'ternflat {n}']=wrap(n,'!x ? 2 : ',''); U[f'ternmid {n}']=wrap(n,'x ? ',' : 3'); U[f'call {n}']=wrap(n,'id(',')'); U[f'idx {n}']=wrap(n,'arr[',' & 7]'); U[f'cast {n}']=wrap(n,'(long)',''); U[f'comma {n}']=wrap(n,'x, ',''); U[f'add {n}']=wrap(n,'1 + ',''); U[f'addr {n}']=wrap(n,'1 + (x * ',')'); U[f'land {n}']=wrap(n,'x && ',''); U[f'stmtexpr {n}']=wrap(n,'({ ','; })'); U[f'assign {n}']=wrap(n,'x = ',''); U[f'sizeof {n}']=wrap(n,'sizeof ',''); U[f'elvis {n}']=wrap(n,'!x ?: ','')
    U[f'block {n}']=nest(n,'{','}'); U[f'if {n}']=nest(n,'if (x) '); U[f'ifelse {n}']=nest(n,'if (!x) s++; else '); U[f'while {n}']=nest(n,'while (x) ','','{ x = 0; s++; }'); U[f'for {n}']=nest(n,'for (; x;) ','','{ x = 0; s++; }'); U[f'do {n}']=nest(n,'do ',' while (0);'); U[f'switch {n}']=nest(n,'switch (x) { case 1: s++; ','}'); U[f'blockdecl {n}']=nest(n,'{ int y = s + 1; s = y; ','}'); U[f'fordecl {n}']=nest(n,'for (int i = 0; i < 1; i++) ')
for n in (500,1000,2000,2040,2050,3000,4000,5000,10000,32000,33000,40000,70000):
    U[f'locals {n}']=rep(n,lambda i:f'int v{i} = x + {i};','',f's = v0 + v{n-1}; return s & 127;'); U[f'arrays {n}']=rep(n,lambda i:f'int v{i}[2] = {{ x, {i} }};','',f's = v0[0] + v{n-1}[1]; return s & 127;')
    U[f'cases {n}']=rep(n,lambda i:f'case {i*3}: s = {i&63}; break;','switch (id(x) * 3) {','} return s & 127;'); U[f'casesplain {n}']=rep(n,lambda i:f'case {i}: s += {i&63}; break;','switch (id(x)) {','} return s & 127;')
    U[f'labels {n}']=rep(n,lambda i:f'l{i}: if (x == {i}) goto l{(i+1)%n if i%2 else i+1 if i+1<n else 0}; s++;','','return s & 127;') if n<=5000 else U['paren 50']
    U[f'stmts {n}']=rep(n,lambda i:f's += x ^ {i};'); U[f'ifs {n}']=rep(n,lambda i:f'if (x == {i}) s += {i};'); U[f'calls {n}']=rep(n,lambda i:f's += id({i});'); U[f'strs {n}']=rep(n,lambda i:f's += "a{i}"[x & 1];') if n<=10000 else U['paren 50']
    U[f'blocks {n}']=rep(n,lambda i:f'{{ int y{i} = {i}; s += y{i}; }}'); U[f'statics {n}']=rep(n,lambda i:f'static int v{i} = {i}; s += v{i};') if n<=10000 else U['paren 50']; U[f'types {n}']=rep(n,lambda i:f'{{ struct T{i} {{ int a; }} t = {{ x }}; s += t.a; }}') if n<=10000 else U['paren 50']; U[f'floats {n}']=rep(n,lambda i:f's += (int)(x * {i}.5);') if n<=10000 else U['paren 50']
B='__attribute__((noinline)) char* idp(char* x) { __asm__("" : "+r"(x)); return x; }\n'
for k,e in {'max':'2147483647','max1':'2147483648','neg':'-2147483648L','neg1':'-2147483649L','4g':'4294967296','4g8':'4294967304','m4g':'-4294967296'}.items():
    U['off ptr '+k]=B+f'int main(void) {{ char* p = idp((char*)4096); return ((unsigned long)(p + {e}) >> 5) & 127; }}\n'; U['off int '+k]=B+f'int main(void) {{ int* p = (int*)idp((char*)4096); return ((unsigned long)(p + {e}) >> 5) & 127; }}\n'
    U['off addr '+k]=B+f'int main(void) {{ int* p = (int*)idp((char*)4096); return ((unsigned long)&p[{e}] >> 5) & 127; }}\n'; U['off arr '+k]=B+f'extern char big[]; char c; int main(void) {{ return ((unsigned long)&(&c)[{e}] - (unsigned long)&c) >> 25 & 127; }}\n'
def run(c): 
    r=subprocess.run(c,capture_output=True,text=True,errors='replace'); return r.returncode,re.sub(r'^.*compile failed \([^)]*\): ','',r.stderr.split('\n')[0])[:90]
def value(p,o):
    if run(['clang',o,'-o',p])[0]: return 'link'
    try: return subprocess.run([p],capture_output=True,timeout=20).returncode
    except subprocess.TimeoutExpired: return 'hangs'
def work(x):
    n,u=x; p=f'{D}/{os.getpid()}'; open(p+'.c','w').write(u); out=[]
    r=run(['clang','-O0','-w','-fbracket-depth=100000','-c',p+'.c','-o',p+'.o']); ref=value(p+'.x',p+'.o') if r[0]==0 else 'refused'
    for i,d in enumerate(a):
        for lv in ([[]] if i==0 else [['-O2'],['-O1']]):
            try: r=run([d]+lv+['-w','-c',p+'.c','-o',p+'.o'])
            except Exception as e: r=(-99,str(e)[:40])
            out.append((r[0],value(p+'.x',p+'.o') if r[0]==0 else r[1]))
    return n,ref,out
if __name__=='__main__':
    with mp.Pool(4) as pool: res=pool.map(work,U.items(),chunksize=2)
    print(len(res),'programs'); bad=0
    for n,ref,out in res:
        cc,rest=out[0],out[1:]; new=rest[:2]; old=rest[2:]
        def t(o): return str(o[1]) if o[0] in(0,1) else f'CRASH {o[0]}'
        wrong=[o for o in out if (o[0]==0 and ref!='refused' and o[1]!=ref) or o[0] not in(0,1)]
        lost=any(cc[0]==1 and o[0]==0 for o in new); 
        if wrong or any(o[0]!=cc[0] for o in new) or (old and new!=old and any(o[0]!=m[0] for o,m in zip(new,old))):
            bad+=1; print(f'{"WRONG" if wrong else "     "} {n:18} clang {ref} | cc {t(cc)} | opt -O2 {t(new[0])}, -O1 {t(new[1])}'+(f' | main -O2 {t(old[0])}, -O1 {t(old[1])}' if old else ''))
    print(bad,'to look at')
