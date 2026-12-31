# issue: 6676
# on: cc
# what: same-width atomic operations do not convert a float operand to the atomic object's integer type
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
int main(void)
{
    int i = 1, j = 1, k = 1, expected = 1;
    float v = 3.75f;
    int old = __atomic_exchange_n(&i, v, 0);
    int ok = __atomic_compare_exchange_n(&j, &expected, v, 0, 0, 0);
    int a = __atomic_fetch_add(&k, v, 0);
    printf("%d %d %d %d %d %d\n",old,i,ok,j,a,k);
    return 0;
}
E
same a.c
