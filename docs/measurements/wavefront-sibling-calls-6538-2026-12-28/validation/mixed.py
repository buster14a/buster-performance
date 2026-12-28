# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Generate mixed SysV calls to an external reference, including indirect target / argument overlap."""
import random

r = random.Random(6538)
types = ['int', 'long', 'unsigned', 'signed char', 'short', 'float', 'double']
target = open('targets.c','w')
wrappers = open('wrappers.c','w')
main = []
for k in range(160):
    n = 1 + (k*11)%36
    ts = r.choices(types, k=n)
    if k % 5 == 1: ts = r.choices(types[-2:],k=n)
    if k % 5 == 2: ts = r.choices(types[:5],k=n)
    order = r.sample(range(n),n)
    decl = ','.join(f'{t} v{i}' for i,t in enumerate(ts))
    params = ','.join(f'{ts[i]} v{i}' for i in order)
    args = ','.join(f'v{i}' for i in order)
    expr = '0ul' + ''.join(f' + (unsigned long)(long)v{i} * {r.randrange(1,1<<31)}ul' for i in order)
    call = ','.join(str((i*7+1)*(-1 if i%2 else 1)) for i in range(n))
    use = ','.join(call.split(',')[i] for i in order)
    print(f'unsigned long t{k}({params}){{return {expr};}}',file=target)
    for f in (target,wrappers):
        print(f'typedef unsigned long (*fn{k})({params});',file=f)
    print(f'unsigned long t{k}({params});',file=wrappers)
    for indirect in range(2):
        name = f'w{k}_{indirect}'
        optional = f'fn{k} p, ' if indirect else ''
        head = f'unsigned long {name}({optional}{decl})'
        print(head+';',file=target)
        print(head+'{return '+('p' if indirect else f't{k}')+f'({args});}}',file=wrappers)
        main.append(f'if ({name}('+ (f't{k},' if indirect else '')+call+f') != t{k}({use})) {{ ++bad; puts("{name}"); }}')
print('#include <stdio.h>\nint main(void){ int bad=0;',*main,'printf("mismatches %d of 320\\n",bad); return !!bad;}',sep='\n',file=target)
