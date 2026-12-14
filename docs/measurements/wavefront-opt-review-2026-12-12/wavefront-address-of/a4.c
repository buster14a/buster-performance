static void set(int* p) { *p = 2; }
int f(int n)
{
    int x = 1;
    int y = 7;
    set(n ? &x : &y);
    return x;
}
int main(void) { return f(1); }
