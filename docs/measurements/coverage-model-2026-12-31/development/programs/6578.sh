# issue: 6578
# on: O2
# what: pointer __atomic_fetch_add is rejected by the optimizer verifier
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>
char *step(char **p, long n) { return __atomic_fetch_add(p, n, __ATOMIC_SEQ_CST); }
int main(void)
{
    char buf[2];
    char *item = &buf[1];
    char *old = step(&item, -1);
    printf("%d %d\n", old == &buf[1], item == &buf[0]);
    return 0;
}
E
printf 'int probe;\n' > probe.c
extra=
if limited $T --opt-strict --opt-verify -c probe.c -o probe.o > /dev/null 2>&1; then
    extra="--opt-strict --opt-verify"
fi
built "$CLANG -O0 -w" by_clang a.c || unsure "clang doesn't build it: $(tail -1 by_clang.log)"
answer by_clang
built "$GCC -O0 -w" by_gcc a.c || unsure "gcc doesn't build it: $(tail -1 by_gcc.log)"
answer by_gcc
cmp -s by_clang.out by_gcc.out || unsure "clang and gcc differ"
built "$T" ours a.c -- $extra
case $? in
1) wrong "refused or crashed: $(head -1 ours.log)" ;;
2) wrong "doesn't link: $(grep -m1 -E 'undefined|error' ours.log)" ;;
esac
answer ours
cmp -s ours.out by_clang.out || wrong "$(tr '\n' ' ' < ours.out | cut -c1-120) instead of $(tr '\n' ' ' < by_clang.out | cut -c1-120)"
right "$(tr '\n' ' ' < ours.out | cut -c1-120)"
