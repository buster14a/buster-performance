struct Words { unsigned long a, b; };
typedef unsigned long V __attribute__((vector_size(16)));
static struct Words words(unsigned long x) { return (struct Words){x+7, 3*x+5}; }
static V vector(unsigned long x) { return (V){5*x+1, 7*x+3}; }
long run(long x)
{
    unsigned long sum = 0;
    for (unsigned i = 0; i < 33; ++i) {
        struct Words p = words((unsigned long)x+i);
        V v = vector((unsigned long)x+i);
        sum = sum*17 + (p.a ^ p.b) + (v[0] ^ v[1]);
    }
    return (long)(sum >> 1);
}
