#!/usr/bin/env python3
# readers.py TREE: lines of the functions that look at C's tokens themselves, by file, and how many of them both emitters share
import re,sys,glob,os
R=sys.argv[1]+'/src/buster/compiler/'; tot={}
def fns(t):
    for m in re.finditer(r'^(?:[A-Z_0-9]+(?:\([^)\n]*\))?[ \n])*(?:static|BUSTER)[^;{}=]*?\b(\w+)\([^;{}]*\)\n\{\n(.*?)^\}\n',t,re.M|re.S):
        yield m.group(1),m.group(0)
for f in sorted(glob.glob(R+'c_wavefront*.c')):
    b=os.path.basename(f); t=open(f).read(); n=l=0; big=[]
    if 'walk_' in b:
        # included twice: parts of each emitter
        a={'common':0,'ir':0,'o0':0}; st=['common']
        for x in t.split('\n'):
            s=x.strip()
            if re.match(r'#if !?BUSTER_WF_WALK_IR',s): st.append('ir' if s=='#if BUSTER_WF_WALK_IR' else 'o0'); continue
            if s.startswith('#if'): st.append(st[-1]); continue
            if s.startswith('#else') and st[-1] in('ir','o0'): st[-1]={'ir':'o0','o0':'ir'}[st[-1]]; continue
            if s.startswith('#endif'): st.pop(); continue
            if s and not s.startswith('//'): a[st[-1]]+=1
        print(f'{b:36} shared {a["common"]}, for the IR {a["ir"]}, for -O0 {a["o0"]}'); continue
    if not b.startswith('c_wavefront_opt_b1'): continue
    for name,body in fns(t):
        if re.search(r'\bkinds?\[|tok_kind\[|WF_TOK_',body):
            k=sum(1 for x in body.split('\n') if x.strip() and not x.strip().startswith('//')); n+=1; l+=k; big.append((k,name))
    print(f'{b:36} {n} functions, {l} lines'); tot[b]=l
    for k,name in sorted(big,reverse=True)[:12]: print(f'      {k:5} {name}')
print('B1 alone:',sum(tot.values()))
