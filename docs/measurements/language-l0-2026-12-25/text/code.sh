#!/bin/bash
# Inspect the actual unpadded linked executables outside the timing.
set -euo pipefail
export LC_ALL=C
printf 'variant\tsymbol\tbytes\tinstructions\tvector_compressions\tword_extractions\n'
for name in "$@"; do
    image=$name
    arm=$(basename "$image" 0)
    nm -S --defined-only -td "$image" |
        awk '$4~/^(t_init|t_prepare|t_scan|allocate|insert|resolve|quoted|glue|miss|literal|escaped|number|operators)$/ {print $4,$2+0}' |
        while read -r sym size; do
            objdump -d --no-show-raw-insn --disassemble="$sym" "$image" |
                awk -v sym="$sym" -v arm="$arm" -v bytes="$size" '
                    $1~/^[0-9a-f]+:$/ {n++}
                    $2=="vpcompressb"{compress++}
                    $2=="pext"{extract++}
                    END{if(!n)exit 1; printf "%s\t%s\t%d\t%d\t%d\t%d\n",arm,sym,bytes,n,compress,extract}'
        done
done
