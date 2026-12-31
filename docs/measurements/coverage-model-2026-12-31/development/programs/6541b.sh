# issue: 6541
# on: cc O2
# what: as 6541a, but the lost source is exactly as long as the object that replaces it (the case that docs/commands/wavefront.md leaves open)
. "$LIB"
printf 'int one(void) { return 1; }\n' > one.c
limited $T -c one.c > first.log 2>&1 || unsure "one.c doesn't compile alone: $(head -1 first.log | cut -c1-120)"
size=$(stat -c %s one.o)
printf "%-$((size - 1))s\n" 'int two(void) { return 2; }' > one.o
ln -s one.o two.c
limited $T -c one.c two.c > ours.log 2>&1
st=$?
[ $st -lt 124 ] || wrong "crash or time-out, status $st"
if [ "$(tr -d '\0' < two.c | head -c 27)" = 'int two(void) { return 2; }' ]; then
    right "two.c has its source, status $st"
fi
wrong "two.c lost its source, status $st, $(head -1 ours.log | cut -c1-120)"
