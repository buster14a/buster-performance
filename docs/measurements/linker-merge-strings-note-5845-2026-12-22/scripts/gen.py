import random
random.seed(5845)
N=512
for i in range(N):
    o=['#include <stdio.h>','extern int sink(const char*,int);']
    for f in range(24):
        o.append(f'int f{i}_{f}(int x){{')
        for k in range(4):
            shared = random.random()<.5
            n = random.randrange(3000) if shared else i*1000+f*10+k
            o.append(f'  if (x == {k}) return sink("{"shared diagnostic" if shared else "unit literal"} {n}: value %d out of range", x);')
        o.append('  return x*3; }')
    open(f'u{i}.c','w').write('\n'.join(o)+'\n')
m=''.join(f'int f{i}_0(int);' for i in range(N))
open('m.c','w').write('#include <stdio.h>\nint sink(const char*s,int x){return s[0]+x;}\n'+m+'int main(void){int t=0;'+''.join(f't+=f{i}_0({i%5});' for i in range(N))+'printf("%d\\n",t);return 0;}\n')
