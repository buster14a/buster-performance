# issue: 6573
# on: cc O2
# what: a long double _Complex return value survives cleanup calls that make nested calls
. "$LIB"
cat > a.c <<'E'
typedef long double _Complex Z;
Z make(int n);

static void done(int *n)
{
    if (*n > 0) {
        volatile Z child = make(*n - 1);
    }
}

Z make(int n)
{
    int depth __attribute__((cleanup(done))) = n;
    return 3.0L + 4.0iL;
}

int main(void)
{
    Z z = make(5);
    return z != 3.0L + 4.0iL;
}
E
same a.c
