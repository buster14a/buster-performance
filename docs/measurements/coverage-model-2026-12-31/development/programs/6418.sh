# issue: 6418
# on: cc
# what: a macro named __has_feature is ignored in #if in favor of the built-in query
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
#define __has_feature(x) 1
#if __has_feature(zzz)
int which = 1;
#else
int which = 2;
#endif
int main(void) { printf("%d\n", which); return 0; }
E
same a.c -- -std=c17
