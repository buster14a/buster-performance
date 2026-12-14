import re, subprocess as sp
from pathlib import Path
def call(*args):
    sp.run(args,check=True)
def out(*args):
    return sp.check_output(args,text=True)
names=re.findall(r'\b(k_\w+)\(', Path('kernels.h').read_text())
assert len(names)==25
s=Path('short.c').read_text()
s=s[:s.index('    const int all', s.index('int main('))] if '    const int all' in s[s.index('int main('):] else s
a=s.index('static uint64_t run_')
decl=''.join(f'extern __typeof__({n}) {v}_{n};\n' for v in ['scalar','group','early'] for n in names)
decl+='typedef struct {\n'+''.join(f'    __typeof__(&{n}) {n};\n' for n in names)+'} Functions;\n'
decl+='static const Functions variants[] = {\n'+''.join('    {'+', '.join(v+'_'+n for n in names)+'},\n' for v in ['scalar','group','early'])+'};\nstatic const Functions *active;\n'
decl+=''.join(f'#define {n} active->{n}\n' for n in names)
s=s[:a]+decl+s[a:]
i=s.index('    aos = buffer',s.index('int main('))
s=s[:s.index('\n',i)+1]+'''    if (argc != 2) return 2;
    int verify = strcmp(argv[1],"verify") == 0;
    unsigned pad = verify ? 0 : (unsigned)atoi(argv[1]);
    const size_t small[] = {0,1,2,3,4,7};
    for (unsigned round=0; round<(verify ? 1u : 6u); ++round) {
        for (unsigned index=0; index<sizeof(kernels)/sizeof(*kernels); ++index) {
            const Kernel *k = &kernels[index];
            for (unsigned t=0; t<sizeof(small)/sizeof(*small); ++t) {
                n = small[t];
                for (unsigned order=0; order<3; ++order) {
                    unsigned side=(round+t+index+pad/16+order)%3;
                    active=&variants[side];
                    initialize();
                    uint64_t h=0xcbf29ce484222325ull;
                    for (int r=0; r<3; ++r) {
                        uint64_t value=k->run();
                        h=digest_bytes(h,&value,sizeof(value));
                    }
                    h=digest_all(h);
                    initialize();
                    uint64_t reps = verify ? 1 : !strcmp(k->name,"matmul_f32") ? 16384 : 262144;
                    for(unsigned r=0;r<128;++r) k->run();
                    double elapsed=time_reps(k,reps);
                    printf("%s %u %s %zu %llu %.9f %016llx\\n",side == 2 ? "early" : side ? "group" : "scalar",round,k->name,n,(unsigned long long)reps,elapsed,(unsigned long long)h);
                }
            }
        }
    }
    return 0;
}
'''
Path('matched.c').write_text(s)
call('clang','-O2','-c','matched.c','-o','matched.o')
for mode in ['scalar','group','early']:
 for n in names:
    local=f'{mode}-{n}.local.o'
    call('objcopy','--keep-global-symbol='+n,mode+'.o',local)
    call('objcopy','--redefine-sym',n+'='+mode+'_'+n,local,f'{mode}-{n}.o')
for pad in [0,16,32,48]:
 objs=[]
 for n in names:
  for mode in ['scalar','group','early']:
   symbol=mode+'_'+n; o=f'{mode}-{n}.o'
   offset=next(int(l.split()[0],16) for l in out('nm','-n',o).splitlines() if l.split()[-1]==symbol)
   gap=(pad-offset)%64
   p=f'pad-{gap}'
   if not Path(p+'.o').exists():
    Path(p+'.s').write_text(f'.text\n.p2align 6\n.fill {gap},1,0x90\n.section .note.GNU-stack,"",@progbits\n')
    call('clang','-c',p+'.s','-o',p+'.o')
   objs.extend([p+'.o',o])
 exe=f'bench-{pad}'
 call('clang','-no-pie','matched.o',*objs,'-lm','-o',exe)
 symbols=[l for l in out('nm','-n',exe).splitlines() if re.search(r'\b(?:scalar|group|early)_k_\w+$',l)]
 assert len(symbols)==75 and all(int(l.split()[0],16)%64==pad for l in symbols)
 Path(f'receipts/{pad}.address').write_text('\n'.join(symbols)+'\n')
 Path(f'receipts/{pad}.verify').write_text(out('./'+exe,'verify'))
