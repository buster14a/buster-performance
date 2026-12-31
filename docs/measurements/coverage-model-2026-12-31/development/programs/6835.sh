# issue: 6835
# on: cc O2
# what: C17 pedantic mode accepts an omitted variadic argument and a GNU named variadic macro without a message
. "$LIB"
cat > a.c <<'E'
#define F(a, args...) a
int x = F(1);
E
diagnosed a.c
