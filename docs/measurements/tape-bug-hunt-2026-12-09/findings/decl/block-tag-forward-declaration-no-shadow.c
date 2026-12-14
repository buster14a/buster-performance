struct S { int a; }; int f(void) { struct S; struct S *p = 0; return p->a; }
