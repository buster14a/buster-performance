#define x 3
#define f(a) f(x * (a))
#undef x
#define x 2
#define g f
#define z z[0]
#define h g(~
#define m(a) a(w)
#define w 0,1
#define t(a) a
#define p() int
#define q(x) x
#define r(x,y) x ## y
#define str(x) # x
f(y+1) + f(f(z)) % t(t(g)(0) + t)(1);
g(x+(3,4)-w) | h 5) & m
(f)^m(m);
p() i[q()] = { q(1), r(2,3), r(4,), r(,5), r(,) };
char c[2][6] = { str(hello), str() };
#define AA BB
#define BB AA
AA BB
#define foo(x) x bar
#define bar(y) foo(y)
foo(1)(2)(3)
#define obj fn
#define fn(a) [a]
obj (1) obj
(2) obj;
#define EMPTY
#define LP (
#define RP )
#define CM ,
fn EMPTY (1) fn LP 2 RP t(fn CM 3)
#define two(a,b) <a|b>
#define apply(m, args) m args
apply(two, (1 CM 2)) two(LP 1 CM 2 RP, 3)
