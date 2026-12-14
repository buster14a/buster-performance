// Pointer differences of a 12-byte record, the subtrahend loaded through an index, under live temporaries.
struct V { int a; int b; int c; };
long f1(long x1, long y1, struct V* p, struct V** q, long i) { return x1 * y1 + (p - q[i]); }
long f2(long x1, long y1, long x2, long y2, struct V* p, struct V** q, long i) { return x1 * y1 + (x2 * y2 + (p - q[i])); }
long f3(long x1, long y1, long x2, long y2, long x3, long y3, struct V* p, struct V** q, long i) { return x1 * y1 + (x2 * y2 + (x3 * y3 + (p - q[i]))); }
long f4(long x1, long y1, long x2, long y2, long x3, long y3, struct V* p, struct V** q, long i, long x4) { return x1 * y1 + (x2 * y2 + (x3 * y3 + (x4 * x4 + (p - q[i])))); }
long f5(long x1, long y1, long x2, long y2, long x3, long y3, struct V* p, struct V** q, long i, long x4) { return x1 * y1 + (x2 * y2 + (x3 * y3 + (x4 * x4 + (x1 * x2 + (p - q[i]))))); }
long f6(long x1, long y1, long x2, long y2, long x3, long y3, struct V* p, struct V** q, long i, long x4) { return x1 * y1 + (x2 * y2 + (x3 * y3 + (x4 * x4 + (x1 * x2 + (x2 * x3 + (p - q[i])))))); }
long f7(long x1, long y1, long x2, long y2, long x3, long y3, struct V* p, struct V** q, long i, long x4) { return x1 * y1 + (x2 * y2 + (x3 * y3 + (x4 * x4 + (x1 * x2 + (x2 * x3 + (x3 * x4 + (p - q[i]))))))); }
long f8(long x1, long y1, long x2, long y2, long x3, long y3, struct V* p, struct V** q, long i, long x4) { return x1 * y1 + (x2 * y2 + (x3 * y3 + (x4 * x4 + (x1 * x2 + (x2 * x3 + (x3 * x4 + (x4 * x1 + (p - q[i])))))))); }
long g1(struct V* p, struct V** q, long i, long j) { return (p - q[i]) * (p - q[j]); }
long g2(struct V* p, struct V** q, long i, long j, long k) { return (p - q[i]) * ((p - q[j]) + (p - q[k])); }
long g3(struct V* p, struct V** q, long i, long j, long k) { return (p - q[i]) + ((p - q[j]) * ((p - q[k]) - (q[j] - q[i]))); }
long g4(struct V* p, struct V** q, long i, long j, long k) { return (p - q[i]) + ((p - q[j]) * ((p - q[k]) - (q[j] - q[i]) * ((q[k] - q[j]) + (q[i] - q[k])))); }
