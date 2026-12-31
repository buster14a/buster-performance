# issue: 6360
# on: cc O2
# what: a comma or assignment between ? and : ends an initializer element, argument or sizeof operand
. "$LIB"
cat > a.c <<'E'
int printf(const char*, ...);
int main(void)
{
    int x = 1; signed char c = 3; long l = 4;
    int v[] = { x ? 1, 2 : 3, 4 };
    printf("%d\n", (int)(sizeof v / sizeof v[0]));
    printf("%d %d\n", x ? 1, 2 : 3, 4);
    printf("%d\n", (int)sizeof(x ? c = 1 : 2));
    printf("%d\n", (int)sizeof(x ? l = 2, c = 1 : 2));
    return 0;
}
E
same a.c
