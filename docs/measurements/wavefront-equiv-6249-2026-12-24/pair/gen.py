# gen.py SEED COUNT DIR: random kernels of AVX-512 intrinsics, each with a variant that has one change. a.c has the first ones, b.c the variants,
# run.c calls both on many inputs and says which differ
import random, sys, copy
seed,count,out=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3]
R=random.Random(seed)
B=['8','16','32','64']
def ty(w): return {'8':'__mmask64','16':'__mmask32','32':'__mmask16','64':'__mmask8'}[w]
# a statement: (kind, op, width, operand indices, constant). Values: z vectors, k masks (as uint64_t), s scalars
def vec(r,nz,nk,ns):
    kind=r.choice(['zip']*6+['cmp']*4+['blend']*3+['maskz']*2+['perm']*3+['imm']*3+['shift1']*2+['shiftv']*2+['tern']*2+['two']*2+['align']+['unary']*2+['set1']*2+['kop']*3+['kscalar']*2+['compress','expand','test','movepi','movm','pack','unpack','lane','cvt','mload','rot','fshift','madd','minmax','minmax'])
    w=r.choice(B); z=lambda:r.randrange(nz); k=lambda:r.randrange(nk); s=lambda:r.randrange(ns); c=r.randrange(256)
    return [kind,r.randrange(1000),w,[z(),z(),z(),k(),k(),s()],c]
