# issue: 6793
# on: cc O2
# what: target("avx2") and target("avx512f") functions return wide vectors through a hidden pointer at baseline
. "$LIB"
cat > vec.c <<'E'
typedef long V4 __attribute__((vector_size(32)));
typedef long V8 __attribute__((vector_size(64)));
__attribute__((target("avx2"))) V4 add4(V4 a, V4 b) { return a + b; }
__attribute__((target("avx512f"))) V8 add8(V8 a, V8 b) { return a + b; }
E
cat > main.c <<'E'
#include <stdio.h>
typedef long V4 __attribute__((vector_size(32)));
typedef long V8 __attribute__((vector_size(64)));
extern __attribute__((target("avx2"))) V4 add4(V4, V4);
extern __attribute__((target("avx512f"))) V8 add8(V8, V8);
__attribute__((target("avx2"), noinline)) long call4(void)
{
    V4 a = { 1, 2, 3, 4 }, b = { 10, 20, 30, 40 };
    V4 r = add4(a, b);
    return r[0] + r[1] + r[2] + r[3];
}
__attribute__((target("avx512f"), noinline)) long call8(void)
{
    V8 c = { 1, 2, 3, 4, 5, 6, 7, 8 }, d = { 10, 20, 30, 40, 50, 60, 70, 80 };
    V8 s = add8(c, d);
    return s[0] + s[1] + s[2] + s[3] + s[4] + s[5] + s[6] + s[7];
}
int main(void)
{
    printf("%ld %ld\n", call4(), call8());
    return 0;
}
E
limited $T -march=x86-64 -c vec.c -o vec.o > ours.log 2>&1 || wrong "compile failed: $(head -1 ours.log)"
$CLANG -O0 -w -march=x86-64 -c main.c -o main.o > main.log 2>&1 || unsure "clang can't build caller: $(head -1 main.log)"
$CLANG main.o vec.o -o prog >> main.log 2>&1 || wrong "link failed: $(head -1 main.log)"
answer prog
printf '110 396\nstatus 0\n' > expected
cmp -s prog.out expected || wrong "$(tr '\n' ' ' < prog.out | cut -c1-120) instead of 110 396"
right "returns both wide vectors in registers"
