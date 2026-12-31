# issue: 6761
# on: cc O2
# what: extra tokens after the macro name in #ifdef are accepted without a message (without -std=c17, where both drivers have the message since 28 December)
. "$LIB"
cat > a.c <<'E'
#define KEY 1
#ifdef KEY trailing
int x;
#endif
int y;
E
diagnosed a.c -std=gnu17
