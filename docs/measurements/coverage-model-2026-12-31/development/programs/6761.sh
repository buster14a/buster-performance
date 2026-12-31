# issue: 6761
# on: cc O2
# what: extra tokens after the macro name in #ifdef are accepted without a message
. "$LIB"
cat > a.c <<'E'
#ifdef KEY trailing
#endif
int x;
E
diagnosed a.c
