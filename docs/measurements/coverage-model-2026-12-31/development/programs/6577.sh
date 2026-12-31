# issue: 6577
# on: cc O2
# what: a prototype-scope enum does not change the outer array bound
. "$LIB"
cat > a.c <<'E'
enum { N = 9 };
void f(enum { N = 2 } x);
char buf[N];
E
limited $T -std=c17 -c a.c -o a.o > ours.log 2>&1 || wrong "refused or crashed: $(head -1 ours.log)"
[ -s a.o ] || wrong "no object"
size=$(readelf -Ws a.o | awk '$8 == "buf" { print $3 }')
[ "$size" = 9 ] && right "buf size $size" || wrong "buf size ${size:-missing} instead of 9"
