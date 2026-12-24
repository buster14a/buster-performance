#!/usr/bin/env python3
# fargen.py KIND N LAYOUT: N declarations that change between N calls to helpers at a distant mark
import sys
kind,n,layout=sys.argv[1],int(sys.argv[2]),sys.argv[3]
o=[]
one=layout=='one'
def helper(k): return f'static inline __attribute__((always_inline)) int h{k}(int x) {{ return x * 3 + {k}; }}'
if one: o.append(helper(0))
elif layout=='first': o+= [helper(k) for k in range(n)]
elif layout=='last': o+= [f'static inline __attribute__((always_inline)) int h{k}(int x);' for k in range(n)]
for k in range(n):
    h='h0' if one else f'h{k}'
    if kind=='struct': o.append(f'struct S{k}; int f{k}(struct S{k}* p) {{ return {h}(p != 0); }} struct S{k} {{ int a; }};')
    elif kind=='array': o.append(f'extern int a{k}[]; int f{k}(void) {{ return a{k}[0] + {h}(1); }} int a{k}[3];')
    elif kind=='proto': o.append(f'int g{k}(); int f{k}(void) {{ return g{k}(1) + {h}(2); }} int g{k}(int x) {{ return x; }}')
    elif kind=='none': o.append(f'extern int a{k}[3]; int f{k}(void) {{ return a{k}[0] + {h}(1); }} int a{k}[3];')
if layout=='last': o+= [helper(k) for k in range(n)]
print('\n'.join(o))
