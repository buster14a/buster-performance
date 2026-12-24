#!/usr/bin/env python3
# bival.py DRIVER [LEVEL]: the values of the builtins with an argument of each arithmetic type, against clang's. One program per builtin and place.
import sys,subprocess,os,multiprocessing as mp
drv=sys.argv[1]; level=sys.argv[2] if len(sys.argv)>2 else '-O2'; S='/tmp/claude-0/s/895168080754/scratchpad'; D=S+'/bv'; os.makedirs(D,exist_ok=True)
T={'char':'(char)-5','unsigned char':'200','short':'-300','unsigned short':'40000','int':'70000','unsigned':'3000000000u','long':'0x123456789abL','unsigned long':'0xfedcba9876543210UL','__int128':'((__int128)1 << 70) + 12','_Bool':'1','float':'37.75f','double':'1234.5','long double':'99.25L','enum E':'E1','bits':'9'}
B={'ctz(@)':'int','ctzll(@)':'int','clz(@)':'int','clzll(@)':'int','popcount(@)':'int','popcountl(@)':'int','popcountll(@)':'int','bswap16(@)':'unsigned short','bswap32(@)':'unsigned','bswap64(@)':'unsigned long','floor(@)':'double','ceil(@)':'double',
   'expect(@, 1)':None,'expect(1, @)':'long','rotateleft32(@, 5)':'unsigned','rotateleft64(@, 5)':'unsigned long','rotateright32(3, @)':'unsigned','rotateright64(3, @)':'unsigned long'}
A={'store_n(&c, @, 5)':'char','store_n(&i, @, 5)':'int','store_n(&l, @, 5)':'long','exchange_n(&i, @, 5)':'int','exchange_n(&l, @, 5)':'long','fetch_add(&i, @, 5)':'int','fetch_add(&l, @, 5)':'long','add_fetch(&s, @, 5)':'short','fetch_sub(&l, @, 5)':'long','fetch_xor(&i, @, 5)':'int','fetch_or(&c, @, 5)':'char','fetch_and(&l, @, 5)':'long','sub_fetch(&i, @, 5)':'int'}
def prog(call,ty,t,kind):
    o=['int printf(const char*, ...); enum E { E0, E1 = 77 }; static char c = 3; static short s = 1000; static int i = 5; static long l = 7;']
    v='x.b' if t=='bits' else 'x'; par='struct B x' if t=='bits' else f'{t} x'; pre='struct B { int a : 7; int b : 9; };'
    e=call.replace('@',v); ret='long' if ty is None else ty
    if kind=='a': body=f'long r = 0; __atomic_{e}; return r + c + s * 3 + i * 5 + l * 7;' if 'store' in e else f'long r = __atomic_{e}; return r + c + s * 3L + i * 5L + l * 7;'; ret='long'
    else: body=f'return __builtin_{e};'
    o+=[pre,f'__attribute__((noinline)) {ret} f({par}) {{ {body} }}']
    arg='(struct B){ 1, 9 }' if t=='bits' else f'({t})({T[t]})'
    fmt='%.17g' if ret=='double' else '%ld'; o.append(f'int main(void) {{ printf("{fmt}\\n", {"" if ret=="double" else "(long)"}f({arg})); return 0; }}')
    return '\n'.join(o)
def work(x):
    call,ty,t,kind=x; p=f'{D}/{os.getpid()}'; open(p+'.c','w').write(prog(call,ty,t,kind)); out=[]
    r=subprocess.run(['clang','-w','-O1',p+'.c','-o',p+'.ref','-lm'],capture_output=True,text=True)
    if r.returncode: return (call,t,'clang refuses '+r.stderr.split('\n')[0][-100:],'','')
    ref=subprocess.run([p+'.ref'],capture_output=True,text=True).stdout.strip()
    r=subprocess.run([drv,'-c','-w',p+'.c','-o',p+'.o']+([level] if level!='cc' else []),capture_output=True,text=True)
    if r.returncode: return (call,t,'refused '+r.stderr.split('): ')[-1].strip()[:90] if r.returncode>0 else f'crash {r.returncode}',ref,'')
    r=subprocess.run(['clang',p+'.o','-o',p+'.out','-lm'],capture_output=True,text=True)
    if r.returncode: return (call,t,'link '+r.stderr[-90:],ref,'')
    got=subprocess.run([p+'.out'],capture_output=True,text=True).stdout.strip()
    return (call,t,'ok' if got==ref else 'WRONG',ref,got)
if __name__=='__main__':
    todo=[(c,ty,t,'b') for c,ty in B.items() for t in T]+[(c,ty,t,'a') for c,ty in A.items() for t in T]
    with mp.Pool(4) as pool: res=pool.map(work,todo,chunksize=4)
    print(len(res),'programs,',sum(r[2]=='ok' for r in res),'right'); by={}
    for r in res:
        if r[2]!='ok' and not r[2].startswith('clang'): by.setdefault((r[0],r[2]),[]).append(f'{r[1]}: {r[3]} not {r[4]}' if r[2]=='WRONG' else r[1])
    for k,v in sorted(by.items()): print(k[1],k[0],'|','; '.join(v)[:260])
