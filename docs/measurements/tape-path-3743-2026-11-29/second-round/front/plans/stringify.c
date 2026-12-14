#define STR(x) #x
#define XSTR(x) STR(x)
#define BOTH(p, q) STR(p) XSTR(q) p ## q
#define N 5
const char* v0 = BOTH(N, N);
const char* v1 = BOTH(N, N);
const char* v2 = BOTH(a  b, c);
const char* v3 = XSTR(BOTH(1, 2));
int tail_stringify;
#define DIRECT(p, q) #p q
#define INDIRECT(p, q) DIRECT(p, q) DIRECT(q, p)
const char* w0 = DIRECT(x  y, z);
const char* w1 = DIRECT(x  y, z);
const char* w2 = INDIRECT(N, m);
const char* w3 = INDIRECT(N, m);
int tail_stringify_2;
