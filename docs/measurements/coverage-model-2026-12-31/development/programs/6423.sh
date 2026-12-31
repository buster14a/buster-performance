# issue: 6423
# on: cc O2
# what: a function named only where its value is not needed stays an undefined symbol
. "$LIB"
cat > a.c <<'E'
int feature(void);
int main(void) { return !feature; }
E
undefined_like_clang a.c
