#include <stdio.h>
typedef _Atomic _Bool ab; struct M { int pad; ab m; ab arr[3]; }; ab g, pg; struct M gm; int two = 2, i1 = 1;
static unsigned raw(void* p) { return *(volatile unsigned char*)p; }
__attribute__((noinline)) int add2_g(ab* p, struct M* s) { return g += two; }
__attribute__((noinline)) int add2_p(ab* p, struct M* s) { return ((*p)) += two; }
__attribute__((noinline)) int add2_m(ab* p, struct M* s) { return s->m += two; }
__attribute__((noinline)) int add2_a(ab* p, struct M* s) { return s->arr[i1] += two; }
__attribute__((noinline)) int add2_t(ab* p, struct M* s) { return (*(__typeof__(g)*)p) += two; }
__attribute__((noinline)) int add2_q(ab* p, struct M* s) { return (*(i1 ? p : &g)) += two; }
__attribute__((noinline)) int sub2_g(ab* p, struct M* s) { return g -= two; }
__attribute__((noinline)) int sub2_p(ab* p, struct M* s) { return ((*p)) -= two; }
__attribute__((noinline)) int sub2_m(ab* p, struct M* s) { return s->m -= two; }
__attribute__((noinline)) int sub2_a(ab* p, struct M* s) { return s->arr[i1] -= two; }
__attribute__((noinline)) int sub2_t(ab* p, struct M* s) { return (*(__typeof__(g)*)p) -= two; }
__attribute__((noinline)) int sub2_q(ab* p, struct M* s) { return (*(i1 ? p : &g)) -= two; }
__attribute__((noinline)) int sub1_g(ab* p, struct M* s) { return g -= i1; }
__attribute__((noinline)) int sub1_p(ab* p, struct M* s) { return ((*p)) -= i1; }
__attribute__((noinline)) int sub1_m(ab* p, struct M* s) { return s->m -= i1; }
__attribute__((noinline)) int sub1_a(ab* p, struct M* s) { return s->arr[i1] -= i1; }
__attribute__((noinline)) int sub1_t(ab* p, struct M* s) { return (*(__typeof__(g)*)p) -= i1; }
__attribute__((noinline)) int sub1_q(ab* p, struct M* s) { return (*(i1 ? p : &g)) -= i1; }
__attribute__((noinline)) int xor2_g(ab* p, struct M* s) { return g ^= two; }
__attribute__((noinline)) int xor2_p(ab* p, struct M* s) { return ((*p)) ^= two; }
__attribute__((noinline)) int xor2_m(ab* p, struct M* s) { return s->m ^= two; }
__attribute__((noinline)) int xor2_a(ab* p, struct M* s) { return s->arr[i1] ^= two; }
__attribute__((noinline)) int xor2_t(ab* p, struct M* s) { return (*(__typeof__(g)*)p) ^= two; }
__attribute__((noinline)) int xor2_q(ab* p, struct M* s) { return (*(i1 ? p : &g)) ^= two; }
__attribute__((noinline)) int xor3_g(ab* p, struct M* s) { return g ^= 3; }
__attribute__((noinline)) int xor3_p(ab* p, struct M* s) { return ((*p)) ^= 3; }
__attribute__((noinline)) int xor3_m(ab* p, struct M* s) { return s->m ^= 3; }
__attribute__((noinline)) int xor3_a(ab* p, struct M* s) { return s->arr[i1] ^= 3; }
__attribute__((noinline)) int xor3_t(ab* p, struct M* s) { return (*(__typeof__(g)*)p) ^= 3; }
__attribute__((noinline)) int xor3_q(ab* p, struct M* s) { return (*(i1 ? p : &g)) ^= 3; }
__attribute__((noinline)) int and2_g(ab* p, struct M* s) { return g &= two; }
__attribute__((noinline)) int and2_p(ab* p, struct M* s) { return ((*p)) &= two; }
__attribute__((noinline)) int and2_m(ab* p, struct M* s) { return s->m &= two; }
__attribute__((noinline)) int and2_a(ab* p, struct M* s) { return s->arr[i1] &= two; }
__attribute__((noinline)) int and2_t(ab* p, struct M* s) { return (*(__typeof__(g)*)p) &= two; }
__attribute__((noinline)) int and2_q(ab* p, struct M* s) { return (*(i1 ? p : &g)) &= two; }
__attribute__((noinline)) int or2_g(ab* p, struct M* s) { return g |= two; }
__attribute__((noinline)) int or2_p(ab* p, struct M* s) { return ((*p)) |= two; }
__attribute__((noinline)) int or2_m(ab* p, struct M* s) { return s->m |= two; }
__attribute__((noinline)) int or2_a(ab* p, struct M* s) { return s->arr[i1] |= two; }
__attribute__((noinline)) int or2_t(ab* p, struct M* s) { return (*(__typeof__(g)*)p) |= two; }
__attribute__((noinline)) int or2_q(ab* p, struct M* s) { return (*(i1 ? p : &g)) |= two; }
__attribute__((noinline)) int or6_g(ab* p, struct M* s) { return g |= 6; }
__attribute__((noinline)) int or6_p(ab* p, struct M* s) { return ((*p)) |= 6; }
__attribute__((noinline)) int or6_m(ab* p, struct M* s) { return s->m |= 6; }
__attribute__((noinline)) int or6_a(ab* p, struct M* s) { return s->arr[i1] |= 6; }
__attribute__((noinline)) int or6_t(ab* p, struct M* s) { return (*(__typeof__(g)*)p) |= 6; }
__attribute__((noinline)) int or6_q(ab* p, struct M* s) { return (*(i1 ? p : &g)) |= 6; }
__attribute__((noinline)) int postinc_g(ab* p, struct M* s) { return g++; }
__attribute__((noinline)) int postinc_p(ab* p, struct M* s) { return ((*p))++; }
__attribute__((noinline)) int postinc_m(ab* p, struct M* s) { return s->m++; }
__attribute__((noinline)) int postinc_a(ab* p, struct M* s) { return s->arr[i1]++; }
__attribute__((noinline)) int postinc_t(ab* p, struct M* s) { return (*(__typeof__(g)*)p)++; }
__attribute__((noinline)) int postinc_q(ab* p, struct M* s) { return (*(i1 ? p : &g))++; }
__attribute__((noinline)) int preinc_g(ab* p, struct M* s) { return ++g; }
__attribute__((noinline)) int preinc_p(ab* p, struct M* s) { return ++((*p)); }
__attribute__((noinline)) int preinc_m(ab* p, struct M* s) { return ++s->m; }
__attribute__((noinline)) int preinc_a(ab* p, struct M* s) { return ++s->arr[i1]; }
__attribute__((noinline)) int preinc_t(ab* p, struct M* s) { return ++(*(__typeof__(g)*)p); }
__attribute__((noinline)) int preinc_q(ab* p, struct M* s) { return ++(*(i1 ? p : &g)); }
__attribute__((noinline)) int postdec_g(ab* p, struct M* s) { return g--; }
__attribute__((noinline)) int postdec_p(ab* p, struct M* s) { return ((*p))--; }
__attribute__((noinline)) int postdec_m(ab* p, struct M* s) { return s->m--; }
__attribute__((noinline)) int postdec_a(ab* p, struct M* s) { return s->arr[i1]--; }
__attribute__((noinline)) int postdec_t(ab* p, struct M* s) { return (*(__typeof__(g)*)p)--; }
__attribute__((noinline)) int postdec_q(ab* p, struct M* s) { return (*(i1 ? p : &g))--; }
__attribute__((noinline)) int predec_g(ab* p, struct M* s) { return --g; }
__attribute__((noinline)) int predec_p(ab* p, struct M* s) { return --((*p)); }
__attribute__((noinline)) int predec_m(ab* p, struct M* s) { return --s->m; }
__attribute__((noinline)) int predec_a(ab* p, struct M* s) { return --s->arr[i1]; }
__attribute__((noinline)) int predec_t(ab* p, struct M* s) { return --(*(__typeof__(g)*)p); }
__attribute__((noinline)) int predec_q(ab* p, struct M* s) { return --(*(i1 ? p : &g)); }
__attribute__((noinline)) int mul2_g(ab* p, struct M* s) { return g *= two; }
__attribute__((noinline)) int mul2_p(ab* p, struct M* s) { return ((*p)) *= two; }
__attribute__((noinline)) int mul2_m(ab* p, struct M* s) { return s->m *= two; }
__attribute__((noinline)) int mul2_a(ab* p, struct M* s) { return s->arr[i1] *= two; }
__attribute__((noinline)) int mul2_t(ab* p, struct M* s) { return (*(__typeof__(g)*)p) *= two; }
__attribute__((noinline)) int mul2_q(ab* p, struct M* s) { return (*(i1 ? p : &g)) *= two; }
__attribute__((noinline)) int shl1_g(ab* p, struct M* s) { return g <<= i1; }
__attribute__((noinline)) int shl1_p(ab* p, struct M* s) { return ((*p)) <<= i1; }
__attribute__((noinline)) int shl1_m(ab* p, struct M* s) { return s->m <<= i1; }
__attribute__((noinline)) int shl1_a(ab* p, struct M* s) { return s->arr[i1] <<= i1; }
__attribute__((noinline)) int shl1_t(ab* p, struct M* s) { return (*(__typeof__(g)*)p) <<= i1; }
__attribute__((noinline)) int shl1_q(ab* p, struct M* s) { return (*(i1 ? p : &g)) <<= i1; }
__attribute__((noinline)) int set2_g(ab* p, struct M* s) { return g = two; }
__attribute__((noinline)) int set2_p(ab* p, struct M* s) { return ((*p)) = two; }
__attribute__((noinline)) int set2_m(ab* p, struct M* s) { return s->m = two; }
__attribute__((noinline)) int set2_a(ab* p, struct M* s) { return s->arr[i1] = two; }
__attribute__((noinline)) int set2_t(ab* p, struct M* s) { return (*(__typeof__(g)*)p) = two; }
__attribute__((noinline)) int set2_q(ab* p, struct M* s) { return (*(i1 ? p : &g)) = two; }
int main(void)
{
  for (int v = 0; v < 2; v++) { int r;
    g = v; r = add2_g(&pg, &gm); printf("add2_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = add2_p(&pg, &gm); printf("add2_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = add2_m(&pg, &gm); printf("add2_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = add2_a(&pg, &gm); printf("add2_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = add2_t(&pg, &gm); printf("add2_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = add2_q(&pg, &gm); printf("add2_q %d: %d %u\n", v, r, raw(&pg));
    g = v; r = sub2_g(&pg, &gm); printf("sub2_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = sub2_p(&pg, &gm); printf("sub2_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = sub2_m(&pg, &gm); printf("sub2_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = sub2_a(&pg, &gm); printf("sub2_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = sub2_t(&pg, &gm); printf("sub2_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = sub2_q(&pg, &gm); printf("sub2_q %d: %d %u\n", v, r, raw(&pg));
    g = v; r = sub1_g(&pg, &gm); printf("sub1_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = sub1_p(&pg, &gm); printf("sub1_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = sub1_m(&pg, &gm); printf("sub1_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = sub1_a(&pg, &gm); printf("sub1_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = sub1_t(&pg, &gm); printf("sub1_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = sub1_q(&pg, &gm); printf("sub1_q %d: %d %u\n", v, r, raw(&pg));
    g = v; r = xor2_g(&pg, &gm); printf("xor2_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = xor2_p(&pg, &gm); printf("xor2_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = xor2_m(&pg, &gm); printf("xor2_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = xor2_a(&pg, &gm); printf("xor2_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = xor2_t(&pg, &gm); printf("xor2_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = xor2_q(&pg, &gm); printf("xor2_q %d: %d %u\n", v, r, raw(&pg));
    g = v; r = xor3_g(&pg, &gm); printf("xor3_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = xor3_p(&pg, &gm); printf("xor3_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = xor3_m(&pg, &gm); printf("xor3_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = xor3_a(&pg, &gm); printf("xor3_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = xor3_t(&pg, &gm); printf("xor3_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = xor3_q(&pg, &gm); printf("xor3_q %d: %d %u\n", v, r, raw(&pg));
    g = v; r = and2_g(&pg, &gm); printf("and2_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = and2_p(&pg, &gm); printf("and2_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = and2_m(&pg, &gm); printf("and2_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = and2_a(&pg, &gm); printf("and2_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = and2_t(&pg, &gm); printf("and2_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = and2_q(&pg, &gm); printf("and2_q %d: %d %u\n", v, r, raw(&pg));
    g = v; r = or2_g(&pg, &gm); printf("or2_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = or2_p(&pg, &gm); printf("or2_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = or2_m(&pg, &gm); printf("or2_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = or2_a(&pg, &gm); printf("or2_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = or2_t(&pg, &gm); printf("or2_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = or2_q(&pg, &gm); printf("or2_q %d: %d %u\n", v, r, raw(&pg));
    g = v; r = or6_g(&pg, &gm); printf("or6_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = or6_p(&pg, &gm); printf("or6_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = or6_m(&pg, &gm); printf("or6_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = or6_a(&pg, &gm); printf("or6_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = or6_t(&pg, &gm); printf("or6_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = or6_q(&pg, &gm); printf("or6_q %d: %d %u\n", v, r, raw(&pg));
    g = v; r = postinc_g(&pg, &gm); printf("postinc_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = postinc_p(&pg, &gm); printf("postinc_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = postinc_m(&pg, &gm); printf("postinc_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = postinc_a(&pg, &gm); printf("postinc_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = postinc_t(&pg, &gm); printf("postinc_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = postinc_q(&pg, &gm); printf("postinc_q %d: %d %u\n", v, r, raw(&pg));
    g = v; r = preinc_g(&pg, &gm); printf("preinc_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = preinc_p(&pg, &gm); printf("preinc_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = preinc_m(&pg, &gm); printf("preinc_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = preinc_a(&pg, &gm); printf("preinc_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = preinc_t(&pg, &gm); printf("preinc_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = preinc_q(&pg, &gm); printf("preinc_q %d: %d %u\n", v, r, raw(&pg));
    g = v; r = postdec_g(&pg, &gm); printf("postdec_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = postdec_p(&pg, &gm); printf("postdec_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = postdec_m(&pg, &gm); printf("postdec_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = postdec_a(&pg, &gm); printf("postdec_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = postdec_t(&pg, &gm); printf("postdec_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = postdec_q(&pg, &gm); printf("postdec_q %d: %d %u\n", v, r, raw(&pg));
    g = v; r = predec_g(&pg, &gm); printf("predec_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = predec_p(&pg, &gm); printf("predec_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = predec_m(&pg, &gm); printf("predec_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = predec_a(&pg, &gm); printf("predec_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = predec_t(&pg, &gm); printf("predec_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = predec_q(&pg, &gm); printf("predec_q %d: %d %u\n", v, r, raw(&pg));
    g = v; r = mul2_g(&pg, &gm); printf("mul2_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = mul2_p(&pg, &gm); printf("mul2_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = mul2_m(&pg, &gm); printf("mul2_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = mul2_a(&pg, &gm); printf("mul2_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = mul2_t(&pg, &gm); printf("mul2_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = mul2_q(&pg, &gm); printf("mul2_q %d: %d %u\n", v, r, raw(&pg));
    g = v; r = shl1_g(&pg, &gm); printf("shl1_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = shl1_p(&pg, &gm); printf("shl1_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = shl1_m(&pg, &gm); printf("shl1_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = shl1_a(&pg, &gm); printf("shl1_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = shl1_t(&pg, &gm); printf("shl1_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = shl1_q(&pg, &gm); printf("shl1_q %d: %d %u\n", v, r, raw(&pg));
    g = v; r = set2_g(&pg, &gm); printf("set2_g %d: %d %u\n", v, r, raw(&g));
    pg = v; r = set2_p(&pg, &gm); printf("set2_p %d: %d %u\n", v, r, raw(&pg));
    gm.m = v; r = set2_m(&pg, &gm); printf("set2_m %d: %d %u\n", v, r, raw(&gm.m));
    gm.arr[1] = v; r = set2_a(&pg, &gm); printf("set2_a %d: %d %u\n", v, r, raw(&gm.arr[1]));
    pg = v; r = set2_t(&pg, &gm); printf("set2_t %d: %d %u\n", v, r, raw(&pg));
    pg = v; r = set2_q(&pg, &gm); printf("set2_q %d: %d %u\n", v, r, raw(&pg));
  }
  return 0;
}
