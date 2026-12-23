enum E { A };
typedef enum E T;
typedef int U __attribute__((aligned(64)));
typedef int N4 __attribute__((aligned(4)));
typedef long L __attribute__((may_alias));
struct S { T m; U u; N4 n; int ****deep; const int ***fits; const int ****over; const char *const (*tab)[3]; _Atomic(int *) ap; _Atomic int ai; int none[0]; int more[]; };
extern T x, *px;
extern const T cx;
extern T arr[4];
extern int *********nine;
int f(T a, const U *b, int (*cb)(const T *, void *), int n, int v[n], const char *restrict s);
const char *g(void);
const char *(*gp)(void);
T h(int);
extern L *pl;
int body(int a, const T *q) { T local = A; return a + (&local == q); }
