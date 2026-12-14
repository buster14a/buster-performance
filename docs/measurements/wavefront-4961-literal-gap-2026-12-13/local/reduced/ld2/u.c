long double ext_split(long double x, long double* y);
long double ext_comb(long double hi, long double lo, int k);
long double k1(long double x) { long double y[2]; ext_split(x, y); return y[0]; }
long double k2(long double x) { long double y[2]; ext_split(x, y); return y[1]; }
long double k3(long double x) { long double y[2], hi, lo; ext_split(x, y); hi = y[0]; lo = y[1]; return ext_comb(hi, lo, 1); }
long double k4(long double x) { long double y[2], hi, lo; ext_split(x, y); hi = y[0]; lo = y[1]; return -ext_comb(hi, lo, 1); }
long double k5(long double x) { unsigned n; long double y[2], hi, lo; n = (unsigned)ext_split(x, y); hi = y[0]; lo = y[1];
  switch (n & 3) { case 0: return ext_comb(hi, lo, 1); case 1: return ext_comb(lo, hi, 0); case 2: return -ext_comb(hi, lo, 1); case 3: default: return -ext_comb(lo, hi, 0); } }
long double k6(long double x) { return ext_comb(x, 0.0, 0); }
long double k7(long double x) { return -ext_comb(x, x, 2); }
