import random,subprocess,sys,os
S='/tmp/claude-0/s/675215106676/scratchpad/'; W=S+'ixf/'; os.makedirs(W,exist_ok=True)
ARMS={'main':[S+'bin/main'],'h3':[S+'bin/h3'],'opt':[S+'bin/buster-wf-opt','-O2'],'optmain':[S+'bin/opt-main','-O2']}
PRE='''extern int printf(const char*, ...);
typedef struct { int k; short h; int m[8]; } S; typedef float V4 __attribute__((vector_size(16))); typedef int VI __attribute__((vector_size(16)));
int a[8] = {3, 1, 4, 1, 5, 9, 2, 6}, b[8] = {7, 0, 5, 2, 6, 1, 3, 4}; long la[8] = {30, 11, -4, 15, 9, 26, 5, 35}; short sa[8] = {-3, 8, 9, -7, 9, 3, 2, 3}; unsigned char uc[8] = {200, 7, 1, 0, 3, 5, 2, 6};
double da[8] = {1.5, 2.5, 3, 4, 5, 6, 7.25, 8}; __int128 ia[8] = {1, 2, 3, 4, 5, 6, 7, 8}; long double ld[8] = {8, 7, 6, 5, 4, 3, 2, 1}; int m2[8][8]; S sa2[12]; int* pp[8]; VI vi[10];
struct { unsigned f : 3; int g : 4; } bf = {5, 3}; int cnt;
int call(int x) { cnt += x; return x ^ 1; } long lcall(long x) { return x + 3; } int* pa(int x) { cnt += 3; return x & 1 ? a : b; } S* ps(int x) { return sa2 + (x & 3); } __int128* pi(void) { return ia; } double* pd(int x) { return da + (x & 1); }
'''
def gen(R,n):
    def idx(d):
        k=R.random(); e=ie(d)
        if k<.12: return '%d'%R.randint(0,7)
        if k<.2: return R.choice(['(i & 7)','bf.f','(j & 7)','(r & 7)','(u & 7u)','(sh & 7)','(l & 7)'])
        return '('+R.choice(['','(long)','(unsigned char)','(short)','(unsigned)','(__int128)'] if R.random()<.3 else [''])+'('+e+') & 7)'
    def ptr(d):
        c=['a','b','q','loc','la','sa','uc','lp','(a + 0)','pp[%s]'%idx(0)]
        if d>0: c+=['pa(%s)'%ie(d-1),'m2[%s]'%idx(d-1),'%s[m2]'%idx(d-1),'sa2[%s].m'%idx(d-1),'%s[sa2].m'%idx(d-1),'ps(%s)->m'%ie(d-1),'%s[pp]'%idx(d-1),'(%s ? a : b)'%ie(d-1),'(%s, q)'%ie(d-1),'(int*)&%s[vi]'%idx(d-1)]*1
        return R.choice(c)
    def sub(d):
        p=ptr(d); x=idx(d)
        if p.startswith('(int*)'): p='('+p+')'
        return x+'['+p+']' if R.random()<.6 else p+'['+x+']'
    def ie(d):
        k=R.random()
        if d<=0: return R.choice(['i','j','r','l','u','sh','bf.g','3','1','a[i]','i[b]','bf.f','loc[2]'])
        if k<.5: return sub(d-1)
        if k<.62: return 'call(%s)'%ie(d-1)
        if k<.66: return '(int)lcall(%s)'%ie(d-1)
        if k<.72: x=idx(d-1); return R.choice(['(int)%s[da]','(int)%s[ld]','(int)%s[ia]','%s[sa2].k','(int)%s[pi()]','(int)%s[pd(i)]','%s[sa2].h','(int)sizeof(%s[sa])'])%x
        if k<.75: x=idx(d-1); return '(int)'+R.choice(['pi()[%s]','ia[%s]','pd(j)[%s]','ld[%s]'])%x
        if k<.80: return '(%s ? %s : %s)'%(ie(d-1),ie(d-1),ie(d-1))
        if k<.83: return '*&'+sub(d-1)
        if k<.85: return '(%s && %s)'%(ie(d-1),ie(d-1))
        return '(%s %s %s)'%(ie(d-1),R.choice(['+','-','*','^','&','|','<','==']),ie(d-1))
    L=[PRE]; names=[]
    for f in range(n):
        body=[]
        for s in range(R.randint(1,4)):
            t=R.random()
            if t<.6: body.append('    h = h * 31 + (long)(%s);'%ie(R.randint(1,4)))
            elif t<.75: body.append('    %s[loc] %s %s; h += loc[%d];'%(idx(2),R.choice(['=','+=','^=','-=']),ie(2),R.randint(0,7)))
            elif t<.82: body.append('    h += %s[loc]%s; h += loc[%d];'%(idx(2),R.choice(['++','--']),R.randint(0,7)))
            elif t<.88: body.append('    { S t = %s[%s]; h += t.k + t.m[2]; }'%(idx(2),R.choice(['sa2','ps(%s)'%ie(1)])))
            elif t<.94: body.append('    { __auto_type t = %s; h += (long)(t * 2) + sizeof t; }'%sub(2))
            else: body.append('    if (%s) h ^= %d; else h += 3;'%(sub(2),R.randint(1,99)))
        L.append('long f%d(int i, int j, long l, unsigned u, short sh, int* q)\n{\n    int loc[8] = {2, 7, 1, 8, 2, 8, 1, 8}; int* lp = loc; int r = i * 3 + j; long h = 0;\n%s\n    return h + cnt;\n}'%(f,'\n'.join(body)))
    L.append('int main(void)\n{\n    for (int x = 0; x < 64; x++) { m2[x / 8][x %% 8] = x * 7 %% 23; sa2[x / 8].m[x %% 8] = x * 5 %% 17; sa2[x / 8].k = x %% 11; sa2[x / 8].h = -x; pp[x / 8] = x & 8 ? a : b; ((int*)vi)[x %% 32] = x %% 13; }\n%s\n    return 0;\n}'%'\n'.join('    printf("%d %%ld\\n", f%d(1, 2, 3, 4, 5, a)); printf("%d %%ld\\n", f%d(6, -3, -2, 9, -1, b));'%(f,f,f,f) for f in range(n)))
    return '\n'.join(L)
def run(cc,src,o):
    x=subprocess.run(cc+['-std=gnu17','-w','-c',src,'-o',o+'.o'],capture_output=True,text=True)
    if x.returncode: return 'REFUSE '+x.stderr[-160:]
    subprocess.run(['clang','-no-pie',o+'.o','-o',o+'.x'],check=True)
    try: y=subprocess.run([o+'.x'],capture_output=True,text=True,timeout=10)
    except subprocess.TimeoutExpired: return 'TIMEOUT'
    return y.stdout+('CRASH %d'%y.returncode if y.returncode else '')
for seed in range(int(sys.argv[1]),int(sys.argv[2])):
    src=W+'%d.c'%seed; open(src,'w').write(gen(random.Random(seed),int(sys.argv[4]) if len(sys.argv)>4 else 30))
    ref=run(['clang','-O0','-fwrapv'],src,W+'c%d'%seed); out=[]
    for a in sys.argv[3].split(','):
        r=run(ARMS[a],src,W+a+str(seed))
        out.append(a+':'+('ok' if r==ref else r[:200] if r.startswith('REFUSE') else 'WRONG %d %s'%(sum(1 for x,y in zip(ref.split('\n'),r.split('\n')) if x!=y),next((x for x,y in zip(ref.split('\n'),r.split('\n')) if x!=y),''))))
    print(seed,'|',' | '.join(out),'' if len(ref)>50 else 'REF '+ref[:200])
