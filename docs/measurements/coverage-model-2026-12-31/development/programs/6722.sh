# issue: 6722
# on: cc O2
# what: a string literal behind __extension__ or _Generic initializes a char array (__builtin_choose_expr was refused for another reason before)
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
char a[8] = __extension__ "abc";
char b[8] = _Generic(0, int: "abc");
static char c[8] = (_Generic(0, int: "abc"));
int f(void) { char d[] = __extension__ "abc"; return d[1]; }
int main(void)
{
    printf("%02x%02x%02x%02x %02x%02x%02x%02x %02x%02x%02x%02x %02x\n",
           a[0], a[1], a[2], a[3], b[0], b[1], b[2], b[3], c[0], c[1], c[2], c[3], f());
    return 0;
}
E
same a.c
