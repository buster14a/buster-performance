int printf(const char*, ...);
static int gap(int i)
{
    static void* t[] = { &&a, 0, &&b };
    if (t[i] == 0) return 0;
    goto *t[i];
a:  return 1;
b:  return 2;
}
int main(void)
{
    printf("%d %d %d\n",gap(0),gap(1),gap(2));
    return 0;
}
