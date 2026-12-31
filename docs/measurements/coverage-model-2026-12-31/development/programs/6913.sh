# issue: 6913
# on: O2
# what: a braced _Complex member initializer keeps both its real and imaginary values
. "$LIB"
cat > a.c <<'E'
struct C { _Complex double z; int n; };
int show(const void *, unsigned long);
int f(void) { struct C x = { { 1.5, 2.5 }, 3 }; return show(&x, sizeof x); }
int main(void) { return f(); }
E
cat > b.c <<'E'
struct C { _Complex double z; int n; };
int show(const void *p, unsigned long n)
{
    const struct C *q = p;
    return __real__ q->z != 1.5 || __imag__ q->z != 2.5 || q->n != 3 || n != sizeof *q;
}
E
built "$CLANG -O0 -w" by_clang a.c b.c || unsure "clang doesn't build it: $(tail -1 by_clang.log)"
answer by_clang
built "$T" ours a.c b.c
case $? in
1) wrong "refused or crashed: $(head -1 ours.log)" ;;
2) wrong "doesn't link: $(grep -m1 -E 'undefined|error' ours.log)" ;;
esac
answer ours
cmp -s ours.out by_clang.out && right "$(tr '\n' ' ' < ours.out | cut -c1-120)" || wrong "$(tr '\n' ' ' < ours.out | cut -c1-120) instead of clang's $(tr '\n' ' ' < by_clang.out | cut -c1-120)"
