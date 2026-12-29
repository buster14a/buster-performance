#if BUSTER_CASE == 3
extern int g(int);
int main(void)
{
    return g(5) != 8;
}
#elif BUSTER_CASE == 4
extern int y;
int main(void)
{
    return y != 7;
}
#else
#error "define BUSTER_CASE as 3 or 4"
#endif
