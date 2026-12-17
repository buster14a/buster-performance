struct S { long a, b, c; };
struct S* h1(struct S* p) { return &p[2]; }
long* h2(struct S* p) { return &p->b; }
long* h3(struct S* p, int i) { return &p[i].c; }
long h4(struct S* p) { long* q = &p->c; *q += 1; return p->c; }
