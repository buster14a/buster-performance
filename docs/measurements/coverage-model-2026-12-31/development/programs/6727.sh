# issue: 6727
# on: cc O2
# what: commas in parentheses count as elements of an array literal without a size
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
int f(int a, int b) { return a + b; }
int main(void) { printf("%d\n", (int)(sizeof((int[]){ f(1, 2), 3 }) / sizeof(int))); return 0; }
E
same a.c
