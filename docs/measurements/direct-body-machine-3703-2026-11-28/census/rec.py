# The recording's reader (census scripts): gen.bin's 64-byte records, the stream's kinds and data.
import numpy as np, os
DG = dict(BODY_BEGIN=1, BODY_END=2, BIND=3, UNBIND=4, SYMSET=5, EXPR_BEGIN=6, EXPR_RESULT=7, EXPR_END=8, LEAF=9, VALUE=10, NODE=11, ARG=12, CTX=13, REWRITE=14, TAGBIND=15)
rec_dtype = np.dtype([('tag','u1'),('a','u1'),('b','u1'),('c','u1'),('pos','<u4'),('x','<u4'),('y','<u4'),
                      ('vtype','<u4'),('vkind','u1'),('vreg','u1'),('vlvalue','u1'),('vunion','u1'),('vimm','<i8'),('vsym','<u4'),
                      ('bf_off','u1'),('bf_width','u1'),('bf_unit','u1'),('bf_signed','u1'),('marks','u1'),('vop','u1'),('lasting','u1'),('seq_start','u1'),('seq_ident','<u4'),
                      ('e0','<u4'),('e1','<u4'),('e2','<u4'),('e3','<u4')])
assert rec_dtype.itemsize == 64
TOK = {}
def load_tok_names(path='/home/user/buster/src/buster/compiler/c_direct_lex.c'):
    import re
    inside = False
    for line in open(path):
        if 'typedef enum FastTokKind' in line: inside = True; continue
        if inside:
            m = re.match(r'\s*(FTOK_\w+)\s*=\s*(\d+)', line)
            if m: TOK[int(m.group(2))] = m.group(1)[5:]
            if line.startswith('}'): break
load_tok_names()
FEOP = {1:'LPAREN',2:'SUBSCRIPT',3:'CALL',4:'GENERIC_CTRL',5:'GENERIC_SEL',6:'VA_START',7:'VA_ARG',8:'VA_END',9:'VA_COPY',10:'COMPOUND_LIT',11:'TERNARY_Q',
        20:'UNARY_PLUS',21:'UNARY_MINUS',22:'UNARY_TILDE',23:'UNARY_BANG',24:'DEREF',25:'ADDR',26:'PRE_INC',27:'PRE_DEC',28:'CAST',29:'SIZEOF_UNARY',30:'ALIGNOF_UNARY',36:'TERNARY_C'}
def opname(op, postfix=0):
    if op >= 64: return ('post' if postfix and (op-64) in (21,22) else '') + TOK.get(op-64, '?%d'%op)
    return FEOP.get(op, '?%d'%op)
class Rec:
    def __init__(self, d):
        self.dir = d
        self.g = np.fromfile(os.path.join(d,'gen.bin'), dtype=rec_dtype)
        self.kinds = np.fromfile(os.path.join(d,'kinds.bin'), dtype='u1')
        self.data = np.fromfile(os.path.join(d,'data.bin'), dtype='<u4')
    def idents(self):
        names = {}
        for line in open(os.path.join(self.dir,'idents.txt'), errors='replace'):
            p = line.rstrip('\n').split(' ', 5)
            if len(p) == 6: names[int(p[0])] = p[5]
        return names
