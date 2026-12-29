#!/bin/bash
# Run from the compiler root with a buster-cc built from controlcert.
set -euo pipefail
export LC_ALL=C
trace=$(realpath "$1")
file=$PWD/src/tests/compiler/gates_values.c
work=$(mktemp -d "${TMPDIR:-/tmp}/6506-controls.XXXXXX")
cd "$work"
trap 'echo "Failed case in $work" >&2' ERR
# Emit the unity fixture from the same C strings as the gate.
cat >write.c <<'EOF'
#include <stdio.h>
#define wf_dr_write(fx,name,body) fputs((body), stdout)
int main(void)
{
EOF
sed -n '/^    wf_dr_write(fx, "dw_typed.c",/,/^                "}\\n");/p' "$file" >>write.c
echo 'return 0;}' >>write.c
clang -std=c17 -Wall -Werror write.c -o write
./write >dw_typed.c
for i in a b c; do echo "/* unity part $i */" >"du_$i.c"; done
"$trace" -std=c17 -c -w dw_typed.c -o typed.o 2>queue.trace
grep -E '^(queue|materialize) dw_' queue.trace
grep -qE '^queue dw_edge tokens=31 count=9 ' queue.trace
grep -qE '^queue dw_ptr tokens=[0-9]+ count=1 p64=1 signature=0$' queue.trace
grep -qE '^queue dw_plain tokens=[0-9]+ count=6 p64=37 signature=0$' queue.trace
grep -qE '^materialize dw_plain queued=1 count=6 p64=37 signature=0$' queue.trace
grep -qE '^materialize dw_ptr queued=1 count=1 p64=1 signature=0$' queue.trace
grep -qE '^materialize dw_set queued=0 ' queue.trace
grep -qE '^queue dw_dead ' queue.trace
! grep -qE '^queue dw_long |^materialize dw_dead ' queue.trace || exit 1
# Each mutant ignores just one equality test. The changed parameter
# must be rejected with both tests enabled, accepted by the mutant.
for name in duplicate incomplete punctuation; do
    echo 'typedef int T; typedef struct R R; static inline int g1(void) { return 1; }' >case.c
    drop=DROP_DATA
    case $name in
        duplicate) echo 'static inline int g2(T a, T b) { return 2; } static inline int f(T a, T a) { return 3; }' >>case.c ;;
        incomplete) echo 'static inline int g2(T a, T b, T c) { return 2; } static inline int f(T a, R b, T c) { return 3; } struct R { T n; };' >>case.c ;;
        punctuation) echo 'static inline int g2(T a, R *x, const T p, T c) { return a; } static inline int f(T a, R (x), T p, T c) { return c; } struct R { T n; };' >>case.c
                 drop=DROP_KINDS ;;
    esac
    if "$trace" -w -c -std=c17 case.c -o "$name.o" 2>bad.trace; then exit 1; else test "$?" = 1; fi
    test ! -f "$name.o"
    if clang -w -std=c17 -c case.c -o "$name.o" 2>clang.log; then exit 1; else test "$?" = 1; fi
    env "$drop=1" "$trace" -w -c -std=c17 case.c -o "$name-mutant.o" 2>bad-mutant.trace
    test -s "$name-mutant.o"
    echo "$name $drop"
    grep '^reuse f ' bad.trace |sort -u
    grep '^hit f ' bad-mutant.trace |sort -u
done
trap - ERR
cd /
rm -rf -- "$work"
