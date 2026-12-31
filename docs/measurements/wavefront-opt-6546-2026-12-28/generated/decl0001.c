extern int f4(void);
extern int a1, w17;
typedef volatile int T0;
struct Q { T0 value; long w; };
extern struct Q *box;
extern T0 data[], *ptr, datum;
extern T0 *get(void);
typedef __typeof__(*ptr) T1;
typedef T1 *Left;
typedef T1 Right[3];
typedef int (*Select)(Left restrict, Right);
extern int pair(Left, Right);
extern T0 data[5];
static inline int u(int x) { return f4() ^ x; }
int (*k)(int) = u;
Select callback = pair;
int g(Left p, Right q) { (void)*p; return *p - *p + callback(p, q); }
int h(int x) { int f4 = x; return f4 + (int)sizeof(data); }
int r(T0 *p) { return pair(p, data) ^ *p; }
