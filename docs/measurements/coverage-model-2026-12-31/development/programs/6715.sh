# issue: 6715
# on: cc
# what: while (1) return 7; as a function's last statement loops for ever
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
int f(void) { while (1) return 7; }
int main(void) { printf("%d\n", f()); return 0; }
E
same a.c
