# issue: 6416
# on: cc O2
# what: a macro call that an unbalanced ( in an argument lets end behind the expansion is refused (the report's form with #; its first form compiles at the report's own revision)
. "$LIB"
cat > a.c <<'E'
#define LP (
#define S1(x) #x
#define H(x) S1(x)
int printf(const char *, ...);
const char *s = H(LP 1)) ;
int main(void) { printf("%s\n", s); return 0; }
E
same a.c
