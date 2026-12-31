# issue: 6760
# on: ld
# what: a static glibc program linked by buster-ld crashes after GNU strip overlaps non-dot sections with .rodata
. "$LIB"
strip --version 2>/dev/null | grep -q 'GNU strip' || unsure "GNU strip is not available"
printf 'int main(void) { return 0; }\n' > z.c
$CLANG -c z.c -o z.o || unsure "clang can't compile z.c"
limited $CLANG -static --ld-path="$LD" z.o -o z > link.log 2>&1
st=$?
[ $st -eq 0 ] || wrong "static link failed with status $st: $(head -1 link.log)"
limited ./z > run.log 2>&1
st=$?
[ $st -eq 0 ] || wrong "unstripped program exited with status $st"
strip z -o zs > strip.log 2>&1
st=$?
[ $st -eq 0 ] || wrong "strip failed with status $st: $(head -1 strip.log)"
limited ./zs > run2.log 2>&1
st=$?
[ $st -eq 0 ] || wrong "stripped program exited with status $st"
right "static program runs before and after GNU strip"
