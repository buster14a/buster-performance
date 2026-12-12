import re,sys,collections
src=open(sys.argv[1],encoding='latin-1').read()
tok_re=re.compile(r'''
 (?P<ws>\s+)
|(?P<id>[A-Za-z_]\w*)
|(?P<num>(?:0[xX][0-9a-fA-F]+|(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?)[uUlLfF]*)
|(?P<str>(?:L|u8|u|U)?"(?:\\.|[^"\\])*")
|(?P<chr>(?:L|u|U)?'(?:\\.|[^'\\])*')
|(?P<p>\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||\+=|-=|\*=|/=|%=|&=|\|=|\^=|[-+*/%&|^~!<>=?:;,.(){}\[\]\#])
''',re.X)
toks=[]
for m in tok_re.finditer(src):
    k=m.lastgroup
    if k=='ws': continue
    t=m.group()
    if k=='num':
        low=t.lower()
        isf=(not low.startswith('0x')) and ('.' in low or 'e' in low.rstrip('ulf') or low.endswith('f'))
        if isf: k='flt'
        else:
            digits=low.rstrip('ul')
            v=int(digits,16) if digits.startswith('0x') else (int(digits,8) if digits.startswith('0') and len(digits)>1 else int(digits))
            k='i64' if ('l' in low[len(digits):] or v>0xffffffff) else 'int'
    toks.append((k,t))
N=len(toks)
print("tokens:",N)
TYPEKW=set("void char short int long unsigned signed float double _Bool struct union enum const volatile static extern register inline restrict __inline __inline__ __restrict __const __extension__ auto _Noreturn __int128 __signed__ __volatile__".split())
# typedef names (depth 0)
typedefs=set()
d=0;i=0;start=0
while i<N:
    k,t=toks[i]
    if t=='{': d+=1
    elif t=='}': d-=1
    elif t==';' and d==0:
        if toks[start][1]=='typedef' or (toks[start][1]=='__extension__' and toks[start+1][1]=='typedef'):
            # name: identifier after '(*' if present else last identifier before ';' or '['/'('
            name=None
            for j in range(start,i):
                if toks[j][1]=='(' and toks[j+1][1]=='*' and toks[j+2][0]=='id': name=toks[j+2][1];break
            if name is None:
                j=i-1
                while j>start and toks[j][0]!='id' : j-=1
                # skip attribute tails
                pd=0;j=i-1
                while j>start:
                    if toks[j][1]==')': pd+=1
                    elif toks[j][1]=='(': pd-=1
                    elif toks[j][1]==']' : pass
                    elif pd==0 and toks[j][0]=='id' and toks[j][1] not in ('__attribute__',): name=toks[j][1];break
                    j-=1
            if name: typedefs.add(name)
        start=i+1
    elif t=='}' and d==0: pass
    if d==0 and t=='}': start=i+1
    i+=1
print("typedef names:",len(typedefs))
def is_type_start(t): return t[1] in TYPEKW or (t[0]=='id' and t[1] in typedefs)
# function bodies
bodies=[]
d=0;i=0
while i<N:
    t=toks[i][1]
    if t=='{':
        if d==0 and i>0 and toks[i-1][1]==')':
            # find matching
            j=i;dd=0
            while j<N:
                if toks[j][1]=='{': dd+=1
                elif toks[j][1]=='}':
                    dd-=1
                    if dd==0: break
                j+=1
            bodies.append((i+1,j)); i=j+1; continue
        d+=1
    elif t=='}': d-=1
    i+=1
body_toks=sum(e-s for s,e in bodies)
print("function bodies:",len(bodies),"body tokens:",body_toks,"(%.1f%% of all)"%(100*body_toks/N))
BIN={'*':12,'/':12,'%':12,'+':11,'-':11,'<<':10,'>>':10,'<':9,'<=':9,'>':9,'>=':9,'==':8,'!=':8,'&':7,'^':6,'|':5}
LOGIC={'&&':4,'||':3}
ASSIGN=set("= += -= *= /= %= &= |= ^= <<= >>=".split())
COMPLEX_KW=set("switch case default do goto sizeof typeof __typeof__ __typeof _Generic asm __asm__ __asm _Alignof __alignof__".split())
class Bail(Exception): pass
def parse_expr(ts,i,opts,minp=0):
    """Pratt parser over token list ts; returns (next_i,height,ncalls). Raises Bail on anything outside the allowed set."""
    i,h=parse_unary(ts,i,opts)
    while i<len(ts):
        t=ts[i][1]
        if t in BIN: p=BIN[t]
        elif t in LOGIC and opts['logic']: p=LOGIC[t]
        else: break
        if p<minp: break
        i2,h2=parse_expr(ts,i+1,opts,p+1)
        h=1+max(h,h2); i=i2
    return i,h
