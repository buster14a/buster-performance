# issue: 6288
# on: cc O2
# what: tokens after a compound literal in a _Generic arm are kept
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
int f(int x) { return _Generic(x, int: (int[]){ 8, 9 }[1]); }
int main(void) { printf("%d\n", f(0)); return 0; }
E
same a.c
