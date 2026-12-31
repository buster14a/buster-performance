# issue: 6580
# on: cc O2
# what: unrequested deferred helpers after 17 or 33 used inline functions are not emitted or referenced
. "$LIB"
for k in 16 17 32 33; do
    {
        for ((i = 0; i < k; i++)); do
            printf 'static inline __attribute__((used)) int keep%d(void){return %d;}\n' "$i" "$i"
        done
        echo 'extern int optional(void); static inline int cold(void){return optional();}'
        echo 'int main(void){return 0;}'
    } > "k$k.c"
    limited $T -c "k$k.c" -o "k$k.o" > "k$k.log" 2>&1
    st=$?
    [ $st -eq 0 ] && [ -s "k$k.o" ] || wrong "k=$k compile failed, status $st: $(head -1 "k$k.log")"
    keeps=$(nm --defined-only "k$k.o" | grep -c ' keep')
    [ "$keeps" -eq "$k" ] || wrong "k=$k emits $keeps of $k used functions"
    if nm -u "k$k.o" | grep -q 'optional'; then
        wrong "k=$k keeps an undefined reference to optional"
    fi
    $CLANG "k$k.o" -o "k$k" > "k$k.link.log" 2>&1 || wrong "k=$k doesn't link: $(head -1 "k$k.link.log")"
done
right "no unrequested helper reference at 16, 17, 32 or 33 used functions"
