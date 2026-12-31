# issue: 6799
# on: cc O2
# what: stringizing a retained GNU variadic comma keeps the space after it
. "$LIB"
cat > a.c <<'E'
int puts(const char *);
#define S1(...) #__VA_ARGS__
#define S(...) S1(__VA_ARGS__)
#define J(a, ...) a, ##__VA_ARGS__
int main(void) { puts(S(J(7, 8, 9))); return 0; }
E
same a.c
