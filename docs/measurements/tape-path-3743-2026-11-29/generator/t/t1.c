int printf(const char*, ...);
static int add(int a, int b) { return a + b; }
int main(void)
{
    int x = 3;
    int y = add(x, 4) * 2;
    if (y > 10) { printf("big %d\n", y); } else { printf("small %d\n", y); }
    for (int i = 0; i < 3; i++) { printf("i=%d\n", i); }
    return y == 14 ? 0 : 1;
}
