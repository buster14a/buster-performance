# rewrite.py UNIT.i PRE.tsv POST.tsv OUT.subst.i OUT.check.i: puts the constants that wf_call_facts found for parameters in their place.
# subst: each use of such a parameter is the constant (a cast literal, or the symbol). check: each function traps if a fact is false.
import sys,re,collections
import clang.cindex as ci
src,pre,post,out_s,out_c=sys.argv[1:6]
def params(path):
    d={}; rows={}
    for l in open(path):
        v=l.rstrip('\n').split('\t')
        if v[0]=='FN': rows[v[2]]=int(v[5].split('=')[1])
        if v[0]=='PARAM': d[v[2],int(v[3])]=(v[4],v[6])  # the fixed point's
    return d,rows
P,pr=params(pre); Q,qr=params(post)
one=lambda f: re.fullmatch(r'-?\d+|&[A-Za-z_]\w*[+-]\d+',f) is not None
facts=collections.defaultdict(dict); why=collections.Counter()
for (fn,i),(ty,f) in Q.items():
    if one(f):
        same=P.get((fn,i),(None,None))[1]==f
        if same or pr.get(fn,0)>96: facts[fn][i]=(ty,f); why['taken']+=1
        else: why['its body also goes into callers, with other arguments']+=1
text=open(src,'rb').read()
ix=ci.Index.create(); tu=ix.parse(src,args=['-w','-std=gnu17','-mcx16','-Xclang','-fno-validate-pch'],options=0)
errs=[d for d in tu.diagnostics if d.severity>=3]
if errs: print('errors',len(errs),errs[0]); sys.exit(1)
K=ci.CursorKind; edits=[]; checks=[]; done=collections.Counter()
where={}; proto={}
for c in tu.cursor.get_children():
    if c.kind in (K.FUNCTION_DECL,K.VAR_DECL) and c.spelling not in where:
        where[c.spelling]=c.extent.start.offset
        if c.kind==K.FUNCTION_DECL:
            a=[x.type.spelling for x in c.get_arguments()]
            proto[c.spelling]=('static ' if c.storage_class==ci.StorageClass.STATIC else '')+f'{c.result_type.spelling} {c.spelling}({", ".join(a) or "void"});\n'
for c in tu.cursor.get_children():
    if c.kind==K.FUNCTION_DECL and c.is_definition() and c.spelling in facts:
        ps=[a for a in c.get_children() if a.kind==K.PARM_DECL]; body=[a for a in c.get_children() if a.kind==K.COMPOUND_STMT][0]
        want={}
        for i,(ty,f) in facts[c.spelling].items():
            p=ps[i]; t=p.type.get_canonical().spelling
            t=re.sub(r'\bconst\b\s*(?=[^*]*$)','',t).strip() if '*' not in t else t
            m=re.fullmatch(r'&(\w+)([+-]\d+)',f)
            if '(' in t and not m: why['a function pointer that is null']+=1; continue
            if m and m[2]=='+0' and '(*)' in t: v=f'({m[1]})'
            elif m: v=f'(({t})((char*)&{m[1]}{m[2]}))'
            else: v=f'(({t})({f}LL))' if '*' not in t else f'(({t})0)' if f=='0' else None
            if m and where.get(m[1],1<<60)>c.extent.start.offset:
                if m[1] in proto: edits.append((c.extent.start.offset,c.extent.start.offset,proto[m[1]].encode())); checks.append(edits[-1])
                else: v=None
            if v is None: why['no name for it here']+=1; continue
            want[p.hash]=(p,v)
        uses=collections.defaultdict(list); bad=set()
        stack=[(body,None)]
        while stack:
            x,par=stack.pop()
            if x.kind==K.DECL_REF_EXPR and x.referenced is not None and x.referenced.hash in want:
                h=x.referenced.hash; uses[h].append((x.extent.start.offset,x.extent.end.offset))
                q=par
                if q is not None and q.kind in (K.UNARY_OPERATOR,K.BINARY_OPERATOR,K.COMPOUND_ASSIGNMENT_OPERATOR):
                    toks=text[q.extent.start.offset:q.extent.end.offset]
                    first=x.extent.start.offset==q.extent.start.offset
                    after=text[x.extent.end.offset:q.extent.end.offset].lstrip()
                    if q.kind==K.UNARY_OPERATOR and (toks.startswith((b'&',b'++',b'--')) or toks.endswith((b'++',b'--'))): bad.add(h)
                    if q.kind==K.COMPOUND_ASSIGNMENT_OPERATOR and first: bad.add(h)
                    if q.kind==K.BINARY_OPERATOR and first and after.startswith(b'=') and not after.startswith(b'=='): bad.add(h)
            for y in x.get_children(): stack.append((y,x if x.kind not in (K.UNEXPOSED_EXPR,K.PAREN_EXPR) else par))
        at=body.extent.start.offset+1
        for h,(p,v) in want.items():
            checks.append((at,at,f' if({p.spelling}!={v}) __builtin_trap(); '.encode()))
            if h in bad: edits.append((at,at,f' {p.spelling}={v}; '.encode())); done['assigned at the start']+=1
            else:
                done['replaced']+=1; done['uses']+=len(uses[h])
                for a,b in uses[h]:
                    assert text[a:b].decode()==p.spelling,(text[a:b],p.spelling)
                    edits.append((a,b,v.encode()))
            done['fn '+c.spelling]=1
def apply(es,path):
    es=sorted(set(es)); r=[]; at=0
    for a,b,v in es: assert a>=at or a==b; r.append(text[at:a]); r.append(v); at=b
    r.append(text[at:]); open(path,'wb').write(b''.join(r))
apply(edits,out_s)
# a declaration may not follow a statement in C89, but may here
apply(checks,out_c)
print(src,dict(why),{k:v for k,v in done.items() if not k.startswith('fn ')},'functions',sum(1 for k in done if k.startswith('fn ')),'missing',[f for f in facts if 'fn '+f not in done][:8])
