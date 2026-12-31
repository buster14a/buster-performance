# issue: 6299
# on: O2
# what: a block-scope struct T; declaration is ignored, so a later struct t pointer uses the outer layout
. "$LIB"
cat > a.c <<'E'
int printf(const char*, ...);
struct t { int a, b; };
int f(void)
{
    struct t;
    struct t* q;
    struct t { int b, a; } y = { 1, 2 };
    q = &y;
    return q->a;
}
int main(void) { printf("%d\n", f()); return 0; }
E
same a.c
