# issue: 6624
# on: cc O2
# what: aligned(64) on a parameter is silently ignored instead of honored or refused
. "$LIB"
cat > a.c <<'E'
int f(int k, int p __attribute__((aligned(64))))
{
    int *volatile q = &p;
    return (int)((unsigned long)q % 64) || _Alignof(p) != 64;
}
int main(void) { return f(1, 2); }
E
limited $T -c a.c -o a.o > ours.log 2>&1
st=$?
if [ "$st" -ne 0 ]; then
    if [ "$st" -lt 124 ] && [ -s ours.log ]; then
        right "refused like gcc: $(head -1 ours.log | cut -c1-120)"
    fi
    wrong "status $st: $(head -1 ours.log | cut -c1-120)"
fi
[ -s a.o ] || wrong "no object"
if ! limited $CLANG a.o -o ours > link.log 2>&1; then
    wrong "link failed: $(head -1 link.log | cut -c1-120)"
fi
answer ours
if [ "$(cat ours.out)" = "status 0" ]; then
    right "parameter is 64-byte aligned"
fi
wrong "compiled but wrong alignment: $(tr '\n' ' ' < ours.out | cut -c1-120)"
