#define cat(a,b) a ## b
#define xcat(a,b) cat(a,b)
#define hash_hash # ## #
#define mkstr(a) # a
#define in_between(a) mkstr(a)
#define join(c, d) in_between(c hash_hash d)
char p[] = join(x, y);
#define N 5
cat(N, N) xcat(N, N) cat(1, 2) cat(1., 5) cat(0x, 1F) cat(1e, 5) cat(a, 1) cat(., 5)
cat(<, <) cat(<<, =) cat(-, >) cat(+, +) cat(&, &) cat(=, =) cat(!, =) cat(|, =) cat(%, =)
cat(L, x) cat(u8, y) cat(, z) cat(z, ) cat(,)
#define c3(a, b, c) a ## b ## c
c3(1, 2, 3) c3(a, , c) c3(, b, ) c3(, , c) c3(x, y, )
#define INT64_C(c) c ## L
#define UINT64_C(c) c ## UL
INT64_C(9223372036854775807) UINT64_C(18446744073709551615) INT64_C(42) UINT64_C(0x7f)
#define glue(a, b) a ## b
#define xglue(a, b) glue(a, b)
#define HIGHLOW "hello"
#define LOW LOW ", world"
glue(HIGH, LOW); xglue(HIGH, LOW)
#define t(x,y,z) x ## y ## z
int j[] = { t(1,2,3), t(,4,5), t(6,,7), t(8,9,), t(10,,), t(,11,), t(,,12), t(,,) };
#define ptr(x) x ## _ptr
ptr(int) ptr(a) ptr()
