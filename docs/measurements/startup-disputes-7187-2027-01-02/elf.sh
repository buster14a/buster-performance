#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Match direct symbols against relink-qualification/build/audit.mk at f9debacd24.
set -euo pipefail
export LC_ALL=C
q=../relink-qualification-7187-2027-01-01
printf 'pad\tarm\ttext\tdriver\tcc_ro\tbss\tdirect_functions\tdirect_offsets_sha256\n'
for pad in 0 1056; do
    for arm in t6p t6s; do
        sec="trace/elf/$arm-p$pad.sections.tsv"
        sym="trace/elf/$arm-p$pad.symbols.tsv"
        text=$(awk '$1==".text"{print substr($2,11)}' "$sec")
        ro=$(awk '$1==".cc_ro"{print substr($2,11)}' "$sec")
        bss=$(awk '$1==".bss"{print substr($2,11)}' "$sec")
        driver=$(awk '$4=="wf_opt_driver_main"{print substr($1,11)}' "$sym")
        awk 'NF==4 && $3~/^[Tt]$/{print $4,substr($1,11),substr($2,9)}' "$sym" |
        sort | awk -v base="$text" -v limit="$driver" '
            function hex(x, i,v){for(i=1;i<=length(x);i++)v=v*16+index("0123456789abcdef",substr(x,i,1))-1;return v}
            hex($2)>=hex(base) && hex($2)<hex(limit){print $1,hex($2)-hex(base),$3}
        ' >"$1/$arm.direct"
        n=$(wc -l <"$1/$arm.direct")
        hash=$(sha256sum "$1/$arm.direct" | cut -c1-64)
        awk -v p="$pad" -v a="$arm" '$1==p && $2==a {print $3,$4,$5,$14}' "$q/build/audit.tsv" | \
            grep -Fxq "$text $driver $n $hash"
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$pad" "$arm" "$text" "$driver" "$ro" "$bss" "$n" "$hash"
    done
    cmp "$1"/t6{p,s}.direct
done
