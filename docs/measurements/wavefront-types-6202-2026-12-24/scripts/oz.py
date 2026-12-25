import sys,re
R,mode=sys.argv[1:3]
n=0
P=R+'/src/buster/compiler/c_wavefront_type.c'; L=open(P).read().split('\n'); out=[]
for i,l in enumerate(L):
    m=re.match(r'static (?!inline|const |__attribute__|_)[A-Za-z_0-9]+\*? (wf_\w+)\(',l)
    if m and not l.rstrip().endswith(';') and not L[i-1].startswith(('BUSTER_WF_','__attribute__')):
        out.append('__attribute__((minsize))' if mode=='min' else 'BUSTER_WF_COLD_OZ'); n+=1
    if l.startswith('static __attribute__((noinline)) '):
        l=l.replace('__attribute__((noinline))','__attribute__((noinline, minsize))'); n+=1
    out.append(l)
open(P,'w').write('\n'.join(out))
P=R+'/src/buster/compiler/c_wavefront_lower.c'; s=open(P).read()
a="static __attribute__((noinline)) uint32_t wf_type_pointee_size_rare("; assert s.count(a)==1
s=s.replace(a,"static __attribute__((noinline, minsize)) uint32_t wf_type_pointee_size_rare("); open(P,'w').write(s); print(mode,n+1)
