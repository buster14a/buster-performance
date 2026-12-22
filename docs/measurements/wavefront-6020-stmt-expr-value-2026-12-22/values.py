import subprocess,sys,os,concurrent.futures as cf
S='/tmp/claude-0/s/675215106676/scratchpad/'
PRE='''extern int printf(const char*, ...); extern int fflush(void*); typedef struct { short h[7]; double d; } S; typedef struct { int a, b; } P; typedef struct { long a[5]; long z; } B; S st; long double lg = 2.5L; typedef float VF __attribute__((vector_size(16)));
__attribute__((noinline)) int id(int x) { return x; } __attribute__((noinline)) int id2(int x, int y) { return x * 10 + y; } __attribute__((noinline)) S fs(S s) { s.d += 1; return s; } __attribute__((noinline)) double gs(S s) { return s.d + s.h[0]; } __attribute__((noinline)) long gb(B b) { return b.a[1] * 10 + b.z; } __attribute__((noinline)) long gp(P p, int z) { return p.a * 100 + p.b * 10 + z; }
'''
CTX={'ret':'return (double)(%s);','init':'double v = (%s); v += i; return v;','cond':'if ((%s)) { return i + 100; } return i;','arg':'return id2(4, (int)(%s));','stmt':'(void)(%s); return i;','loop':'double t = 0; for (int k = 0; k < 3; k++) { i = 1; t = t * 2 + (double)(%s); } return t;','bin':'return id(3) + (%s) * 2;','lhs':'return (%s) * 2 + id(3);','add':'long a = i + 1, b = i + 2, c = i + 3, d = i + 4; double r = (a + (b + (c + (d + (%s))))); return r + a + b + c + d;'}
if __name__=='__main__':
    arms=[a.split('=') for a in sys.argv[1].split(',')]; E=[l.rstrip('\n') for l in open(S+(sys.argv[2] if len(sys.argv)>2 else 'se.txt')) if l.strip()]; D=S+'sef/'; os.makedirs(D,exist_ok=True)
    def one(x):
        c,e=x; p='%s%s_%d'%(D,c,E.index(e)); src=PRE+'__attribute__((noinline)) double g(int i) { '+CTX[c]%e+' }\nint main(void) { printf("%.10g", g(1)); printf(" %g", g(1)); return 0; }\n'; e2='(%s).d'%e if False else e
        if ' fs(' in e and not e.endswith('.d'): return c,e,None,[]
        open(p+'.c','w').write(src)
        def go(cc,o):
            r=subprocess.run(cc+['-std=gnu17','-w','-c',p+'.c','-o',o+'.o'],capture_output=True,text=True)
            if r.returncode: return 'REFUSE '+(r.stderr.split('): ')[-1][:70].strip() if cc[0]!='clang' else '')
            subprocess.run(['clang','-no-pie',o+'.o','-o',o],capture_output=True)
            try: r=subprocess.run([o],capture_output=True,text=True,timeout=5)
            except Exception: return 'FAIL'
            return r.stdout if r.returncode==0 else 'CRASH'
        rf=p+'.ref'
        if os.path.exists(rf) and open(rf).read().split('\0')[0]==src: ref=open(rf).read().split('\0')[1]
        else: ref=go(['clang'],p+'c'); open(rf,'w').write(src+'\0'+ref)
        return c,e,ref,[(n,go([S+'bin/'+a.split(':')[0]]+a.split(':')[1:],p+n)) for n,a in arms]
    cnt={}; by={}
    with cf.ThreadPoolExecutor(4) as x:
        for c,e,ref,rs in x.map(one,[(c,e) for e in E for c in CTX]):
            for n,r in rs:
                k='ok' if r==ref else 'accepts' if ref.startswith('REFUSE') else 'refused' if r.startswith('REFUSE') else 'WRONG'
                if r.startswith('REFUSE') and ref.startswith('REFUSE'): k='ok'
                cnt[n,k]=cnt.get((n,k),0)+1
                if k in('WRONG','refused'): by.setdefault((n,e),[]).append('%s:%s>%s'%(c,ref,r))
    for (n,e),v in by.items(): print('%-4s %-50s %s'%(n,e,' '.join(v)[:230]))
    print(cnt)
