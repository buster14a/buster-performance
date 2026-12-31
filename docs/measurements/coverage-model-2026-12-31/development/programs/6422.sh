# issue: 6422
# on: cc O2
# what: __extension__ with nothing behind it is accepted in a struct member declaration
. "$LIB"
cat > a.c <<'E'
struct S { int a; __extension__; };
E
diagnosed a.c
