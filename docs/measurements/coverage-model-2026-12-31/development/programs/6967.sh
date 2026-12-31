# issue: 6967
# on: cc
# what: nested operands in unchecked sizeof take exponential time instead of linear time
. "$LIB"
LC_ALL=C
LIMIT=30
gen() {
    awk -v n="$1" 'BEGIN {
        x = "3";
        for (i = 0; i < n; i += 1) x = "(int)sizeof(char[(int)(1.5 * 2) + (" x " ? 3 : 2)])";
        print "int f(void) { return " x "; }";
    }' > "$2"
}
measure() {
    { TIMEFORMAT=%U; time limited $T -c "$1" -o "$1.o" > /dev/null 2>&1; } 2> "$1.time"
    echo $? > "$1.status"
}
gen 9 a.c
gen 18 b.c
measure a.c
measure b.c
st_a=$(cat a.c.status)
st_b=$(cat b.c.status)
t_a=$(cat a.c.time)
t_b=$(cat b.c.time)
if [ "$st_a" -ge 124 ] || [ "$st_b" -ge 124 ]; then
    wrong "timed out or crashed: status $st_a at 9, status $st_b at 18"
fi
if [ "$st_a" -ne 0 ] || [ "$st_b" -ne 0 ]; then
    wrong "did not compile: status $st_a at 9, status $st_b at 18"
fi
if awk -v a="$t_a" -v b="$t_b" 'BEGIN { exit !(b > 3 * a && b > 0.3) }'; then
    wrong "size 18 took ${t_b}s against ${t_a}s at size 9"
fi
right "size 9 took ${t_a}s and size 18 took ${t_b}s"
