#!/usr/bin/env python3
# attrgen.py MAIN NEW: each attribute in each kind of local declaration: fallback on both, and what the program returns against clang and buster-cc
import subprocess,sys,os,collections
from concurrent.futures import ThreadPoolExecutor
M,N=sys.argv[1:3]
AT=['aligned(32)','aligned','packed','mode(DI)','mode(QI)','vector_size(16)','cleanup(cl)','section(".mysec")','alias("gv")','weak','weakref','used','unused','retain','visibility("hidden")','visibility("default")','noreturn','returns_twice','cold','hot','noinline','always_inline','noipa','optnone','flatten','const','pure','malloc','nonnull','nonnull(1)','format(printf,1,2)','deprecated','deprecated("x")','unavailable','warn_unused_result','may_alias','transparent_union','common','nocommon','tls_model("initial-exec")','ms_abi','sysv_abi','ms_struct','gcc_struct','constructor','destructor','ifunc("r")','naked','interrupt','target("avx2")','target("sse4.2")','no_instrument_function','no_sanitize("address")','no_sanitize_address','artificial','leaf','nothrow','sentinel','alloc_size(1)','alloc_align(1)','assume_aligned(16)','returns_nonnull','uninitialized','nonstring','fallthrough','overloadable','regparm(3)','stdcall','fastcall','cdecl','preserve_most','preserve_all','preserve_none','vectorcall','ext_vector_type(4)','noescape','counted_by(x)','designated_init','warn_unused','annotate("a")','enable_if(1,"")','no_split_stack','stack_protect','zero_call_used_regs("all")','patchable_function_entry(2,1)','no_caller_saved_registers','symver("a@b")','access(read_only,1)','scalar_storage_order("big-endian")','unknown_one','minsize','noclone','no_reorder','externally_visible','assume(1)','musttail','loader_uninitialized','selectany','model("large")','strict_flex_array(3)','no_stack_protector']
PL={'var':'int v ATT = 7; char c ATT = 3; return R(v) + R(c) + v + c;','front':'ATT long v = 7; return R(v) + v;','ptr':'int *ATT p = &gv; return R(p) + R(*p) + (int)*p;','ptr2':'int * p ATT = &gv; return R(p) + R(*p) + (int)*p;','arr':'short a[3] ATT = { 1, 2, 3 }; return R(a) + a[1];','static':'static int s ATT = 4; s += 1; return R(s) + s;','fn':'extern int ef(int) ATT; return ef(5);','fn2':'ATT extern int ef(int); return ef(6) + 1;','fnptr':'int (*f)(int) ATT = ef0; return R(f) + f(2);','fnptr2':'int (ATT *f)(int) = ef0; return R(f) + f(2);','typedef':'typedef int T ATT; T v = 3; T w[2] = { 1, 2 }; return R(v) + R(w) + (int)v + (int)w[1];','extern':'extern int gv ATT; return R(gv) + gv;','struct':'struct ATT L { char c; long l; }; struct L s = { 1, 2 }; return R(s) + s.c + (int)s.l;','struct2':'struct { char c; long l; } ATT s = { 1, 2 }; return R(s) + s.c + (int)s.l;','member':'struct { char c; long l ATT; } s = { 1, 2 }; return R(s) + s.c + (int)s.l;','enum':'enum ATT E { EA = 3 }; enum E e = EA; return R(e) + e;','cast':'return (int)sizeof(int ATT) + R(gv);','union':'union ATT { int i; char c; } u = { 5 }; return R(u) + u.i;','for':'int z = 0; for (int i ATT = 0; i < 3; i++) z += i; return z;'}
PRE='#define R(x) (int)(sizeof(x) * 100 + _Alignof(__typeof__(x)) * 10000 + ((unsigned long)&(x) % _Alignof(__typeof__(x))))\nextern int gv; int ef0(int); static int cln; static void cl(void *p) { cln++; }\n'
open('/dev/shm/at.aux.c','w').write('int gv = 11; int ef0(int x) { return x * 3; } int ef(int x) { return x + 40; } __attribute__((weak)) int xx; int f(void); int printf(const char *, ...); int main(void) { printf("%d\\n", f()); return 0; }\n'); subprocess.run(['clang','-c','/dev/shm/at.aux.c','-o','/dev/shm/at.aux.o'],check=True)
def one(t):
    i,(a,p)=t; n='/dev/shm/at.%d'%i; open(n+'.c','w').write(PRE+'int f(void) { '+PL[p].replace('ATT','__attribute__((%s))'%a)+' }\n'); r={}
    for k,c in (('clang',['clang','-O0','-w']),('cc',[N+'/buster-cc','-w']),('mo2',[M+'/buster-opt','-O2','-w','--opt-report']),('no2',[N+'/buster-opt','-O2','-w','--opt-report']),('no1',[N+'/buster-opt','-O1','-w','--opt-report'])):
        x=subprocess.run([*c,'-c',n+'.c','-o',n+'.o'],capture_output=True,text=True); fb="takes -O0's code" in x.stderr
        if x.returncode: r[k]=('refused',x.stderr.split('error: ')[-1].split('\n')[0][:70],False); continue
        l=subprocess.run(['clang','-w',n+'.o','/dev/shm/at.aux.o','-o',n],capture_output=True,text=True)
        v=subprocess.run([n],capture_output=True,text=True).stdout.strip() if l.returncode==0 else 'link'; r[k]=('ok',v,fb)
    for e in('.c','.o',''):
        if os.path.exists(n+e): os.unlink(n+e)
    return a,p,r
c=collections.Counter(); less=collections.defaultdict(list)
with ThreadPoolExecutor(4) as ex:
    for a,p,r in ex.map(one,enumerate([(a,p) for a in AT for p in PL])):
        c['cells']+=1
        if r['mo2'][2] and not r['no2'][2]: less[a].append(p); c['no longer falls back']+=1
        if r['no2'][2] and not r['mo2'][2]: print('MORE',a,p,r['no2'],r['mo2']); c['more fall back']+=1
        for k in('no2','no1'):
            if r[k][:2]!=r['cc'][:2]: c[k+' unlike cc']+=1; print('UNLIKE CC',k,a,'|',p,'|',r[k],r['cc'],'clang',r['clang'][:2],'main',r['mo2'][:2])
        if r['cc'][0]=='ok' and r['clang'][0]=='ok' and r['cc'][1]!=r['clang'][1]: c['cc unlike clang']+=1; print('  cc/clang',a,'|',p,'|',r['cc'],r['clang'][:2]) if c['cc unlike clang']<12 else None
print(dict(c)); 
for a in less: print('no longer:',a,less[a])
