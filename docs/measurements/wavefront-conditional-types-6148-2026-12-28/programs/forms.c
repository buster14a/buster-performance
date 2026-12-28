int printf(const char *, ...);
enum { E0 }; typedef long T; struct S { int a, b; };
static inline __attribute__((always_inline)) void *nul(void) { return (void *)0; }
#define STEP(e) (int)((char *)((e) + 1) - (char *)(e))
#define P(...) printf("%d %s\n", STEP((__VA_ARGS__)), #__VA_ARGS__)
int main(int argc, char **argv)
{
    int x = argc, c = argc > 5, i[4], *ip = i; void *vp = i; struct S s[2], *sp = s; int (*rp)[3] = (void *)i;
#define ALL(z) P(c ? z : ip); P(!c ? ip : z); P(c ? z : sp); P(1 ? ip : z); P(0 ? z : rp); P(z ?: ip); P(ip ?: z); P(c ? x : 0 ? z : ip); P(c ? z : c ? z : ip); P(c ? (c ? z : ip) : sp)
#define ONE(z) P(c ? z : ip); P(!c ? ip : z); P(1 ? ip : z); P(0 ? z : rp); P(c ? z : c ? z : ip)
    ONE((x, (void *)0)); ONE((x, ((void *)0))); ONE(((x, (void *)0))); ONE((0, (void *)0)); ONE((x, (void *)(2 - 2)));
    ONE(({ (void *)0; })); ONE((vp = (void *)0)); ONE(nul()); ONE((void *)nul()); ONE((c, x ? (void *)0 : (void *)0));
    ONE(__extension__ (void *)0); ONE((__extension__ (void *)0)); ONE((void *)__extension__ 0); ONE((__extension__ ((void *)0)));
    ONE(_Generic(x, int: (void *)0, default: ip)); ONE((void *)_Generic(x, int: 0, default: 1));
    ONE((void *)(T)0); ONE((void *)(int)0.0); ONE((void *)((int)0.0 * 2)); ONE((void *)(unsigned long)0.0); ONE((void *)(T)0.0); ONE((void *)(int)(0.0)); ONE((void *)(0 + (int)0.0));
    ONE((void *)E0); ONE((void *)(E0 * 3)); ONE((void *)(sizeof(int) - 4)); ONE((void *)(sizeof(x) - sizeof(int))); ONE((void *)__builtin_offsetof(struct S, a)); ONE((void *)(_Alignof(int) - 4));
    ONE((void *)!1); ONE((void *)~-1); ONE((void *)+0); ONE((void *)-0); ONE((void *)'\0'); ONE((void *)0L); ONE((void *)0ull); ONE((void *)0x0); ONE((void *)(char)256); ONE((void *)(_Bool)0);
    ONE((void *)(1 ? 0 : 5)); ONE((void *)(1 ? 0 : x)); ONE((void *)(0 && x)); ONE((void *)(1 == 2)); ONE((void *)(0 / 3)); ONE((void *)(5 >> 3)); ONE((void *)(1 - 1ull)); ONE((void *)(0.0 == 1.0));
    ONE((const void *)0); ONE((volatile void *)0); ONE((void *const)0); ONE((void *)(void *)0); ONE((void *)(int *)0); ONE((void *)(long)(void *)0); ONE((void *)&((struct S *)0)->a); ONE(&*(void *)0); ONE((void *)0 + 0);
    ONE((void *)1); ONE((void *)"a"); ONE((void *)x); ONE((void *)(x * 0)); ONE((void *)(x & 0)); ONE((void *)i); ONE(vp); ONE((void *)&vp); ONE(argv[0] ? vp : vp);
    ONE((__typeof__(vp))0); ONE((__typeof__(void) *)0); ONE((void *)(__typeof__(x))0); ONE((void *)(int)sizeof(struct { char c[1]; }) - 1);
    P((void *)0 ?: ip); P(((void *)0) ?: ip); P((void *)(2 - 2) ?: ip); P((void *)(int)0.0 ?: ip); P((x, (void *)0) ?: ip); P(x, (void *)0 ?: ip); P(ip ?: (void *)0); P(vp ?: ip); P(ip ?: vp); P((void *)x ?: ip); P(c ? (void *)0 ?: ip : ip);
    P((c ? (void *)0 : (void *)0) ?: ip); int r = 0; void *q; (void)r; P((q = (void *)0) ?: ip); P(0 ?: ip); P(ip ?: 0); P(c ? 0 : ip); P(c ? ip : 0); P(c ? 0L : sp); P(c ? E0 : sp); P(c ? (1 - 1) : sp);
    int *a[2] = { (void *)0 ?: ip, c ? (void *)0 : ip }; printf("%d\n", a[0] == ip && a[1] == ip);
    return 0;
}