def text(st,nz,nk,ns):
    kind,op,w,(a,b,c,k,l,s),imm=st; i=int(w); u='epu'+w; e='epi'+w; M=f"({ty(w)})k[{k}]"
    pick=lambda xs: xs[op%len(xs)]
    A,Bz,C=f"z[{a}]",f"z[{b}]",f"z[{c}]"
    if kind=='zip': 
        f=pick(['add','sub','adds','subs','and','or','xor','andnot','avg','mullo'])
        if f in('adds','subs'): return 'z',f"_mm512_{f}_{pick(['epi8','epu8','epi16','epu16'])}({A},{Bz})"
        if f in('and','or','xor','andnot'): return 'z',f"_mm512_{f}_si512({A},{Bz})"
        if f=='avg': return 'z',f"_mm512_avg_{pick(['epu8','epu16'])}({A},{Bz})"
        if f=='mullo': return 'z',f"_mm512_mullo_{pick(['epi16','epi32'])}({A},{Bz})"
        return 'z',f"_mm512_{f}_{e}({A},{Bz})"
    if kind=='minmax': return 'z',f"_mm512_{pick(['min','max'])}_{pick([e,u])}({A},{Bz})"
    if kind=='madd': return 'z',pick([f"_mm512_maddubs_epi16({A},{Bz})",f"_mm512_madd_epi16({A},{Bz})",f"_mm512_sad_epu8({A},{Bz})"])
    if kind=='cmp': return 'k',f"_mm512_cmp{pick(['eq','lt','le','gt','ge','neq'])}_{pick([e,u])}_mask({A},{Bz})"
    if kind=='test': return 'k',f"_mm512_{pick(['test','testn'])}_{e}_mask({A},{Bz})"
    if kind=='blend': return 'z',f"_mm512_mask_blend_{e}({M},{A},{Bz})"
    if kind=='maskz': return 'z',pick([f"_mm512_maskz_mov_{e}({M},{A})",f"_mm512_mask_add_{e}({A},{M},{Bz},{C})",f"_mm512_maskz_sub_{e}({M},{A},{Bz})"])
    if kind=='perm': return 'z',f"_mm512_permutexvar_{e}({A},{Bz})" if op%3 else f"_mm512_shuffle_epi8({A},{Bz})"
    if kind=='two': return 'z',f"_mm512_permutex2var_{pick(['epi32','epi64','epi16'])}({A},{Bz},{C})"
    if kind=='imm': return 'z',pick([f"_mm512_shuffle_epi32({A},{imm})",f"_mm512_shufflelo_epi16({A},{imm})",f"_mm512_shufflehi_epi16({A},{imm})",f"_mm512_permutex_epi64({A},{imm})",f"_mm512_shuffle_i64x2({A},{Bz},{imm})",f"_mm512_bslli_epi128({A},{imm%17})",f"_mm512_bsrli_epi128({A},{imm%17})"])
    if kind=='align': return 'z',pick([f"_mm512_alignr_epi8({A},{Bz},{imm%33})",f"_mm512_alignr_epi32({A},{Bz},{imm%16})",f"_mm512_alignr_epi64({A},{Bz},{imm%8})"])
    if kind=='shift1': 
        x=pick(['epi16','epi32','epi64']); return 'z',f"_mm512_{pick(['slli','srli','srai'])}_{x}({A},{imm%70})"
    if kind=='shiftv': x=pick(['epi16','epi32','epi64']); return 'z',f"_mm512_{pick(['sllv','srlv','srav'])}_{x}({A},{Bz})"
    if kind=='rot': x=pick(['epi32','epi64']); return 'z',pick([f"_mm512_rolv_{x}({A},{Bz})",f"_mm512_rorv_{x}({A},{Bz})",f"_mm512_rol_{x}({A},{imm%32})"])
    if kind=='fshift': x=pick(['epi16','epi32','epi64']); return 'z',pick([f"_mm512_shldv_{x}({A},{Bz},{C})",f"_mm512_shrdv_{x}({A},{Bz},{C})",f"_mm512_shldi_{x}({A},{Bz},{imm%64})"])
    if kind=='tern': return 'z',f"_mm512_ternarylogic_epi32({A},{Bz},{C},{imm})"
    if kind=='unary': return 'z',pick([f"_mm512_popcnt_{e}({A})",f"_mm512_abs_{e}({A})",f"_mm512_lzcnt_{pick(['epi32','epi64'])}({A})"])
    if kind=='set1': return 'z',f"_mm512_set1_{e}((int{w}_t)s[{s}])"
    if kind=='kop': 
        n=pick(['&','|','^','&~','+','<<','>>']); return 'k',f"k[{k}] << {imm%64}" if n=='<<' else f"k[{k}] >> {imm%64}" if n=='>>' else f"k[{k}] {n} k[{l}]"
    if kind=='kscalar': return 's',pick([f"(uint64_t)__builtin_popcountll(k[{k}])",f"_tzcnt_u64(k[{k}])",f"_lzcnt_u64(k[{k}])",f"_bzhi_u64(k[{k}],(uint32_t)s[{s}])",f"_blsr_u64(k[{k}])",f"_pext_u64(k[{k}],k[{l}]&0xffff)",f"_pdep_u64(k[{k}],k[{l}]&0xffff)",f"_blsi_u64(k[{k}])",f"_blsmsk_u64(k[{k}])",f"_andn_u64(k[{k}],k[{l}])",f"_bextr2_u64(k[{k}],s[{s}])"])
    if kind=='compress': x=pick(['epi32','epi64']); return 'z',f"_mm512_maskz_compress_{x}(({'__mmask16' if x=='epi32' else '__mmask8'})s[0],{A})"
    if kind=='expand': x=pick(['epi32','epi64']); return 'z',f"_mm512_mask_expand_{x}({A},({'__mmask16' if x=='epi32' else '__mmask8'})s[0],{Bz})"
    if kind=='movepi': return 'k',f"_mm512_movepi{w}_mask({A})"
    if kind=='movm': return 'z',f"_mm512_movm_{e}({M})"
    if kind=='pack': return 'z',f"_mm512_{pick(['packs_epi16','packus_epi16','packs_epi32','packus_epi32'])}({A},{Bz})"
    if kind=='unpack': return 'z',f"_mm512_unpack{pick(['lo','hi'])}_{e}({A},{Bz})"
    if kind=='lane': return 'z',pick([f"_mm512_inserti64x4({A},_mm512_extracti64x4_epi64({Bz},{imm%2}),{imm//2%2})",f"_mm512_inserti32x4({A},_mm512_extracti32x4_epi32({Bz},{imm%4}),{imm//4%4})",f"_mm512_broadcast_i32x4(_mm512_extracti32x4_epi32({A},{imm%4}))"])
    if kind=='cvt': return 'z',pick([f"_mm512_cvtepu8_epi16(_mm512_castsi512_si256({A}))",f"_mm512_cvtepi8_epi16(_mm512_castsi512_si256({A}))",f"_mm512_cvtepu16_epi32(_mm512_castsi512_si256({A}))",f"_mm512_cvtepi32_epi64(_mm512_castsi512_si256({A}))",f"_mm512_zextsi256_si512(_mm512_cvtepi16_epi8({A}))",f"_mm512_zextsi256_si512(_mm512_cvtepi32_epi16({A}))",f"_mm512_zextsi256_si512(_mm512_cvtsepi16_epi8({A}))",f"_mm512_zextsi256_si512(_mm512_cvtusepi16_epi8({A}))"])
    if kind=='mload': return 'z',f"_mm512_{'maskz_loadu_'+e if op%2 else 'mask_loadu_'+e}({'' if op%2 else A+','}{M},p+{imm%64})"
def sizes(sts):
    pass
