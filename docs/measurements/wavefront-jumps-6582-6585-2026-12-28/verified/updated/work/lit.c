typedef struct { int a[1024]; } Block;
static __attribute__((noinline)) int first(Block* b) { return b->a[0]; }
int f(int k, int x)
{
    int sum = 0;
again:;
    sum += first(&(Block){{1}}) + first(&(Block){{x}});
    if (--k > 0) goto again;
    return sum;
}
int main(void) { return f(4, 2) != 12; }
