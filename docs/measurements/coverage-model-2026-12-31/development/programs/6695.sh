# issue: 6695
# on: cc O2
# what: a parameter cannot be used in a later parameter's size expression
. "$LIB"
cat > a.c <<'E'
int g(int n, int m[sizeof n]) { return m[0]; }
E
compiles a.c