def parse_unary(ts,i,opts):
    if i>=len(ts): raise Bail('eof')
    k,t=ts[i]
    if t in ('!','~','-','+','*','&'):
        i,h=parse_unary(ts,i+1,opts); return i,h+(1 if opts['unary_costs'] else 0)
    if t in ('++','--'):
        if not opts['incdec']: raise Bail('incdec')
        return parse_unary(ts,i+1,opts)
    if t=='(':
        # cast?
        if i+1<len(ts) and is_type_start(ts[i+1]):
            if not opts['cast']: raise Bail('cast')
            j=i+1
            while j<len(ts) and ts[j][1]!=')':
                if ts[j][1] in ('(','{','['): raise Bail('cast-complex')
                j+=1
            return parse_unary(ts,j+1,opts)
        i,h=parse_expr(ts,i+1,opts,0)
        if i>=len(ts) or ts[i][1]!=')': raise Bail('paren')
        return parse_postfix(ts,i+1,h,opts,0)
    if k=='id':
        if t in COMPLEX_KW or t.startswith('__builtin_'): raise Bail('kw:'+t)
        return parse_postfix(ts,i+1,0,opts,0)
    if k in ('int','chr'): return i+1,0
    if k=='i64':
        if opts['i64']: return i+1,0
        raise Bail('i64')
    if k=='str':
        if opts['str']: return i+1,0
        raise Bail('str')
    if k=='flt': raise Bail('float')
    raise Bail('tok:'+t)
def parse_postfix(ts,i,h,opts,hops):
    while i<len(ts):
        t=ts[i][1]
        if t in ('->','.'):
            hops+=1
            if hops>opts['hops']: raise Bail('hops')
            if ts[i+1][0]!='id': raise Bail('member')
            i+=2
        elif t=='[':
            if not opts['index']: raise Bail('index')
            i,h2=parse_expr(ts,i+1,opts,0)
            if ts[i][1]!=']': raise Bail('index2')
            i+=1; h=1+max(h,h2)
        elif t=='(':
            if not opts['nested_call']: raise Bail('call')
            i,h2=parse_args(ts,i,opts); h=1+max(h,h2)
        elif t in ('++','--'):
            if not opts['incdec']: raise Bail('incdec')
            i+=1
        else: break
    return i,h
def parse_args(ts,i,opts):
    # ts[i]=='('
    i+=1;h=0;n=0
    if ts[i][1]==')': return i+1,0
    while True:
        i,h2=parse_expr(ts,i,opts,0); h=max(h,h2); n+=1
        if ts[i][1]==',': i+=1; continue
        if ts[i][1]==')': break
        raise Bail('args')
    if n>6: raise Bail('nargs')
    return i+1,h
def full_expr(ts,opts,allow_ternary=False):
    if not ts: return 0
    i,h=parse_expr(ts,0,opts,0)
    if i!=len(ts): raise Bail('trail:'+ts[i][1])
    if h>opts['maxh']: raise Bail('height')
    return h
def classify_simple(ts,opts):
    """ts: statement tokens without trailing ';'. returns tag or raises Bail"""
    if not ts: return 'EMPTY'
    t0=ts[0][1]
    if t0 in ('break','continue'):
        if opts['brk']: return 'BRK'
        raise Bail('break/continue')
    if t0=='return':
        full_expr(ts[1:],opts); return 'RETURN'
    if t0 in COMPLEX_KW or t0 in ('for','while'): raise Bail('kw:'+t0)
    # declaration?
    if is_type_start(ts[0]) and not (len(ts)>1 and ts[1][1] in ASSIGN|{'->','.','[','(','++','--'}):
        if not opts['decl']: raise Bail('decl')
        # split declarators at top-level commas; each '= init' must be pure
        j=0
        while j<len(ts) and (is_type_start(ts[j]) or ts[j][1] in ('*',) or (ts[j-1][1] in ('struct','union','enum') if j>0 else False)): j+=1
        # now declarators
        d=0;seg=[];segs=[]
        for x in ts[j-1 if j>0 and ts[j-1][0]=='id' and not is_type_start(ts[j-1]) else j:]:
            if x[1] in ('(','['): d+=1
            elif x[1] in (')',']'): d-=1
            if x[1]==',' and d==0: segs.append(seg);seg=[]
            else: seg.append(x)
        segs.append(seg)
        for s in segs:
            if any(x[1]=='{' for x in s) or any(x[1]=='[' for x in s[:3]): raise Bail('decl-agg')
            if any(x[1]=='=' for x in s):
                k=[x[1] for x in s].index('=')
                full_expr(s[k+1:],opts)
        return 'DECL'
    # assignment / call / incdec
    # find top-level assignment op
    d=0;apos=-1
    for j,x in enumerate(ts):
        if x[1] in ('(','['): d+=1
        elif x[1] in (')',']'): d-=1
        elif d==0 and x[1] in ASSIGN: apos=j;break
        elif d==0 and x[1]==',': raise Bail('comma')
    rhs=ts
    tag='EXPR'
    if apos>=0:
        lhs=ts[:apos]; rhs=ts[apos+1:]
        lo=dict(opts); lo['nested_call']=False
        full_expr(lhs,lo)
        tag='ASSIGN'
    # rhs: direct call f(args) with pure args, or pure expr
    if len(rhs)>=3 and rhs[0][0]=='id' and rhs[1][1]=='(' and rhs[-1][1]==')' and rhs[0][1] not in COMPLEX_KW and not rhs[0][1].startswith('__builtin_'):
        try:
            i,h=parse_args(rhs,1,opts)
            if i==len(rhs):
                if h>opts['maxh']: raise Bail('height')
                return 'CALL' if apos<0 else 'ASSIGN_CALL'
        except Bail: pass
    if apos<0 and not any(x[1] in ('++','--') for x in ts) and not opts['nested_call']:
        # bare expression statement that's not a call/incdec: e.g. (void)x;
        pass
    full_expr(rhs,opts)
    return tag
