# issue: 6691
# on: cc O2
# what: a packed enum has the smallest type that holds its enumerators
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
enum H { A, B } __attribute__((packed));
struct S { char c; enum H h; };
int main(void) { printf("%d %d\n", (int)sizeof(enum H), (int)sizeof(struct S)); return 0; }
E
same a.c
