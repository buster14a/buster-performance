#!/usr/bin/env python3
# nested.py DIR CC...: 60 files over 40 headers, each inside the one before, with 30 structures, prototypes and inline functions apiece: median time of one batch
import os,subprocess,sys,time,statistics as st
d=sys.argv[1]; os.makedirs(d); U=[f'u{u}.c' for u in range(60)]; T={}
for h in range(40):
    t=f'#ifndef N{h}\n#define N{h}\n'+(f'#include "n{h+1}.h"\n' if h<39 else '')
    for i in range(30): t+=f'#define C{h}_{i} {i}\nstruct s{h}_{i} {{ int a[{i+1}]; struct s{h}_{i}* next; const char* name; }};\ntypedef struct s{h}_{i} t{h}_{i};\nextern int f{h}_{i}(t{h}_{i}* p, const char* s, unsigned long n);\nstatic inline int g{h}_{i}(const t{h}_{i}* p) {{ return p->a[C{h}_{i}] + {h}; }}\n'
    open(f'{d}/n{h}.h','w').write(t+'#endif\n')
for u in range(60): open(f'{d}/u{u}.c','w').write(f'#include "n0.h"\nint use{u}(t{u%40}_{u%30}* p) {{ return g{u%40}_{u%30}(p) + f{(u*7)%40}_{(u*3)%30}(0, "x", {u}); }}\n')
for r in range(41):
    for c in sys.argv[2:]:
        t=time.perf_counter(); p=subprocess.run([os.path.abspath(c),'-w','-c',*U],cwd=d,capture_output=True); T.setdefault(c,[]).append(time.perf_counter()-t); assert p.returncode==0,p.stderr[:200]
for c,v in T.items(): print('%.1f ms %s'%(1e3*st.median(v),c))
