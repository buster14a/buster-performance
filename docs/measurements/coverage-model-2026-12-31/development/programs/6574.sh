# issue: 6574
# on: cc O2
# what: a directory given as both -I and -isystem keeps its later include position
. "$LIB"
mkdir inc1 inc2
echo '#define VALUE 1' > inc1/path.h
echo '#define VALUE 2' > inc2/path.h
printf '#include <path.h>\nint main(void) { return VALUE; }\n' > path.c
limited $T -Iinc1 -Iinc2 -isystem inc1 -MMD -MF path.d -c path.c -o path.o > ours.log 2>&1 || wrong "refused or crashed: $(head -1 ours.log)"
[ -s path.o ] || wrong "no object"
$CLANG -no-pie path.o -o test-path > link.log 2>&1 || wrong "doesn't link: $(head -1 link.log)"
limited ./test-path
st=$?
[ $st -eq 2 ] || wrong "program exits $st instead of 2"
grep -q 'inc2/path\.h' path.d && ! grep -q 'inc1/path\.h' path.d || wrong "depends on: $(tr '\n' ' ' < path.d)"
right "uses inc2/path.h and exits 2"
