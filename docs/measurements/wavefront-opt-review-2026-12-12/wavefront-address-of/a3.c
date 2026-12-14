static void set(int* p) { *p = 2; }
int f(void)
{
    int x = 1;
    set(&*&x);
    return x;
}
int main(void) { return f(); }
