extern int f000(int);
extern int f001(int);
int main(void)
{
    return f001(2) != 1 || f000(2) != 109;
}
