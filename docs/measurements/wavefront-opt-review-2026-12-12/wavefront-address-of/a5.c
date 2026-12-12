static void set(int* p) { *p = 2; }
int f(void)
{
    int x = 1;
    int a = 3, b = 4, c = 5, d = 6;
    set(& /* comment */ x);
    return x + (a + b + c + d) * 0;
}
int main(void) { return f(); }
