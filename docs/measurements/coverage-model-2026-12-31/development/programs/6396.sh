# issue: 6396
# on: O2
# what: in a unit with 20,000 functions some silently get -O0's code, since the optimizer's tables are estimated too small
. "$LIB"
awk 'BEGIN {
    print "extern int ext(int, int);"
    print "static __attribute__((noinline)) int callee(int x, int s, int (*f)(int, int)) { return s == 7 ? f(x, 1) : f(x, 2) + f(x + 1, 3); }"
    for (i = 0; i < 20000; i++) printf "int caller%d(void) { return callee(%d, 7, ext); }\n", i, i
}' > many.c
LIMIT=40
limited $T --opt-report -c many.c -o many.o > log 2>&1 || wrong "refused or crashed: $(tail -1 log | cut -c1-120)"
n=$(grep -c "O0's code" log)
[ "$n" -eq 0 ] || wrong "$n of 20,000 functions take -O0's code: $(grep -m1 "O0's code" log | cut -c1-120)"
right "all 20,000 functions are optimized"
