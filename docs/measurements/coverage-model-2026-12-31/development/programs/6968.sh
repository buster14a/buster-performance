# issue: 6968
# on: cc
# what: a chain of 12,000 -> compiles or is refused without crashing the compiler
. "$LIB"
awk 'BEGIN {
    printf "struct S { struct S *n; int v; }; int f(struct S *s) { return s";
    for (i = 0; i < 12000; i++) printf "->n";
    print "->v; }";
}' > a.c
LIMIT=30
limited $T -c a.c -o a.o > ours.log 2>&1
st=$?
if [ $st -eq 0 ]; then
    [ -s a.o ] && right "compiles" || wrong "no object"
elif [ $st -ge 124 ]; then
    wrong "crash or time-out, status $st"
elif [ -s ours.log ]; then
    right "refused: $(head -1 ours.log | cut -c1-100)"
else
    wrong "failed without a message, status $st"
fi
