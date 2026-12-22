import subprocess,sys,concurrent.futures as cf
S='/tmp/claude-0/s/675215106676/scratchpad/'
PRE='''extern int printf(const char*, ...); typedef struct { short h[7]; double d; } S; typedef struct {} Empty; struct T { char q[5]; }; typedef long td; typedef float VF __attribute__((vector_size(16)));
short sa[5] = {1, 2, 3}; double da[4]; S st, *sp = &st; int m2[3][5]; short* pp[2]; int main2(void); double fr0(int x) { return 0; } S fr(int x) { return st; } S* fp2(int x) { return sp; } double (*fp)(int) = fr0; VF vf; _Complex double cx; struct { char c; int f : 3; } bf; enum { E1 = 3, E2 } e; long la[2]; unsigned u; _Bool b; long double ll[2]; char arr3[2][3][4];
'''
L=[l.rstrip('\n') for l in open(S+(sys.argv[2] if len(sys.argv)>2 else 'sz.txt')) if l.strip()]
CTX={'run':'long g(int i, char c) { short lsa[6]; S lst, *lsp = &lst; double* lp = da; return (long)(sizeof %s); }','align':'long g(int i, char c) { short lsa[6]; S lst, *lsp = &lst; double* lp = da; return (long)(_Alignof %s); }','static':'long gv = sizeof %s; long g(int i, char c) { return gv; }','dim':'char gd[sizeof %s]; long g(int i, char c) { return sizeof gd; }','enum':'enum { Q = sizeof %s }; long g(int i, char c) { return Q; }','init':'long g(int i, char c) { short lsa[6]; S lst, *lsp = &lst; double* lp = da; static long t[2] = {sizeof %s, 7}; return t[0] * 10 + t[1]; }','arg':'long id(long x, long y) { return x * 100 + y; } long g(int i, char c) { short lsa[6]; S lst, *lsp = &lst; double* lp = da; return id(sizeof %s, 5); }','ty':'long g(int i, char c) { short lsa[6]; S lst, *lsp = &lst; double* lp = da; __auto_type v = sizeof %s; return v * 10 + sizeof v; }'}
arms=[a.split('=') for a in sys.argv[1].split(',')]
def one(x):
    c,e=x; p=S+'szf/%s_%d'%(c,L.index(e)); subprocess.run(['mkdir','-p',S+'szf'])
    open(p+'.c','w').write(PRE+CTX[c]%e+'\nint main(void) { printf("%ld", g(1, 2)); return 0; }\n')
    def go(cc,o):
        r=subprocess.run(cc+['-std=gnu17','-w','-c',p+'.c','-o',o+'.o'],capture_output=True,text=True)
        if r.returncode: return 'REFUSE'
        subprocess.run(['clang','-no-pie',o+'.o','-o',o],capture_output=True); 
        try: r=subprocess.run([o],capture_output=True,text=True,timeout=5)
        except Exception: return 'FAIL'
        return r.stdout if r.returncode==0 else 'CRASH'
    ref=go(['clang'],p+'c'); return c,e,ref,[(n,go([S+'bin/'+a.split(':')[0]]+a.split(':')[1:],p+n)) for n,a in arms]
jobs=[(c,e) for e in L for c in CTX]; cnt={}
with cf.ThreadPoolExecutor(4) as x:
    for c,e,ref,rs in x.map(one,jobs):
        for n,r in rs:
            k='ok' if r==ref else 'accepts' if ref=='REFUSE' else 'refused' if r=='REFUSE' else 'WRONG'
            cnt[n,k]=cnt.get((n,k),0)+1
            if k in('WRONG','refused') : print('%-7s %-5s %-6s %-26s clang %s got %s'%(k,n,c,e,ref,r))
print(cnt)
