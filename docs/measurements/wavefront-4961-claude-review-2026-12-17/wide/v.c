struct M { char b[1 << 20]; };
long v01_int_index(const int *p, int i) { return &p[i] - p; }
long v02_uint_index(const int *p, unsigned i) { return &p[i] - p; }
long v03_long_index(const int *p, long i) { return &p[i] - p; }
long v04_big_stride(const struct M *s, int i) { return (const char *)&s[i] - (const char *)s; }
long v05_plus_int(const int *p, int i) { return (p + i) - p; }
long v06_compound(const int *p, int i) { const int *q = p; q += i; return q - p; }
long v07_double(const double *p, int i) { return (const char *)&p[i] - (const char *)p; }
long v08_minus_int(const int *p, int i) { return (p - i) - p; }
long v09_short_mul(const int *p, short i) { return &p[i * 65536] - p; }
long v10_ptrdiff(const char *a, const char *b) { return a - b; }
long v11_ptrdiff_int(const int *a, const int *b) { return a - b; }
