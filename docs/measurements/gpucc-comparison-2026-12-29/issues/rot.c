struct S { unsigned t1, t2, W[64], A[8]; };
unsigned once(unsigned x) { return x >> 6 | x << 26; }
unsigned loaded_once(unsigned *a) { unsigned x = a[4]; return x >> 6 | x << 26; }
unsigned loaded_twice(unsigned *a) { return a[4] >> 6 | a[4] << 26; }
unsigned member_twice(struct S *s) { return s->A[4] >> 6 | s->A[4] << 26; }
unsigned deref_twice(unsigned *p) { return *p >> 6 | *p << 26; }
