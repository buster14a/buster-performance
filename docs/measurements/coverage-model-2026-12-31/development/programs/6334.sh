# issue: 6334
# on: cc O2
# what: a brace-less value for a GNU designator range replaces whole elements instead of only the members it initializes
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
struct U { int k; union { struct { int a, b; }; struct { struct { int c; } q; int d; }; }; };
struct U v[2] = { [0].a = 4, [0 ... 1] = 7 };
int main(void) { printf("%d %d %d\n", v[0].k, v[0].a, v[0].b); return 0; }
E
same a.c
