# issue: 6618
# on: cc O2
# what: a malformed #define with a # operator before a non-parameter is accepted without a message
. "$LIB"
cat > a.c <<'E'
#define A(x) #y
int x;
E
diagnosed a.c
