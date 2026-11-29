#define debug(...) fprintf(stderr, __VA_ARGS__)
#define report(test, ...) ((test) ? puts(#test) : printf(__VA_ARGS__))
debug("Flag"); debug("X = %d\n", x); report(x>y, "x is %d but y is %d", x, y);
#define e(fmt, args...) f(fmt, ## args)
#define g(fmt, ...) f(fmt, ## __VA_ARGS__)
#define h(...) f(0, ## __VA_ARGS__)
#define k(fmt, ...) f(fmt, __VA_ARGS__)
e("a") e("a", 1) e("a", 1, 2) e("a",) g("b") g("b", 1) g("b",) g("b", , ) h() h(1) h(1, 2) h(,) k("c") k("c", 1) k("c",)
#define count(...) n(__VA_ARGS__, 3, 2, 1, 0)
#define n(a, b, c, d, ...) d
count() count(x) count(x, y) count(x, y, z)
#define first(a, ...) a
#define rest(a, ...) __VA_ARGS__
first(1) first(1, 2) first() rest(1) rest(1, 2, 3) rest(1, (2, 3), 4)
#define va(...) [__VA_ARGS__]
va() va( ) va(,) va(a) va((a, b), c)
#define named(x, y...) x: y
named(1) named(1, 2, 3)
