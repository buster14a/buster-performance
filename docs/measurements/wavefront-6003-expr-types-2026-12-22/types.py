import subprocess,sys,os,concurrent.futures as cf
S='/tmp/claude-0/s/675215106676/scratchpad/'
PRE='''extern int printf(const char*, ...); typedef struct { short h[7]; double d; } S;
short sa[5] = {1, 2, 3}; double da[4], da2[4]; S st; double* pp[2] = {da + 1, da}; double fr0(int x) { return 0; } S fr(int x) { return st; } double (*fp)(int) = fr0; long vl, vl2; short vs; const char* pc = "xyz"; double* lp2 = da; _Bool b2; struct { int f : 3; unsigned g : 5; long l : 40; } bf;
'''
G='_Generic((%s), char: 1, signed char: 2, unsigned char: 3, short: 4, unsigned short: 5, int: 6, unsigned: 7, long: 8, unsigned long: 9, long long: 10, unsigned long long: 11, float: 12, double: 13, long double: 14, _Bool: 15, char*: 16, const char*: 17, short*: 18, int*: 19, double*: 20, S*: 21, void*: 22, S: 23, double (*)(int): 24, unsigned short*: 25, unsigned*: 26, _Complex double: 27, _Complex float: 28, int (*)[3]: 29, const char (*)[2]: 30, default: 99)'
L='short sa2[6] = {1, 2, 3}; S lst = {{1, 2}}, larr[4], *lsp = larr + 1; double* lp = da + 1; double* parr[3] = {da + 1, da + 1, da + 1}; double** ppp = parr + 1; lab:;'
W='__attribute__((noinline)) long g(int i, char c) { %s return %s; }'
B=lambda body:'__attribute__((noinline)) long g(int i, char c) { '+L+' '+body+' }'
CTX={'size':B('return (long)(sizeof %s);'),'psize':B('return (long)(sizeof (%s)) * 10 + 1;'),'align':B('return (long)(_Alignof (%s));'),'gen':B('return '+G+';'),'static':B('static long q = sizeof (%s); return q;'),'typeof':B('__typeof__(%s)* zz = 0; return sizeof *zz * 100 + _Alignof(__typeof__(*zz));'),'auto':B('__auto_type v = %s; return sizeof v * 100 + '+(G%'v')+';')}
if __name__=='__main__':
    arms=[a.split('=') for a in sys.argv[1].split(',')]
    E=[l.rstrip('\n') for l in open(S+(sys.argv[2] if len(sys.argv)>2 else 'ty.txt')) if l.strip()]
    D=S+'tyf/'; os.makedirs(D,exist_ok=True)
    def one(x):
        c,e=x; p='%s%s_%d'%(D,c,E.index(e))
        open(p+'.c','w').write(PRE+CTX[c]%e+'\nint main(void) { printf("%ld", g(1, 2)); return 0; }\n')
        def go(cc,o):
            r=subprocess.run(cc+['-std=gnu17','-w','-c',p+'.c','-o',o+'.o'],capture_output=True,text=True)
            if r.returncode: return 'REFUSE'
            subprocess.run(['clang','-no-pie',o+'.o','-lm','-o',o],capture_output=True)
            try: r=subprocess.run([o],capture_output=True,text=True,timeout=5)
            except Exception: return 'FAIL'
            return r.stdout if r.returncode==0 else 'CRASH'
        rf=p+'.ref'; k=open(p+'.c').read()
        if os.path.exists(rf) and open(rf).read().split('\0')[0]==k: ref=open(rf).read().split('\0')[1]
        else:
            ref=go(['clang'],p+'c'); open(rf,'w').write(k+'\0'+ref)
        return c,e,ref,[(n,go([S+'bin/'+a.split(':')[0]]+a.split(':')[1:],p+n)) for n,a in arms]
    cnt={}; by={}
    with cf.ThreadPoolExecutor(4) as x:
        for c,e,ref,rs in x.map(one,[(c,e) for e in E for c in CTX]):
            for n,r in rs:
                k='ok' if r==ref else 'accepts' if ref=='REFUSE' else 'refused' if r=='REFUSE' else 'WRONG'
                cnt[n,k]=cnt.get((n,k),0)+1
                if k in('WRONG','refused'): by.setdefault((n,e),[]).append('%s:%s>%s'%(c,ref,'REF' if k=='refused' else r))
    for (n,e),v in by.items(): print('%-4s %-42s %s'%(n,e,' '.join(v)))
    print(cnt)
