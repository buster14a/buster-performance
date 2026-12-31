# issue: 6664
# on: cc O2
# what: a struct object initializes an object of a different struct type without a message
. "$LIB"
cat > a.c <<'E'
struct A { int a, b; };
struct B { int c, d; };
void f1(struct A a) { struct B b = a; }
E
diagnosed a.c
