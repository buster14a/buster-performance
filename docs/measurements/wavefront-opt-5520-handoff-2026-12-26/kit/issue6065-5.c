int printf(const char*, ...);
static int scalar(int again)
{
    static void* p = &&a;
    if (again) p = &&b;
    goto *p;
a:  return 1;
b:  return 2;
}
int main(void)
{
    printf("%d",scalar(0));printf(" %d",scalar(1));printf(" %d\n",scalar(0));
    return 0;
}
