typedef __int128 W; typedef unsigned __int128 U; typedef long double E;
struct N { long v; struct N* next; }; struct S { char c; _Atomic short h[3]; struct N* _Atomic p[2]; _Atomic(_Bool) b; _Atomic float f; };
static int calls; static int once(int v) { calls++; return v; } int count(void) { return calls; }
int add_h(struct S* s, W x) { return s->h[once(1)] += x; }
int and_h(struct S* s, W x) { return s->h[once(1)] &= x; }
int shl_h(struct S* s, W x) { return s->h[2] <<= x; }
long div_l(_Atomic long* p, W x) { return *p /= x; }
unsigned or_u(_Atomic unsigned* p, U x) { return *p |= x; }
int bool_x(struct S* s, W x) { return s->b ^= x; }
float ld_f(struct S* s, E x) { return s->f *= x; }
struct N* add_p(struct S* s, int n) { return s->p[once(1)] += once(n); }
struct N* sub_p(struct S* s, W n) { return s->p[once(1)] -= n; }
struct N* post_p(struct S* s) { return s->p[once(0)]++; }
struct N* pre_p(struct S* s) { return --s->p[once(0)]; }
struct N* mix(struct S* s, _Atomic short* n, W x) { return s->p[1] += *n += x; }
int mix2(struct S* s, _Atomic W* w, struct N* base) { return s->h[0] += (*w -= 2) + (s->p[0]++ - base); }
void loop(struct S* s, _Atomic long* l, _Atomic W* w, int n) { for (int i = 0; i < n; i++) { s->p[0]++; *l += (W)3; s->h[2] ^= (W)1; s->p[1] -= 1; if (i % 8 == 0) *w += 1; } }
