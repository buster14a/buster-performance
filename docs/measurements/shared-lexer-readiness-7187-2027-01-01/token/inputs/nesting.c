#define DOUBLE(x) ((x) + (x))
#define CALL(f,x) f(x)
#define SELECT(a,b) ((a) ? (b) : (a))
#define APPLY CALL
#define V(x,...) ((x) + (__VA_ARGS__))
#define U 2
int a = APPLY(DOUBLE, SELECT(1, U));
int b = V(3, V(4,5));
int c = DOUBLE(DOUBLE(7));
