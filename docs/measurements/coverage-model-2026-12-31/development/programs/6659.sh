# issue: 6659
# on: cc O2
# what: an asm label naming another declared function leaves two global symbols of that name
. "$LIB"
cat > a.c <<'E'
unsigned long strlen(const char*);
unsigned long other(const char*) __asm__("strlen");
unsigned long f(const char* s) { return other(s) + strlen(s); }
E
limited $T -c a.c -o ours.o > ours.log 2>&1
st=$?
[ $st -eq 0 ] && [ -s ours.o ] || wrong "refused or failed, status $st: $(head -1 ours.log)"
n=$(readelf -sW ours.o | awk '$5=="GLOBAL" && $8=="strlen" { n++ } END { print n + 0 }')
[ "$n" -eq 1 ] || wrong "$n global strlen symbols"
right "one global strlen symbol"
