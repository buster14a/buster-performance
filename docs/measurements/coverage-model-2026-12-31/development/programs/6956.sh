# issue: 6956
# on: cc O2
# what: a struct of four bytes at 33 levels of nesting is passed in memory instead of a register
. "$LIB"
{
    echo 'struct T0 { int value; };'
    for i in $(seq 1 32); do echo "struct T$i { struct T$((i - 1)) a; };"; done
    echo 'int f(struct T32, int);'
    echo '#ifdef CALLER'
    echo 'int main(void) { struct T32 v = { 0 }; return f(v, 42); }'
    echo '#else'
    echo 'int f(struct T32 v, int tail) { return tail; }'
    echo '#endif'
} > a.c
for reference in $CLANG $GCC; do
    $reference -w -DCALLER -c a.c -o caller.o || unsure "$reference refuses it"
    $CLANG -w -c a.c -o callee.o && $CLANG caller.o callee.o -o ref && ./ref
    [ $? -eq 42 ] || unsure "$reference's caller and clang's callee don't give 42"
    limited $T -c a.c -o ours.o > log 2>&1 || wrong "refused or crashed: $(head -1 log)"
    $CLANG caller.o ours.o -o t || wrong "doesn't link"
    limited ./t
    st=$?
    [ $st -eq 42 ] || wrong "$reference's caller and our callee give $st instead of 42"
done
right "42 with both callers"
