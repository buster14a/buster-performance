struct wrapped { long double v; };
struct wrapped make(long x) { struct wrapped w = { x }; return w; }
union both { long double f; long i; };
union both mk2(long x) { union both b; b.i = x; return b; }
union same { long double f; long double g; };
union same mk3(long double x) { union same b; b.f = x; return b; }
