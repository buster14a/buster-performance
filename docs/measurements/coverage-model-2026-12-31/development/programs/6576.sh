# issue: 6576
# on: cc O2
# what: an enum constant declared in an if condition stays visible after the if
. "$LIB"
cat > a.c <<'E'
enum { N = 9 };
int main(void)
{
    if (sizeof(enum { N = 1 })) {}
    return N;
}
E
same a.c
