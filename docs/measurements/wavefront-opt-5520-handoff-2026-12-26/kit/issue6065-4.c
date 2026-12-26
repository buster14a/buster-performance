int printf(const char*, ...);
static int designated(int i)
{
    static void* t[3] = { [2] = &&a, [0] = &&b };
    if (t[i] == 0) return 0;
    goto *t[i];
a:  return 1;
b:  return 2;
}
int main(void)
{
    printf("%d %d %d\n",designated(0),designated(1),designated(2));
    return 0;
}
