struct S { unsigned t1, t2, W[64], A[8]; };
struct F { unsigned A[8]; };
struct N { long k; struct S s; };
extern struct S g;
unsigned member(struct S *s) { return s->A[4]; }
unsigned first(struct F *s) { return s->A[4]; }
unsigned plain(unsigned *a) { return a[4]; }
unsigned sum(struct S *s) { return *(s->A + 4); }
unsigned nested(struct N *n) { return n->s.A[4]; }
unsigned global(void) { return g.A[4]; }
unsigned zero(struct S *s) { return s->A[0]; }
void store(struct S *s, unsigned v) { s->A[4] = v; }
void add(struct S *s, unsigned v) { s->A[4] += v; }
unsigned two(struct S *s) { return s->A[4] ^ s->A[5]; }
void init(struct S *);
unsigned local(void) { struct S l; init(&l); return l.A[4]; }
unsigned index_long(struct S *s) { return s->A[4L]; }
