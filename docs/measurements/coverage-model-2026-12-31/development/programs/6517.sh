# issue: 6517
# on: cc
# what: compiling a source read from a named FIFO stops after the first short fragment and drops later definitions
. "$LIB"
cat > send.c <<'E'
#define _GNU_SOURCE
#include <fcntl.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>
int main(void)
{
    char input[8192];
    const char first[] = "int first(void){return 32;}\n";
    const char last[] = "int last(void){return 73;}\n";
    memset(input, ' ', sizeof input);
    memcpy(input, first, sizeof first - 1);
    memcpy(input + 4096, last, sizeof last - 1);
    signal(SIGPIPE, SIG_IGN);
    if (fcntl(1, F_SETPIPE_SZ, 4096) != 4096) return 2;
    return write(1, input, sizeof input) != sizeof input;
}
E
$CLANG -O2 -w send.c -o send || unsure "cannot build FIFO writer"
mkfifo piece.c
LIMIT=20
limited sh -c './send > piece.c' &
writer=$!
limited $T -c piece.c -o sample.o > ours.log 2>&1
st=$?
wait "$writer"
wst=$?
if [ "$wst" -eq 2 ]; then
    unsure "could not set the pipe size to 4096"
fi
if [ "$st" -eq 124 ]; then
    wrong "time-out compiling the FIFO"
fi
if [ "$st" -ne 0 ] || [ ! -s sample.o ]; then
    wrong "compiler failed, status $st: $(head -1 ours.log)"
fi
nm --defined-only sample.o | awk '{ print $NF }' > defs
if grep -qx first defs && grep -qx last defs; then
    right "both definitions in the object"
else
    wrong "missing definition: $(tr '\n' ' ' < defs)"
fi
