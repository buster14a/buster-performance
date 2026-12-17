struct M { char b[1 << 20]; };
struct S24 { char pad[20]; int b; };
struct B { char a[0x80000000u]; int x; };

long d01_fits(const int *p) { return &p[536870911] - p; }
long d02_subscript(const int *p) { return &p[536870912] - p; }
long d03_plus(const int *p) { return (p + 536870912) - p; }
long d04_reversed(const int *p) { return &536870912[p] - p; }
long d05_bigstride(const struct M *s) { return (const char *)&s[2048] - (const char *)s; }
long d06_row(const int (*p)[1024]) { return (const char *)&p[524288] - (const char *)p; }
long d07_field(const struct S24 *p) { return (const char *)&p[89478485].b - (const char *)p; }
long d08_long_suffix(const int *p) { return &p[536870912L] - p; }
long d09_wide_literal(const int *p) { return &p[4294967296LL] - p; }
long d10_compound(const int *p) { const int *q = p; q += 536870912; return q - p; }
long d11_member(const struct B *s) { return (const char *)&s->x - (const char *)s; }
unsigned long z12_sizeof_array(void) { return sizeof(char[3000000000u]); }
unsigned long z13_sizeof_struct(void) { return sizeof(struct B); }
int l14_wrap_load(const int *p) { return p[1073741823]; }
extern int g[];
int g15_global(void) { return g[536870912]; }
long d16_minus(const int *p) { return (p - 536870912) - p; }
