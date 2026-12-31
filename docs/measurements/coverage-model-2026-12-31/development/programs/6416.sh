# issue: 6416
# on: cc
# what: a macro call that an unbalanced ( in an argument lets end behind the expansion is refused
. "$LIB"
cat > a.c <<'E'
#define LP (
#define G(x) x
#define H(x) G(x)
int b = H(LP 1)) + 2;
int printf(const char *, ...);
int main(void) { printf("%d\n", b); return 0; }
E
same a.c
