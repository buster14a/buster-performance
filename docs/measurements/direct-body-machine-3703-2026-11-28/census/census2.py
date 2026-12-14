import sys, collections
sys.path.insert(0, '/home/user/work/census')
from rec import *
import numpy as np
r = Rec(sys.argv[1]); g = r.g; K = r.kinds; D = r.data
T = {v:k for k,v in TOK.items()}
eb = g[g['tag']==DG['EXPR_BEGIN']]; ee = g[g['tag']==DG['EXPR_END']]
total = int((ee['pos']-eb['pos']).sum())
print('expression tokens', total)
# tokens by kind inside expressions
cnt = collections.Counter()
feat = collections.Counter(); feat_tok = collections.Counter()
typeshapes = collections.Counter()
names = r.idents()
leafpos = {}
for rec in g[g['tag']==DG['LEAF']]:
    leafpos[int(rec['pos'])] = int(rec['a'])
# typedef-ness of ident tokens at cast positions is unknown from leaves (typedef names aren't leaves): use sym tables at end
symcur = np.fromfile(sys.argv[1]+'/sym_cur.bin', dtype='<u4')
syms = np.fromfile(sys.argv[1]+'/syms.bin', dtype=np.dtype([('kind','u1'),('pad','u1',19),('type','<u4'),('rest','u1',40)]))
def is_typedef(idn):
    si = symcur[idn] if idn < len(symcur) else 0
    return si != 0 and si < len(syms) and syms[si]['kind'] == 1
type_kw = set(T[k] for k in ['KW_VOID','KW_CHAR','KW_SHORT','KW_INT','KW_LONG','KW_FLOAT','KW_DOUBLE','KW_SIGNED','KW_UNSIGNED','KW_BOOL','KW_STRUCT','KW_UNION','KW_ENUM','KW_CONST','KW_VOLATILE'])
for s,e in zip(eb['pos'].tolist(), ee['pos'].tolist()):
    ks = K[s:e]
    for k in ks.tolist(): cnt[k]+=1
    n = e - s
    fs = set()
    kl = ks.tolist()
    for i,k in enumerate(kl):
        if k == T['LBRACE']: fs.add('brace')
        if k in (T['KW_BUILTIN_VA_START'],T['KW_BUILTIN_VA_ARG'],T['KW_BUILTIN_VA_END'],T['KW_BUILTIN_VA_COPY']): fs.add('va')
        if k == T['KW_GENERIC']: fs.add('generic')
        if k == T['KW_SIZEOF']: fs.add('sizeof')
        if k == T['KW_ALIGNOF']: fs.add('alignof')
        if k == T['KW_BUILTIN_OFFSETOF']: fs.add('offsetof')
        if k == T['STR_LIT']: fs.add('string')
        if k in (T['FLOAT_LIT'],T['FLOAT32'],T['FLOAT80']): fs.add('float')
        if k == T['QUESTION']: fs.add('ternary')
        if k == T['COMMA']: fs.add('comma-token')
        if k == T['KW_EXTENSION']: fs.add('extension')
        if k == T['KW_FUNC']: fs.add('__func__')
        if k in (T['INT_I64'],T['INT_U64']): fs.add('int64-literal')
        if k == T['CHAR_LIT']: fs.add('char-literal')
        # a cast or sizeof(type): '(' followed by a type start
        if k == T['LPAREN'] and i+1 < n:
            k1 = kl[i+1]
            ts = k1 in type_kw or (k1 == T['IDENT'] and is_typedef(int(D[s+i+1])))
            if ts:
                j = i+1; shape = []
                depth = 0
                while j < n:
                    kj = kl[j]
                    if kj == T['RPAREN'] and depth == 0: break
                    if kj == T['LPAREN']: depth += 1
                    if kj == T['RPAREN']: depth -= 1
                    shape.append('T' if (kj == T['IDENT'] and depth==0 and j==i+1) or False else (TOK[kj] if kj != T['IDENT'] else ('T' if is_typedef(int(D[s+j])) else 'id')))
                    j += 1
                prev = kl[i-1] if i>0 else -1
                kind = 'sizeof' if prev in (T['KW_SIZEOF'],T['KW_ALIGNOF']) else ('complit' if j+1<n and kl[j+1]==T['LBRACE'] else 'cast')
                typeshapes[(kind,' '.join(shape))] += 1
                if any(x in ('LPAREN','LBRACKET') for x in shape): fs.add('type-with-parens')
    for f in fs: feat[f]+=1; feat_tok[f]+=n
print('token kinds in expressions:')
for k,c in sorted(cnt.items(), key=lambda kv:-kv[1])[:45]: print('  %-14s %7d %5.2f%%' % (TOK[k], c, 100.0*c/total))
print('expressions with a feature (count, tokens, share of expression tokens):')
for f,c in sorted(feat.items(), key=lambda kv:-feat_tok[kv[0]]): print('  %-18s %6d %7d %5.2f%%' % (f, c, feat_tok[f], 100.0*feat_tok[f]/total))
print('type-name shapes:', sum(typeshapes.values()))
for (kind,sh),c in sorted(typeshapes.items(), key=lambda kv:-kv[1])[:60]: print('  %-8s %5d  %s' % (kind, c, sh))
