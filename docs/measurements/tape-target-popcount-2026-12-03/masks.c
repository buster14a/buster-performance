int word32(unsigned x) { return __builtin_popcount(x); }
int word64(unsigned long x) { return __builtin_popcountl(x); }
int wide64(unsigned long long x) { return __builtin_popcountll(x); }
__attribute__((target("no-popcnt"))) int without(unsigned long x) { return __builtin_popcountl(x); }
__attribute__((target("no-popcnt"))) int earlier(unsigned long);
int earlier(unsigned long x) { return __builtin_popcountl(x); }
int later(unsigned long x) { return __builtin_popcountl(x); }
