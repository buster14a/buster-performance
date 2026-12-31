# issue: 6637
# on: cc O2
# what: __TIME__ has one value throughout a translation unit across a delayed include
. "$LIB"
cat > clock.c <<'E'
extern int puts(const char *);
const char *before = __TIME__;
#include "wait.h"
const char *after = __TIME__;
int main(void)
{
    puts(before);
    puts(after);
    return 0;
}
E
mkfifo wait.h
python3 - <<'PY' &
import os, time
fd = os.open("wait.h", os.O_WRONLY)
time.sleep(2)
os.write(fd, b"\n")
os.close(fd)
PY
writer=$!
LIMIT=30
limited $T -std=c17 -c clock.c -o clock.o > ours.log 2>&1
st=$?
kill "$writer" 2>/dev/null || true
wait "$writer" 2>/dev/null || true
rm -f wait.h
[ $st -eq 0 ] && [ -s clock.o ] || wrong "refused or crashed: $(head -1 ours.log)"
$CLANG -no-pie clock.o -o clock > link.log 2>&1 || wrong "doesn't link: $(head -1 link.log)"
limited ./clock > clock.out 2>&1
st=$?
[ $st -eq 0 ] || wrong "run status $st: $(head -1 clock.out)"
first=$(sed -n '1p' clock.out)
second=$(sed -n '2p' clock.out)
[ -n "$first" ] && [ "$first" = "$second" ] && right "same time $first" || wrong "times differ: $first then $second"
