# the one-file build: system headers, the pragma, the modules in their order, the entry
import json,sys
D=sys.argv[1]; P=sys.argv[2]; j=json.load(open(D+'/made.json')); order=j['order']; made=j['files']
import re,os
front=[]
# weak declarations can't be internal: they stand in front, and a file whose functions are weak does too
for w in sorted(os.listdir(D)):
    if re.search(r'\.[ch]$',w) and not w.startswith('unity'):
        t=open(D+'/'+w).read(); n=re.sub(r'^(extern const char \w+\[\] __attribute__\(\(weak\)\);)$',lambda m:front.append(m.group(1)) or '#ifndef M_UNITY\n%s\n#endif'%m.group(1),t,flags=re.M) if 'M_UNITY' not in t else t
        if n==t and 'M_UNITY' in t: front+=re.findall(r'#ifndef M_UNITY\n(.*)\n#endif',t)
        if n!=t: open(D+'/'+w,'w').write(n)
weak=[m for m in order if os.path.exists(D+'/m_%s.h'%m) and re.search(r'^__attribute__\(\(weak\)\)',open(D+'/m_%s.h'%m).read(),flags=re.M)]
hs=['m_%s.h'%m for m in order if os.path.exists(D+'/m_%s.h'%m) and m not in weak]+['m_%s_hooks.h'%m for m in order if os.path.exists(D+'/m_%s_hooks.h'%m)]+['m_%s_internal.h'%m for m in order if os.path.exists(D+'/m_%s_internal.h'%m)]
out=['#define M_UNITY 1','#include "system.h"']+front+['#include "%s"'%w for w in made if made[w] in weak]
# the headers: functions and variables. A static variable inside a function must not be under the second rule
out+=['#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = any(function, variable(is_global)))']+['#include "%s"'%h for h in hs]+['#pragma clang attribute pop']
out+=['#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = function)']
for m in order:
    if m=='entry' or m in weak: continue
    fs=sorted((w for w in made if made[w]==m),key=lambda w:(w!=m+'.c',w))
    out+=['#include "%s"'%w for w in fs]
out.append('#pragma clang attribute pop')
out+=['#include "%s"'%w for w in made if made[w]=='entry']
open(D+'/unity_%s.c'%P,'w').write('\n'.join(out)+'\n')
