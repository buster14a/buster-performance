long h1(int s, long y) { return s ? -1 : y; }
long h2(int s, long y) { return s ? y : -1; }
long h3(int s, int i, long y) { return s ? i : y; }
long h4(int s, int i, long y) { return s ? y : i; }
double h5(int s, float f, double d) { return s ? f : d; }
double h6(int s, float f, double d) { return s ? d : f; }
double h7(int s, int i, double d) { return s ? i : d; }
double h8(int s, int i, double d) { return s ? d : i; }
float h9(int s, int i, float f) { return s ? i : f; }
unsigned long h10(int s, int i, unsigned long u) { return s ? i : u; }
long double h11(int s, double d, long double x) { return s ? d : x; }
long double h12(int s, double d, long double x) { return s ? x : d; }
long double h13(int s, int i, long double x) { return s ? i : x; }
long double h14(int s, long double x, long double y) { return s ? x : y; }
long double h15(int s, long double x) { return s ? x * 2 : x + 1; }
double h16(int s, long double x, double d) { return (s ? x : d) * 2; }
int h17(int s, long double x, long double y) { return (s ? x : y) > 1.5; }
