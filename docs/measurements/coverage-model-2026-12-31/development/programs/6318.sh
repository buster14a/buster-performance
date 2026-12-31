# issue: 6318
# on: cc O2
# what: an extern object that is only declared becomes an undefined symbol
. "$LIB"
cat > a.c <<'E'
extern int never_used;
int f(void) { return 1; }
E
undefined_like_clang a.c
