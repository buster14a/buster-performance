# issue: 6535
# on: cc O2
# what: under -std=c17 trigraphs are not replaced, so sizeof("??=") is 4 instead of 2
. "$LIB"
cat > a.c <<'E'
int printf(const char*, ...);
int main(void)
{
    printf("%d\n", (int)sizeof("??="));
    return 0;
}
E
same a.c -- -std=c17
