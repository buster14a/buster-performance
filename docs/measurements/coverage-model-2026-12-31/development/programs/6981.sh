# issue: 6981
# on: cc O2
# what: a struct defined in __typeof__(sizeof(...)) is usable behind the declaration
. "$LIB"
cat > a.c <<'E'
extern __typeof__(sizeof(struct S { int a; })) x;
int y = sizeof(struct S);
E
compiles a.c
