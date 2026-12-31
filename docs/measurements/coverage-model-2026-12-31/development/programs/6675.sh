# issue: 6675
# on: cc
# what: calls in the memory-order arguments of atomic builtins are dropped
. "$LIB"
cat > a.c <<'E'
static int calls;
static int order(void) { ++calls; return __ATOMIC_RELAXED; }

int main(void)
{
    int x = 1;
    __atomic_store_n(&x, 7, order());
    int y = __atomic_load_n(&x, order());
    int old = __atomic_fetch_add(&x, 1, order());
    int prev = __atomic_exchange_n(&x, 9, order());
    return y == 7 && old == 7 && prev == 8 && x == 9 ? calls : 99;
}
E
same a.c
