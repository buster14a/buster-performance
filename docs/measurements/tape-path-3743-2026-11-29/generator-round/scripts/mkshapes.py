#!/usr/bin/env python3
# mkshapes.py DIR: the statement shapes shapes.sh counts, each 2,000 copies of one statement in a function
# (DIR/NAME.i), and the function without them (DIR/empty.i).
import os, sys
HEAD = """struct S { int a; int b; struct S *next; char c; unsigned u; long l; unsigned char uc; };
extern int g1(struct S *p);
extern int g2(struct S *p, int x);
extern int g3(struct S *p, int x, struct S *q);
int f(struct S *p, struct S *q, int x, int y, int *a, long l)
{
"""
TAIL = "    return x + y + (int)l;\n}\n"
SHAPES = {
    'add_imm': 'x = y + 1;', 'add_local': 'x = y + x;', 'call1': 'g1(p);', 'call2': 'g2(p, x);', 'call3': 'g3(p, 1, q);',
    'call_assign': 'x = g2(p, y);', 'call_member_arg': 'g2(p->next, p->a);', 'char_store': 'p->c = 0;',
    'if_eq_imm': 'if (x == 5) y = 1;', 'if_member': 'if (p->a) y = 1;', 'if_ptr': 'if (p == 0) y = 1;', 'incr': 'x++;',
    'index': 'x = a[y];', 'local_copy': 'x = y;', 'long_conv': 'l = x;', 'member_chain': 'x = p->next->b;',
    'member_load': 'x = p->a;', 'ptr_copy': 'q = p;', 'ptr_member': 'q = p->next;', 'return_like': 'y = x & 0xff;',
    'store_imm': 'x = 5;', 'store_member_imm': 'p->a = 0;', 'store_member_local': 'p->b = x;',
    'uchar_cmp': 'if (p->uc == 3) y = 1;',
}
out = sys.argv[1]
os.makedirs(out, exist_ok=True)
open(os.path.join(out, 'empty.i'), 'w').write(HEAD + TAIL)
for name, statement in SHAPES.items():
    open(os.path.join(out, name + '.i'), 'w').write(HEAD + ('    ' + statement + '\n') * 2000 + TAIL)
