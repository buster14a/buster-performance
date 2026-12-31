# issue: 6636
# on: cc O2
# what: a comma in the middle operand of ?: in #if selects the wrong branch
. "$LIB"
cat > a.c <<'E'
#if 0 ? 1, 0 : 1
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
E
same a.c -- -std=c17
