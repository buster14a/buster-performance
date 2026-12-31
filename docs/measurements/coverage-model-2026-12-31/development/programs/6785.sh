# issue: 6785
# on: cc O2
# what: using a statement expression with no value as an int compiles without a message
. "$LIB"
cat > a.c <<'E'
int f(int v) { int x = ({ v; { } }); return x; }
E
diagnosed a.c -std=gnu17
