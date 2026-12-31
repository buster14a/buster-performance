# issue: 6732
# on: cc
# what: a block-scope redeclaration of a function with a list of names has no message (C17 6.7.6.3p3)
. "$LIB"
cat > a.c <<'E'
int g(int);
int f(int x)
{
    int g(x);
    return 0;
}
E
diagnosed a.c
