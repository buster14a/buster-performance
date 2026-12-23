#!/bin/bash
# Builds the reader prototype. usage: build.sh OUT [PAD...]
# OUT/read-check and read-check-standard answer (the second by the standard's rule alone). OUT/read-METHOD times and compares: read (reads
# the tokens again), side (with a table of what the definition settled) and tape (copies the definition's typed tape and
# member rows). With pads, OUT/read-METHOD-pN has its code moved by N bytes, as buster's wf_pad.c does.
here=$(cd "$(dirname "$0")" && pwd)
: "${CLANG:=clang}"
out=$1
shift
flags="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 -fno-strict-aliasing -Wall -Wextra -Wno-unused-function -Wno-unused-but-set-global"
$CLANG $flags -O2 -g -DCHECK=1 "$here/read.c" -o "$out/read-check" &
$CLANG $flags -O2 -g -DCHECK=1 -DCAREFUL=0 "$here/read.c" -o "$out/read-check-standard" &
method=0
for name in read side tape; do
    (
        $CLANG $flags -O3 -DMETHOD=$method -c "$here/read.c" -o "$out/read-$name.o" && $CLANG -static "$out/read-$name.o" -o "$out/read-$name"
        for n in "$@"; do
            printf '__asm__(".text\\n.globl x0_pad\\nx0_pad:\\n.space %s, 0xcc\\n");\n' "$n" | $CLANG -x c -c - -o "$out/$name-pad$n.o"
            $CLANG -static "$out/$name-pad$n.o" "$out/read-$name.o" -o "$out/read-$name-p$n"
            rm "$out/$name-pad$n.o"
        done
        rm "$out/read-$name.o"
    ) &
    method=$((method + 1))
done
wait
