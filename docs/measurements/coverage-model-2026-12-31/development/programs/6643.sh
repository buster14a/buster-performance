# issue: 6643
# on: cc
# what: a constant large flexible-array offsetof keeps its 64-bit value in a function
. "$LIB"
cat > a.c <<'E'
extern int printf(const char *, ...);
struct block { int len; int data[]; };
unsigned long s = __builtin_offsetof(struct block, data[1073741824]);
unsigned long f(void) { return __builtin_offsetof(struct block, data[1073741824]); }
unsigned long g(unsigned long n) { return __builtin_offsetof(struct block, data[n]); }
int main(void)
{
    printf("%lu %lu %lu\n", s, f(), g(1073741824));
    return 0;
}
E
same a.c -- -std=c17
