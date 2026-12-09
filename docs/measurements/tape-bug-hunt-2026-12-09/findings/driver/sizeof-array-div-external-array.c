/* plain -c: -Wsizeof-array-div (on by default) in the full pipeline and clang */
struct P { int x, y; };
int table[4];
extern int other[8];
struct P points[4];
int count(void) { return sizeof(table) / sizeof(short); }
int count_extern(void) { return sizeof other / sizeof(long); }
int count_struct(void) { return sizeof(points) / sizeof(int); }
int sum(void) { int s = 0; for (unsigned i = 0; i < sizeof(table) / sizeof(short); i++) s += i; return s; }
