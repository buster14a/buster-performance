# issue: 6716
# on: cc O2
# what: an open array with an empty initializer has size 0 but is refused or given one element
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
int a[] = {};
int main(void)
{
    int b[] = {};
    static int c[] = {};
    printf("%zu %zu %zu %zu\n", sizeof a, sizeof b, sizeof c, sizeof (int[]){});
    return 0;
}
E
same a.c
