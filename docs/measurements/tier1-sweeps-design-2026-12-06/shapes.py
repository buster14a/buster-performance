#!/usr/bin/env python3
# Second census of typed streams (test-tape-stream --lowered text): what addresses are made of, who reads a
# PTR_ADD, what a branch tests, and what replaying callees would cost. Throwaway design tool.
import sys, re, collections
BR={'BRANCH_FALSE','BRANCH_TRUE'}; JMP={'JUMP','JUMP_VALUE'}
CMP={'EQ','NE','LT','LE','GT','GE'}
BIN={'ADD','SUB','MUL','DIV','MOD','AND','OR','XOR','SHL','SHR'}
funcs=[]; f=None
for path in sys.argv[1:]:
    for line in open(path,errors='replace'):
        if line.endswith('(lowered)\n'):
            f={'name':line.split(': ')[-1].split(' ')[0],'E':[],'calls':[],'locals':[]}; funcs.append(f); continue
        if f is None: continue
        s=line.strip()
        if s.startswith('local '):
            p=s.split(); fl=int(p[3].split('=')[1],0); size=0
            for q in p:
                if q.startswith('size='): size=int(q[5:])
            f['locals'].append((p[2],fl,size)); continue
        if s.startswith('call '):
            p=s.split(); d=dict(q.split('=',1) for q in p if '=' in q)
            f['calls'].append((p[2],int(d['arguments']))); continue
        m=re.match(r'^\s*(\d+) ([A-Z_0-9]+)\s+([A-Z0-9]+)\s+(.*)$',line)
        if m: f['E'].append((m.group(2),m.group(3),m.group(4).strip()))
byname={f['name']:f for f in funcs}
N=sum(len(f['E']) for f in funcs)
roots=collections.Counter(); indexed=collections.Counter(); ptr_readers=collections.Counter(); tests=collections.Counter()
access=0; const_ptr_add=0; ptr_add=0
for f in funcs:
    E=f['E']; n=len(E)
    leader=[False]*(n+1)
    for i,(k,c,v) in enumerate(E):
        if k in BR or k in JMP: leader[int(v)]=True; leader[i+1]=True
        elif k in ('RETURN','JUMP_INDIRECT','TAIL_CALL'): leader[i+1]=True
    st=[]  # shapes: (kind, root, indexed, src)
    def pop():
        return st.pop() if st else ('?','?',False,None)
    for i,(k,c,v) in enumerate(E):
        if leader[i]: st=[('?','?',False,None)]*len(st)
        if k=='CONST': st.append(('const','const',False,i))
        elif k=='LOCAL': st.append(('value','pointer in a local',False,i))
        elif k=='LOCAL_ADDRESS':
            l=int(v); obj = l < len(f['locals']) and f['locals'][l][2] != 0
            st.append(('addr','a frame object' if obj else 'an address-taken scalar local',False,i))
        elif k=='GLOBAL_ADDRESS': st.append(('addr','a symbol',False,i))
        elif k=='GLOBAL': st.append(('value','a loaded global',False,i))
        elif k=='DUP':
            t=st[-1] if st else ('?','?',False,None); st.append(t)
        elif k=='PTR_ADD':
            b=pop(); a=pop(); ptr_add+=1
            if b[0]=='const': const_ptr_add+=1
            root=a[1] if a[0] in ('addr','value','ptr') else 'a computed value'
            if a[0]=='ptr': pass
            st.append(('ptr',root,a[2] or b[0]!='const',i))
            if a[0]=='ptr' and a[3] is not None: ptr_readers['another PTR_ADD']+=1
        elif k=='LOAD':
            a=pop(); access+=1
            root=a[1] if a[0] in ('addr','ptr','value') else ('a computed value' if a[0]!='?' else 'a value from another block')
            if a[0]=='value' and a[1]=='pointer in a local': root='pointer in a local'
            roots[root]+=1; indexed[root]+= 1 if a[2] else 0
            if a[0]=='ptr': ptr_readers['a load or store, as its address']+=1
            st.append(('value','a loaded pointer',False,i))
        elif k in ('STORE','SET'):
            val=pop(); a=pop(); access+=1
            root=a[1] if a[0] in ('addr','ptr','value') else ('a computed value' if a[0]!='?' else 'a value from another block')
            roots[root]+=1; indexed[root]+= 1 if a[2] else 0
            if a[0]=='ptr': ptr_readers['a load or store, as its address']+=1
            if val[0]=='ptr': ptr_readers['a store, as its value']+=1
            if k=='STORE': st.append(('value','a computed value',False,i))
        elif k in CMP:
            b=pop(); a=pop()
            for t in (a,b):
                if t[0]=='ptr': ptr_readers['a comparison']+=1
            st.append(('cmp' if not (b[0]=='const' and b[3] is not None and E[b[3]][2]=='0' and a[0] in ('cmp','test')) else 'test','cmp',False,i) if True else None)
            # remember what was compared with zero
            st[-1]=(('test' if (b[0]=='const' and E[b[3]][2]=='0') else 'cmp'), a[0], False, i)
        elif k in BIN:
            b=pop(); a=pop()
            for t in (a,b):
                if t[0]=='ptr': ptr_readers['arithmetic']+=1
            st.append(('value','a computed value',False,i))
        elif k in ('NEG','NOT'):
            a=pop(); st.append(('value','a computed value',False,i))
        elif k=='CONVERT':
            a=pop()
            if a[0]=='ptr': ptr_readers['a conversion']+=1
            st.append(('value' if a[0]!='const' else 'const', a[1] if a[0]=='value' else 'a computed value', False, a[3] if a[0]=='const' else i))
        elif k in ('STORE_LOCAL','STORE_GLOBAL'):
            a=pop()
            if a[0]=='ptr': ptr_readers['a local or global, stored']+=1
            st.append(('value','a computed value',False,i))
        elif k in ('SET_LOCAL','SET_GLOBAL'):
            a=pop()
            if a[0]=='ptr': ptr_readers['a local or global, stored']+=1
        elif k=='DISCARD': pop()
        elif k in ('CALL','TAIL_CALL'):
            ci=int(v.split()[0]) if v.split() and v.split()[0].isdigit() else 0
            tgt,args=f['calls'][ci] if ci < len(f['calls']) else ('?',0)
            for _ in range(args):
                a=pop()
                if a[0]=='ptr': ptr_readers['a call, as an argument']+=1
            if tgt=='(indirect)': pop()
            if c!='VOID' and k=='CALL': st.append(('value','a call result',False,i))
        elif k in BR:
            a=pop()
            if a[0]=='test': tests['a comparison with zero of '+('a comparison' if a[1] in ('cmp','test') else 'a value')]+=1
            elif a[0]=='cmp': tests['a comparison']+=1
            else: tests['another value']+=1
        elif k=='JUMP_VALUE':
            a=pop()
        elif k=='RETURN':
            if c!='VOID':
                a=pop()
                if a[0]=='ptr': ptr_readers['a return']+=1
            st=[]
        elif k=='COPY':
            pop(); pop()
        elif k in ('JUMP_INDIRECT','STACK_RESTORE'): pop()
        elif k in ('ALLOCA',):
            pop(); st.append(('value','a computed value',False,i))
        elif k in ('STACK_SAVE','FRAME_ADDRESS'): st.append(('value','a computed value',False,i))
        elif k in ('ATOMIC_RMW','ATOMIC_CAS'):
            pop(); pop(); st.append(('value','a computed value',False,i))
