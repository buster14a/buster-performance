#!/usr/bin/env bash
set -euo pipefail
printf 'workload\tside\tfile_bytes\ttext_bytes\tdiv\tidiv\tmul\tsha256\n'
for n in decimal git sqlite generated control; do
    for side in base head; do
        file="$n-$side.o"
        text=$(size -A "$file" | awk '$1==".text"{print $2}')
        digest=$(sha256sum "$file" | cut -d' ' -f1)
        counts=$(objdump -d -M intel --no-show-raw-insn "$file" | awk '$2=="div"{x++} $2=="idiv"{y++} $2=="mul"{z++} END {printf "%u\t%u\t%u",x,y,z}')
        printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$n" "$side" "$(stat -c%s "$file")" "$text" "$counts" "$digest"
    done
done
