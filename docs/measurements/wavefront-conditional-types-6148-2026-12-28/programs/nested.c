int printf(const char *, ...);
static int ia[4];
#define P(e) printf("%d%d%d ", (int)sizeof(*(e)), (int)((char *)((e) + 1) - (char *)(e)), (int)sizeof(__typeof__(*(e))));
int main(int argc, char **argv) { int c = argc, *ip = ia; (void)argv;
P(c ? (void *)0 : ip) P(c ? ip : (void *)0) P(c ? (void *)(0) : ip) P(c ? (void *)(1 - 1) : ip) P(c ? (void *)(0 * 1) : ip) P(c ? (void *)0L : ip) P(c ? (void *)(long)0 : ip)
P(c ? (void *)(0, 0) : ip) P(1 ? (void *)(0 * 3) : ip) P(c ? 0 : ip) P(c ? (0 * 3) : ip) P(c ? (void *)(c * 0) : ip)
printf("\n"); return 0; }
