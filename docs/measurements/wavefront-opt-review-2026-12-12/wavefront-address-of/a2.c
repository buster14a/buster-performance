#define LVALUE(v) (v)
static void set(int* p) { *p = 2; }
int f(void)
{
    int x = 1;
    set(&(LVALUE(x)));
    return x;
}
int main(void) { return f(); }