def classify(ts,sep,opts):
    """statement slice ts (without separator), sep in ';','{','}'"""
    if sep=='}' : 
        if ts: raise Bail('junk-before-rbrace')
        return 'RBRACE'
    if not ts: return 'LBRACE' if sep=='{' else 'EMPTY'
    # strip leading 'else'
    while ts and ts[0][1]=='else': ts=ts[1:]
    if not ts: return 'ELSE'
    t0=ts[0][1]
    if t0=='if' or (t0=='while' and opts['loops']):
        # find matching paren
        if ts[1][1]!='(': raise Bail('if?')
        d=0
        for j in range(1,len(ts)):
            if ts[j][1]=='(': d+=1
            elif ts[j][1]==')':
                d-=1
                if d==0: break
        co=dict(opts)
        full_expr(ts[2:j],co)
        rest=ts[j+1:]
        if sep=='{':
            if rest: raise Bail('if-rest')
            return 'IF'
        if not opts['if_unbraced']: raise Bail('if-unbraced')
        classify(rest,';',opts)
        return 'IF_STMT'
    if t0=='for' and opts['loops']:
        d=0
        for j in range(1,len(ts)):
            if ts[j][1]=='(': d+=1
            elif ts[j][1]==')':
                d-=1
                if d==0: break
        inner=ts[2:j]; parts=[];cur=[];d=0
        for x in inner:
            if x[1] in '([': d+=1
            elif x[1] in ')]': d-=1
            if x[1]==';' and d==0: parts.append(cur);cur=[]
            else: cur.append(x)
        parts.append(cur)
        for pt in parts:
            if pt: classify_simple(pt,opts)
        rest=ts[j+1:]
        if sep=='{' and not rest: return 'FOR'
        if rest: classify(rest,';',opts)
        return 'FOR'
    if sep=='{': raise Bail('brace-after:'+t0)
    return classify_simple(ts,opts)
LEVELS=collections.OrderedDict()
base=dict(logic=False,unary_costs=True,incdec=True,cast=False,i64=False,str=False,hops=1,index=False,nested_call=False,maxh=4,brk=False,decl=True,if_unbraced=False,loops=False)
LEVELS['R4 as written (strict)']=dict(base)
g=dict(base); g.update(cast=True,index=True,if_unbraced=True,brk=True,maxh=99); LEVELS['R4 generous (+casts,+index,+unbraced if,+break,no height cap)']=g
r6=dict(g); r6.update(logic=True,loops=True,hops=9); LEVELS['R6 stretch (+&& ||, +for/while, +multi-hop)']=r6
r7=dict(r6); r7.update(nested_call=True,str=True,i64=True); LEVELS['R6 + nested calls + strings + int64']=r7
# statement slices: separators ; { } at paren depth 0 inside bodies. for(;;) handled since pdepth>0
stmts=[]
for s,e in bodies:
    cur=[];pd=0
    for i in range(s,e):
        t=toks[i][1]
        if t in '([' : pd+=1
        elif t in ')]': pd-=1
        if pd==0 and t in (';','{','}'):
            stmts.append((cur,t)); cur=[]
        else: cur.append(toks[i])
    if cur: stmts.append((cur,';'))
tot_stmt=len(stmts); tot_tok=sum(len(c)+1 for c,_ in stmts)
print("statement slices:",tot_stmt,"tokens:",tot_tok,"avg tokens/slice: %.1f"%(tot_tok/tot_stmt))
for name,opts in LEVELS.items():
    ok_s=0;ok_t=0;reasons=collections.Counter();tags=collections.Counter()
    for c,sep in stmts:
        try:
            tag=classify(c,sep,opts); ok_s+=1; ok_t+=len(c)+1; tags[tag]+=len(c)+1
        except Bail as b:
            reasons[str(b).split(':')[0] if not str(b).startswith('kw') else str(b)]+=len(c)+1
        except Exception as ex:
            reasons['parse-error']+=len(c)+1
    print("\n== %s\n   eligible: %.1f%% of statement slices, %.1f%% of body tokens (%.1f%% of all tokens)"%(name,100*ok_s/tot_stmt,100*ok_t/tot_tok,100*ok_t/N))
    print("   escape reasons by tokens:",", ".join("%s %.1f%%"%(k,100*v/tot_tok) for k,v in reasons.most_common(12)))
    print("   eligible tags by tokens:",", ".join("%s %.1f%%"%(k,100*v/tot_tok) for k,v in tags.most_common(12)))
