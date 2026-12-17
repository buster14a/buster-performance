struct S { long a, b, c; };
long g1(struct S* p) { return p[3].b; }
long g2(struct S* p) { return p[-1].a; }
long g3(long* q) { return q[5]; }
struct S* g4(struct S* p) { return &p[2]; }
struct S* g5(struct S* p) { return p + 2; }
struct B { unsigned x : 3, y : 5; };
void g6(struct B* b) { b->y = 7; }
enum { K = 4 };
long g7(struct S* p) { return p[K].c; }
