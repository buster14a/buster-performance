#!/bin/bash
# Builds X0.5's programs. usage: build.sh OUT [PAD...]
# OUT/pause-read and pause-tape: templates/read_pause.h's experiment, an instance made by reading again or by copying.
# OUT/ahead-read and plain-read: the reader with and without fetching lines for names further on. OUT/fresh-* and ready-*:
# with tables whose memory comes on demand, or is there before the clock starts, counting the kernel's cycles too. OUT/trace-read and
# trace-tape: templates/read_trace.h's record. OUT/revisits and pages. With pads, the timed ones have their code moved.
here=$(cd "$(dirname "$0")" && pwd)
: "${CLANG:=clang}"
out=$1
shift
flags="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 -fno-strict-aliasing -Wall -Wextra -Wno-unused-function -Wno-unused-but-set-global"
$CLANG $flags -O2 "$here/revisits.c" -o "$out/revisits" &
$CLANG $flags -O2 -static "$here/pages.c" -o "$out/pages" &
$CLANG $flags -O2 -DTRACE=1 -DMETHOD=0 "$here/../templates/read.c" -o "$out/trace-read" &
$CLANG $flags -O2 -DTRACE=1 -DMETHOD=2 "$here/../templates/read.c" -o "$out/trace-tape" &
wait
# pause-read-O2 and -Os: the same with less inlining, for the L1I's sake.
for x in pause-read:-O3,-DPAUSE=1,-DMETHOD=0 pause-tape:-O3,-DPAUSE=1,-DMETHOD=2 pause-read-O2:-O2,-DPAUSE=1,-DMETHOD=0 pause-read-Os:-Os,-DPAUSE=1,-DMETHOD=0 \
    ahead-read:-O3,-DAHEAD=1,-DMETHOD=0 plain-read:-O3,-DMETHOD=0 \
    fresh-read:-O3,-DSMALL_PAGES=1,-DX0_KERNEL=1,-DMETHOD=0 fresh-tape:-O3,-DSMALL_PAGES=1,-DX0_KERNEL=1,-DMETHOD=2 \
    ready-read:-O3,-DX0_KERNEL=1,-DMETHOD=0 ready-tape:-O3,-DX0_KERNEL=1,-DMETHOD=2; do
    (
        name=${x%%:*}
        $CLANG $flags $(tr ',' ' ' <<< "${x#*:}") -c "$here/../templates/read.c" -o "$out/$name.o" && $CLANG -static "$out/$name.o" -o "$out/$name"
        for n in "$@"; do
            printf '__asm__(".text\\n.globl x0_pad\\nx0_pad:\\n.space %s, 0xcc\\n");\n' "$n" | $CLANG -x c -c - -o "$out/$name-pad$n.o"
            $CLANG -static "$out/$name-pad$n.o" "$out/$name.o" -o "$out/$name-p$n"
            rm "$out/$name-pad$n.o"
        done
        rm "$out/$name.o"
    ) &
done
wait
