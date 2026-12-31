# issue: 6456
# on: cc O2
# what: an unused static object stays in the object and requires a function its initializer names
. "$LIB"
cat > a.c <<'E'
int missing(int);
static int (*const table[])(int) = { missing };
int main(void) { return 0; }
E
undefined_like_clang a.c
