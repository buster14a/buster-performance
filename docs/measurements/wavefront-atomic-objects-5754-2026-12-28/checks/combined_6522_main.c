#include <stdio.h>
#include <pthread.h>
typedef __int128 W; typedef unsigned __int128 U; typedef long double E;
struct N { long v; struct N* next; }; struct S { char c; _Atomic short h[3]; struct N* _Atomic p[2]; _Atomic(_Bool) b; _Atomic float f; };
int count(void), add_h(struct S*, W), and_h(struct S*, W), shl_h(struct S*, W), bool_x(struct S*, W), mix2(struct S*, _Atomic W*, struct N*); long div_l(_Atomic long*, W); unsigned or_u(_Atomic unsigned*, U); float ld_f(struct S*, E);
struct N *add_p(struct S*, int), *sub_p(struct S*, W), *post_p(struct S*), *pre_p(struct S*), *mix(struct S*, _Atomic short*, W); void loop(struct S*, _Atomic long*, _Atomic W*, int);
enum { TURNS = 20000, STEPS = 4 * TURNS };
static struct N a[400], b[STEPS + 1]; static struct S t = { .p = { b, b + STEPS } }; // from one end of b to the other
static _Atomic long l; static _Atomic W w;
static void* go(void* x) { loop(&t, &l, &w, TURNS); return x; }
int main(void) {
  struct S s = { 1, { 100, 200, 3 }, { a + 10, a + 20 }, 1, 2.5f }; _Atomic long d = 1000; _Atomic unsigned u = 5; _Atomic short n = 7; _Atomic W big = 50;
  printf("%d", add_h(&s, ((W)1 << 100) + 5)); printf(" %d", s.h[1]); printf(" %d", and_h(&s, ((W)1 << 90) + 0xf0)); printf(" %d", shl_h(&s, 4)); printf(" %ld", div_l(&d, (W)-7));
  printf(" %u", or_u(&u, ((U)1 << 80) | 0x100)); printf(" %d", bool_x(&s, (W)1 << 70)); printf(" %g", ld_f(&s, 1.5L));
  printf(" | %d", (int)(add_p(&s, -3) - a)); printf(" %d", (int)(sub_p(&s, -100) - a)); printf(" %d", (int)(post_p(&s) - a)); printf(" %d", (int)(pre_p(&s) - a));
  printf(" %d", (int)(mix(&s, &n, ((W)1 << 64) + 4) - a)); printf(" %d", mix2(&s, &big, a)); printf(" | %d %d %d %d\n", count(), n, (int)(s.p[0] - a), (int)(W)big);
  pthread_t th[4]; for (int i = 0; i < 4; i++) pthread_create(th + i, 0, go, 0); for (int i = 0; i < 4; i++) pthread_join(th[i], 0);
  printf("%ld %ld %ld %d %ld\n", (long)(t.p[0] - b), (long)(t.p[1] - b), (long)l, t.h[2], (long)w);
}
