struct __attribute__((packed)) p1 { int a; int b; };
struct __attribute__((packed)) p2 { char c; int b; };
struct __attribute__((packed)) p3 { long a; char c; };
struct __attribute__((packed)) p4 { char c; double d; };
struct p1 f1(struct p1 x) { x.a += x.b; return x; }
struct p2 f2(struct p2 x) { x.b += x.c; return x; }
struct p3 f3(struct p3 x) { x.a += x.c; return x; }
struct p4 f4(struct p4 x) { x.d += x.c; return x; }
