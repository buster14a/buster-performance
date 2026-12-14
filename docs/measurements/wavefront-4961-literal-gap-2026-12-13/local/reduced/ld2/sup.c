long double ext_split(long double x, long double* y) { y[0] = x * 0.5L; y[1] = x * 0.25L; return x * 3; }
long double ext_comb(long double hi, long double lo, int k) { return hi * 10 + lo + k; }