print(f"functions {len(funcs)} entries {N}")
print(f"\nPTR_ADD {ptr_add}: second operand a constant {const_ptr_add} ({100*const_ptr_add/ptr_add:.1f}%)")
tot=sum(ptr_readers.values())
print("a PTR_ADD's result is read by (a DUP's copies counted once each):")
for k,v in ptr_readers.most_common(): print(f"  {k:36s} {v:7d} {100*v/tot:5.1f}%")
print(f"\nloads and stores through an address {access}; the address's root:")
for k,v in roots.most_common(): print(f"  {k:36s} {v:7d} {100*v/access:5.1f}%   with a non-constant index {indexed[k]} ({100*indexed[k]/max(1,v):.1f}%)")
tt=sum(tests.values())
print(f"\nconditional branches {tt} test:")
for k,v in tests.most_common(): print(f"  {k:44s} {v:7d} {100*v/tt:5.1f}%")
# replay volume: every direct call of a unit function whose stream has at most LIMIT entries, one level
sites=collections.Counter(); callers=collections.Counter()
for f in funcs:
    for k,c,v in f['E']:
        if k=='CALL':
            name=v.split()[1] if len(v.split())>1 else None
            if name in byname: sites[name]+=1
print("\ndirect calls of functions the input defines, by the callee's stream size (one level; no policy, no linkage):")
total_sites=sum(sites.values())
for lim in (16,32,64,128,256,512,1024,2048):
    s=sum(c for nme,c in sites.items() if len(byname[nme]['E'])<=lim)
    vol=sum(c*len(byname[nme]['E']) for nme,c in sites.items() if len(byname[nme]['E'])<=lim)
    print(f"  callee of at most {lim:5d} entries: {s:6d} sites ({100*s/total_sites:5.1f}%), {vol:8d} entries to replay ({100*vol/N:5.1f}% of the input's entries)")
single=sum(1 for nme,c in sites.items() if c==1); never=sum(1 for f in funcs if f['name'] not in sites)
print(f"functions with exactly one direct call site in the input: {single}; with none: {never} (of {len(funcs)})")
