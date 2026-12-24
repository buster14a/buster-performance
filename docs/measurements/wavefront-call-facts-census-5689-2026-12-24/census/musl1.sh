#!/bin/bash
# musl1.sh W FILE: both dumps and counts of one unit of musl
W=$1; f=$2; n=$(basename $f .c); C=$W/inputs/corpus
inc=(-I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
for way in pre post; do
    o=(-O2); [ $way = pre ] && o+=(-fno-inline)
    $W/bin/b1dump "${o[@]}" --file $f -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "${inc[@]}" --dump-bin $W/dumps/musl/$n.$way.wfir > $W/out/musl/$n.$way.log 2>&1 && \
    $W/bin/wf_call_facts --keep $W/musl.keep --list $n.$way=$W/dumps/musl/$n.$way.wfir > /dev/null 2> $W/out/musl/$n.$way.tsv || echo "FAIL $n $way"
done
