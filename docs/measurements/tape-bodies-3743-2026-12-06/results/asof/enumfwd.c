struct S;
int g(struct S *p);
int k(struct S *p) { return g(p); }
struct S { int x; };
int g(struct S *p) { return p->x; }