def body(sts):
    nz,nk,ns=2,1,1; lines=[]
    for st in sts:
        t,e=text([st[0],st[1],st[2],[st[3][0]%nz,st[3][1]%nz,st[3][2]%nz,st[3][3]%nk,st[3][4]%nk,st[3][5]%ns],st[4]],nz,nk,ns)
        if t=='z': lines.append(f"z[{nz}]={e};"); nz+=1
        elif t=='k': lines.append(f"k[{nk}]=(uint64_t)({e});"); nk+=1
        else: lines.append(f"s[{ns}]={e};"); ns+=1
    return lines,nz,nk,ns
def fn(i,sts,end):
    lines,nz,nk,ns=body(sts)
    e,ek=end
    last=nz-1
    tail=[f"_mm512_storeu_si512(o,z[{last}]);",f"_mm512_mask_storeu_epi8(o,k[{nk-1}],z[{last}]);",f"_mm512_mask_storeu_epi32(o,(__mmask16)k[{nk-1}],z[{last}]);",f"_mm512_storeu_si512(o,z[{last}]);_mm512_storeu_si512(o+{ek%64},z[{max(0,last-1)}]);",f"_mm512_storeu_si512(o,z[{last}]);"][e%5]
    return f"uint64_t f{i}(uint8_t* o,const uint8_t* p,uint64_t m,uint64_t n){{__m512i z[{nz}];uint64_t k[{nk}],s[{ns}];z[0]=_mm512_loadu_si512(p);z[1]=_mm512_loadu_si512(p+64);k[0]=m;s[0]=n;{''.join(lines)}{tail}return k[{nk-1}]^s[{ns-1}];}}"
def change(sts,end):
    sts=copy.deepcopy(sts); x=R.randrange(len(sts)+1)
    if x==len(sts): return sts,(end[0]+R.randrange(1,5),end[1]) if R.random()<.5 else (end[0],end[1]+1)
    st=sts[x]; how=R.choice(['op','op','width','operand','operand','imm','imm','kind','swap'])
    if how=='op': st[1]+=1+R.randrange(9)
    elif how=='width': st[2]=R.choice([w for w in B if w!=st[2]])
    elif how=='operand': j=R.randrange(6); st[3][j]+=1+R.randrange(3)
    elif how=='imm': st[4]=(st[4]+R.choice([1,2,4,8,16,32,64,128]))%256
    elif how=='swap': st[3][0],st[3][1]=st[3][1],st[3][0]
    else: sts[x]=vec(R,4,3,3)
    return sts,end
a=[];b=[]
for i in range(count):
    sts=[vec(R,4,3,3) for _ in range(R.randrange(1,6))]; end=(R.randrange(5),R.randrange(64))
    a.append(fn(i,sts,end)); s2,e2=change(sts,end); b.append(fn(i,s2,e2))
head="#include <immintrin.h>\n#include <stdint.h>\n"
open(out+"/a.c","w").write(head+"\n".join(a)+"\n"); open(out+"/b.c","w").write(head+"\n".join(b)+"\n")
open(out+"/run.c","w").write('''#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint64_t F(uint8_t*,const uint8_t*,uint64_t,uint64_t);
'''+"".join(f"F f{i},g{i};" for i in range(count))+"\nstatic F* const a[]={"+",".join(f"f{i}" for i in range(count))+"};static F* const b[]={"+",".join(f"g{i}" for i in range(count))+'''};
static uint64_t x=88172645463325252u; static uint64_t r(void){x^=x<<13;x^=x>>7;x^=x<<17;return x;}
static uint64_t some(void){static const uint64_t v[]={0,1,2,0xff,0x8000000000000000u,~0ull,0x7f7f7f7f7f7f7f7fu,0x8080808080808080u,0xffff,0xffffffff,0x0101010101010101u,63,64,65,0x5555555555555555u};unsigned h=r()%8;return h<3?r():h<5?v[r()%15]:h==5?r()&r()&r():h==6?1ull<<r()%64:r()%130;}
int main(int c,char**v){int rounds=c>1?atoi(v[1]):20000;static uint8_t in[256],m1[512],m2[512];
for(unsigned f=0;f<sizeof a/sizeof a[0];f++){int d=0;for(int i=0;i<rounds&&!d;i++){for(int j=0;j<256;j+=8){uint64_t w=some();if(r()%4==0){w=(uint8_t)w*0x0101010101010101u;}memcpy(in+j,&w,8);}
uint64_t m=some(),n=some();int over=r()%4==0;unsigned at=over?r()%192:320;for(int j=0;j<512;j++)m1[j]=m2[j]=(uint8_t)r();memcpy(m1+100,in,192);memcpy(m2+100,in,192);
uint64_t y=a[f](m1+(over?at+36:at),m1+100,m,n),z=b[f](m2+(over?at+36:at),m2+100,m,n);d=y!=z||memcmp(m1,m2,512)!=0;}printf("f%u %s\\n",f,d?"differ":"same");}return 0;}
''')
