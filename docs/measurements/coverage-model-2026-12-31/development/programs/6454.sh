# issue: 6454
# on: cc O2
# what: an if with a 128-bit constant zero condition keeps a reference to code that can never run
. "$LIB"
cat > a.c <<'E'
int missing(int);
int main(void) { if ((__int128)0) missing(0); return 0; }
E
undefined_like_clang a.c
