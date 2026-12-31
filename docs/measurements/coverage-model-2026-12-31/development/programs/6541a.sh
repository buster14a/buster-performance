# issue: 6541
# on: cc O2
# what: in a run over two files, the second, a symbolic link to the first one's object, loses its source
. "$LIB"
printf 'int one(void) { return 1; }\n' > one.c
printf 'int two(void) { return 2; }\n' > one.o
ln -s one.o two.c
limited $T -c one.c two.c > ours.log 2>&1
st=$?
[ $st -lt 124 ] || wrong "crash or time-out, status $st"
if [ "$(tr -d '\0' < two.c | head -c 27)" = 'int two(void) { return 2; }' ]; then
    right "two.c has its source, status $st"
fi
wrong "two.c lost its source, status $st, $(head -1 ours.log | cut -c1-120)"
