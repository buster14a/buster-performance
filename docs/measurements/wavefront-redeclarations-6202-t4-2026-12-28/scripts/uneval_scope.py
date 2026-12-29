# A tag or an enumerator in a part of an unevaluated operand that decides nothing about its type, by operand and by context; then uses behind it.
import re,sys
s=open('/root/t4/lists_scope.py').read()
i=s.index('lists=['); j=s.index('behind=[')
ops=['((int[]){ 1, %s })[1]','(struct { int x; }){ %s }.x','arr[%s - %s2]','fn(%s)','fn(fn(%s))','1 + %s','(a = %s)','(1, %s)','(int)%s','(a ? 1 : (int)%s)','(%s, 1)','ptr[%s - %s2]','(ptr + %s)[0]','*(ptr + %s)','(char)%s','!%s','(a && %s)','-(int)%s','fn((int[]){ 1, %s }[1])','fp(1, %s)','(a += %s)','((struct { int x[4]; }){ { %s } }).x[0]','&((struct { int x; }){ %s }).x','((union { int x; char y[%s]; }){ 1 }).x','_Generic(1, int: %s, default: 1)','_Generic(%s, default: 1)','__builtin_choose_expr(1, 2, %s)','sizeof(((int[]){ 1, %s })[1])','a ? %s : 2','"abc"[%s - %s2]']
ctx=['int r = sizeof(OP);','int r = sizeof OP;','__typeof__(OP) *t = 0; int r = t == 0;','int r = _Generic((OP), default: 3);','int r = __builtin_constant_p(OP);','int r = 0; r += 1 ? 1 : (int)(long)(OP);','int r = 0; if (0) (void)(OP); r += 2;','char v[sizeof(OP)]; int r = sizeof v;',
 'enum { Z = sizeof(OP) }; int r = Z;','_Static_assert(sizeof(OP) > 0, ""); int r = 4;','static int v = sizeof(OP); int r = v;','int r = 0; switch (a) { case 0: r = 1; case 90 + sizeof(OP): r = 2; default: r += 3; }','struct { int b : sizeof(OP); } bb = { 1 }; int r = sizeof bb;','int v[] = { sizeof(OP), 3 }; int r = v[0] + v[1];','int r = (int)sizeof(char (*)[a + sizeof(OP)]);','int r = _Alignof(__typeof__(OP));']
new="ops=%r\nctx=%r\n"%(ops,ctx)+"lists=[c.replace('OP',o) for c in ctx for o in ops]\n"
s=s[:i]+new+s[j:]
s=re.sub(r"behind=\[.*?\]\n","behind=['r += USE;','{ } r += USE;','DEF; r += USE;']\n",s,flags=re.S)
s=s.replace("l.replace('%s',d)","l.replace('%s2','(long)('+d.split('{')[0].rstrip()+' ' +')' if 0 else '8' if 'struct' in d else '3').replace('%s',d)").replace("W='/tmp/ls/'","W='/tmp/us/'")
s=s.replace("struct S { char c[20]; }; int printf","struct S { char c[20]; }; int fn(int x) { return x; } int fq(int x, int y) { return x + y; } int printf").replace("int a) { %s","int a) { int arr[9] = { 0 }; int *ptr = arr; int (*fp)(int, int) = fq; %s")
open('/root/t4/uneval_run.py','w').write(s)
