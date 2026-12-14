typedef struct { _Alignas(64) unsigned long long acc[8]; _Alignas(64) unsigned char buf[256]; unsigned n; } State;
static void reset(State* s, long x) { for (int i = 0; i < 8; i++) s->acc[i] = (unsigned long long)(i * 3 + x); s->n = 0; }
static unsigned long long sum(const State* s) { unsigned long long t = s->n; for (int i = 0; i < 8; i++) t += s->acc[i]; return t; }
long run(long x)
{
    char pad = 1;
    State st;
    reset(&st, x);
    st.n = 5;
    st.acc[2] += 100;
    long aligned = ((unsigned long)&st % 64) == 0 && ((unsigned long)st.buf % 64) == 0;
    for (int k = 0; k < 3; k++) { State inner; reset(&inner, k); inner.n = (unsigned)k; aligned &= ((unsigned long)&inner % 64) == 0; st.n += (unsigned)sum(&inner); }
    return aligned * 1000000 + (long)sum(&st) * 100 + pad + (long)_Alignof(State) + (long)sizeof(State);
}
