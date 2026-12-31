# issue: 6699
# on: cc O2
# what: casts to a union in static initializers are refused
. "$LIB"
cat > a.c <<'E'
typedef union U { int i; unsigned u; } U;
U one[] = { (U)3 };
static U two = (U)5u;
E
compiles a.c
