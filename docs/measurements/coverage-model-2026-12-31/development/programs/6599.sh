# issue: 6599
# on: ld
# what: -r placement time grows quadratically with the number of distinct merged sections
. "$LIB"
n=16384
m=$((2 * n))
for size in "$n" "$m"; do
    awk -v n="$size" 'BEGIN {
        for (i = 0; i < n; i++) printf "int f%05u(void){return %u;}\n", i, i
        printf "int main(void){return f00000()!=0 || f%05u()!=%u;}\n", n - 1, n - 1
    }' > "f$size.c"
    $CLANG -std=c17 -O0 -fno-unwind-tables -fno-asynchronous-unwind-tables -ffunction-sections -c "f$size.c" -o "f$size.o" > "compile$size.log" 2>&1 || unsure "clang can't compile f$size.c"
done
LIMIT=30
TIMEFORMAT=%U
{ time limited $LD -r "f$n.o" -o "r$n.o" > "l$n.log" 2>&1; } 2> "t$n.txt"
st1=$?
if [ $st1 -eq 124 ] || [ $st1 -ge 128 ]; then
    wrong "size $n crashed or timed out, status $st1"
fi
[ $st1 -eq 0 ] || unsure "size $n refused, status $st1: $(head -1 "l$n.log")"
{ time limited $LD -r "f$m.o" -o "r$m.o" > "l$m.log" 2>&1; } 2> "t$m.txt"
st2=$?
if [ $st2 -eq 124 ] || [ $st2 -ge 128 ]; then
    wrong "size $m crashed or timed out, status $st2"
fi
[ $st2 -eq 0 ] || unsure "size $m refused, status $st2: $(head -1 "l$m.log")"
t1=$(tr -d '[:space:]' < "t$n.txt")
t2=$(tr -d '[:space:]' < "t$m.txt")
if awk -v a="$t1" -v b="$t2" 'BEGIN { exit !((b + 0) > 0.3 && (b + 0) > 3 * (a + 0)) }'; then
    wrong "size $n took ${t1}s and size $m took ${t2}s"
fi
right "size $n took ${t1}s and size $m took ${t2}s"
