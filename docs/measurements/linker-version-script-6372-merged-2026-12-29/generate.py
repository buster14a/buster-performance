# Writes 24 assembler files of 10,000 names each; `clang -c a$i.s -o a$i.s.o` makes the objects that generated.sh links.
import random
r=random.Random(6480); w=['tensorflow','Eigen','absl','xla','mlir','llvm','stream_executor','internal','Tensor','Evaluator','Op','perftools','gputools','google','protobuf','kernel','Impl','lite']
for f in range(24):
    o=open(f'a{f}.s','w'); o.write('.text\n')
    for k in range(10000):
        n='_ZN'+''.join(f'{len(x)}{x}' for x in (r.choice(w) for _ in range(r.randint(3,12))))+f'E{f}_{k}'
        o.write(f'.globl {n}\n.type {n},@function\n{n}:ret\n.size {n},1\n')
