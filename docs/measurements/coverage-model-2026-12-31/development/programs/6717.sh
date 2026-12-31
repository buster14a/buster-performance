# issue: 6717
# on: cc O2
# what: a comma in the middle operand of ?: ends an array initializer element
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
int f(int c) { int x[] = { c ? 1, 2 : 3, 4 }; return (int)sizeof x; }
int main(void) { printf("%d\n", f(1)); return 0; }
E
same a.c
