union quiet { long double f; int : 7; };
union quiet make(long double x) { union quiet q; q.f = x; return q; }
