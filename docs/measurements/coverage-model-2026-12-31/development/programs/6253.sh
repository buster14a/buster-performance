# issue: 6253
# on: cc O2
# what: break and continue inside a statement expression are refused
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
int main(void)
{
    int n = 0;
    for (int i = 0; i < 10; i += 1)
    {
        n += ({ if (i == 2) continue; if (i == 5) break; i; });
    }
    printf("%d\n", n);
    return 0;
}
E
compiles a.c
