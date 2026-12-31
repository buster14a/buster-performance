# issue: 6634
# on: cc
# what: a macro argument with unmatched parentheses is substituted even where an inner macro drops it
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
#define LIST 1)(2
#define DROP(a) 5 -
#define SHOW(x) (DROP(x) - 1)
int f(void) { return SHOW(LIST); }
int main(void) { printf("%d\n", f()); return 0; }
E
same a.c
