int printf(const char*, ...);

#define ONE(N) case (N): v = (v ^ (37 * (N))) + ((N) * (N) % 113); break
#define EIGHT(B) ONE(B); ONE(B+1); ONE(B+2); ONE(B+3); ONE(B+4); ONE(B+5); ONE(B+6); ONE(B+7)

__attribute__((noinline)) int dispatch(int index, int path)
{
    static void *entries[] = { &&before, &&after, &&done };
    int v = 179 + index;
    if (path == 3)
        goto after;
    goto *entries[path];
before:
    v += 41;
after:
    switch (index)
    {
        EIGHT(0);
        EIGHT(8);
        EIGHT(16);
        EIGHT(24);
        EIGHT(32);
        EIGHT(40);
        EIGHT(48);
        EIGHT(56);
        default: v = -127;
    }
done:
    return v + 3;
}

int main(void)
{
    for (int p = 0; p < 4; ++p)
        for (int i = -2; i < 66; ++i)
            printf("%d %d %d\n", p, i, dispatch(i, p));
    return 0;
}
