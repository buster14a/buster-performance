# issue: 6890
# on: cc O2
# what: an unsized automatic array with an anonymous member struct initializer gets too many elements
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
struct B { int q; struct { int x, y; }; int z; };
int f(void) { struct B x[] = { 1, { 2, 3 }, 4, 5, { 6, 7 }, 8 }; return sizeof x / sizeof x[0]; }
int main(void) { printf("%d\n", f()); return 0; }
E
same a.c
