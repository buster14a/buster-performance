# issue: 6572
# on: cc O2
# what: __builtin_complex is accepted in a static initializer
. "$LIB"
cat > a.c <<'E'
double _Complex z = __builtin_complex(2.0, 3.0);
E
compiles a.c -std=c17
