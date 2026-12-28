#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# From this directory: bash check.sh SOURCE_TREE BUSTER_OPT WF_OBJCHECK
set -euo pipefail
repo=$(realpath "$1")
cc=$(realpath "$2")
objcheck=$(realpath "$3")
here=$PWD
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
for flags in -finline -fno-inline -fno-optimize-sibling-calls; do
    echo "$flags"
    "$cc" -std=gnu17 -O2 --opt-strict --opt-verify "$flags" -c "$here/signatures.c" -o signatures.o
    "$objcheck" signatures.o
    objdump -dr --no-show-raw-insn signatures.o > "$here/signatures$flags.asm"
    awk -v flags="$flags" '
        /^0[0-9a-f]+ </ { name=$2; al=-1; leave=0 }
        /mov +\$0x[01],%eax/ { al=($0 ~ /0x1,/ ? 1 : 0) }
        /\t(call|jmp) / {
            jump=($0 ~ /\tjmp /)
            indirect=($0 ~ /\*/)
            fixed=(name ~ /^<fixed_/)
            if (indirect != (name ~ /_indirect>:/) ||
                jump != (fixed && flags!="-fno-optimize-sibling-calls") ||
                (jump && !leave) || (!fixed && al != (name=="<old_int>:" ? 0 : 1))) bad=1
            if (seen[name]++) bad=1
            print name, (jump ? "jmp" : "call"), (indirect ? "indirect" : "direct"), (fixed ? "" : "al=" al)
            ++n
        }
        { leave=($0 ~ /\tleave/) }
        END { exit bad || n!=7 }' "$here/signatures$flags.asm"
    for other in clang gcc; do
        "$other" -std=gnu17 -O2 -no-pie "$here/caller.c" signatures.o -o probe
        echo "$other"
        ./probe
    done
done
mapfile -d '' -t flags < <(cd "$repo" && BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
clang "${flags[@]}" -O1 -ffunction-sections -fdata-sections -Wl,--gc-sections -I"$repo/src" "$here/aligned.c" -lm -o aligned
./aligned
printf '%s\n' '.text' '.incbin "text.bin"' '.section .eh_frame,"a",@progbits' '.incbin "frame.bin"' > wrap.s
clang -c wrap.s -o wrap.o
objdump -d -w wrap.o | sed 's/[[:blank:]]*$//' > "$here/aligned.asm"
readelf -wF wrap.o | sed 's/[[:blank:]]*$//' > rows
cat rows
awk '/ FDE / { body=1; next }
     body && /^0/ {
        print substr($1,15),$2,$3,$4
     }' rows > actual
diff -u "$here/expected.rows" actual
echo 'PASS'
