# issue: 6254
# on: cc O2
# what: an array whose elements are set again by outer designators takes quadratic time
. "$LIB"
gen() {
    awk -v n="$1" 'BEGIN {
        print "struct U { int k; union { struct { int a, b; }; struct { struct { int c; } q; int d; }; }; };"
        printf "void use(struct U*);\nvoid f(void) { struct U v[] = { "
        for (i = 0; i < n; i++) printf "%s[%d].d = 1, [%d] = { .a = 2 }", i ? ", " : "", i, i
        print " }; use(v); }"
    }' > "$2"
}
gen 4000 a.c
gen 8000 b.c
least() { # the least user time of five compiles, in milliseconds
    TIMEFORMAT=%U
    for i in 1 2 3 4 5; do
        { time limited $T -c "$1" -o t.o > log 2>&1; } 2>> times || true
        [ -s t.o ] || wrong "refused: $(head -1 log)"
        rm t.o
    done
    sort -n times | awk 'NR == 1 { printf "%d", $1 * 1000 }'
    rm times
}
a=$(least a.c); b=$(least b.c)
case "$a$b" in *[!0-9]*) unsure "$a $b" ;; esac
[ "$b" -lt 40 ] || [ "$b" -le $((3 * a)) ] || wrong "4,000 elements take $a ms and 8,000 take $b ms"
right "4,000 elements take $a ms and 8,000 take $b ms"
