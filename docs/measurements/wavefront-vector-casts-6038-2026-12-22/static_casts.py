import subprocess,sys
pre='typedef int V2i __attribute__((vector_size(8)));typedef int V4i __attribute__((vector_size(16)));typedef short V2s __attribute__((vector_size(4)));typedef char V32c __attribute__((vector_size(32)));typedef long long V1l __attribute__((vector_size(8)));struct s{int a;V2i v;int b;};struct o{struct s i[2];};struct p{long long a;};int x;\n'
vals={'int':'(V2i)5','i128':'(V2i)(__int128)5','char':"(V2i)(char)1",'double':'(V2i)1.5','float':'(V2i)1.5f','ldouble':'(V2i)1.5L','fsum':'(V2i)(1.0+2)','ptr':'(V2i)(void*)0','addr':'(V2i)&x','str':'(V2i)"a"','bool':'(V2i)(_Bool)1','vec16':'(V2i)(V4i){1,2,3,4}','vec4':'(V2i)(V2s)5','vecok':'(V2i)(V2s)5LL','chain4':'(V2i)(V4i)5LL','intvec':'(V2i)(long long)(V4i)(__int128)5','paren':'((V2i)5)','plain':'5LL','other':'(V4i)(__int128)5','other32':'(V2s)5','neg':'-(V2i)5','sum':'(V2i)5LL+(V2i)5',
'neg1':'-(V2i)5LL','plus1':'(V2i)5LL+3','add1':'(V2i)5LL+(V2i)5LL','sub':'(V2i)(((V2i)5LL)[0]+1LL)','inner':'(V2i)(long long)(V2i)5LL','not':'~(V2i)5LL','cond':'1?(V2i)5LL:(V2i)3LL','parenadd':'((V2i)5LL)+(V2i)3LL','comma':'(V2i)(1,5LL)','lit':'(V2i)(V2i){1,2}','OKparen':'(V2i)(((V2i)((5LL))))','OKext':'__extension__(V2i)5LL','OKsize':'(V2i)sizeof((V2i)5LL)','OKv1':'(V2i)(V1l)5LL','OKll':'(V2i)5LL','OKul':'(V2i)5ul','OKcast':'(V2i)(long)5','OKdbl':'(V2i)(long long)1.5','OKsum':'(V2i)(5LL+3)','OKsz':'(V2i)sizeof(int)','OKvv':'(V2i)(V2i)5LL','OKcond':'(V2i)(1?5LL:3)','OKunary':'(V2i)-5LL','OKaddr':'(V2i)(long)&x','OKneg':'(V2i)~0ull'}
pl={'file':'V2i g=%s;','static':'V2i f(void){static V2i g=%s;return g;}','array':'V2i g[2]={%s};','desig':'V2i g[3]={[1]=%s};','member':'struct s g={1,%s,2};','nested':'struct o g={{{1,{2,3},4},{5,%s,6}}};','smember':'int f(void){static struct s g={.v=%s};return g.v[0];}','thread':'_Thread_local V2i g=%s;','lit':'struct s*g=&(struct s){1,%s,2};','auto':'V2i f(void){V2i g=%s;return g;}','autom':'struct s f(void){struct s g={1,%s,2};return g;}'}
D=sys.argv[1]
def c(cmd,o):
    r=subprocess.run(cmd+['-w','-c','n.c','-o',o],capture_output=True,text=True); return r.returncode==0
def data(o):
    r=subprocess.run('objcopy -O binary -j .data -j .tdata %s o.bin 2>/dev/null; xxd -p o.bin | tr -d "\\n"'%o,shell=True,capture_output=True,text=True).stdout; return r.rstrip('0')
bad={}
for v,e in vals.items():
    for p,t in pl.items():
        open('n.c','w').write(pre+t%e+'\n')
        k,g,o=c(['clang'],'k.o'),c(['gcc'],'g.o'),c([D],'u.o')
        note=''
        if k and o and p not in('auto','autom') and data('k.o')!=data('u.o'): note=f'DATA {data("k.o")} {data("u.o")}'
        if k!=o or note: bad.setdefault((v,e),[]).append(f'{p}:clang={int(k)}gcc={int(g)}ours={int(o)}{note}')
for k,x in bad.items(): print(k,' '.join(x))
