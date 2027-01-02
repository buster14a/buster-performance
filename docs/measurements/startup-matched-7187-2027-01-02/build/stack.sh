#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# From the image tree, decode the first instruction at each user stack IP.
set -euo pipefail
export LC_ALL=C
r=$(realpath "$(dirname "$0")/..")
sha256sum --quiet -c "$r/pins/images.sha256"
printf 'pad\tarm\tip\tsite\tfaults\tinstruction\n'
awk 'NR>1 && $7=="stack" && $12!="0" {print $2,$3,$12,$14}' "$r/tables/events.tsv" |
    sort | uniq -c | while read -r n pad arm addr sym; do
        objdump -dw -Mintel --start-address="0x$addr" --stop-address=$((0x$addr+16)) "$arm/p$pad/buster-cc" |
            awk -v p="$pad" -v a="$arm" -v ip="$addr" -v s="$sym" -v n="$n" \
                '$1==ip ":" {sub(/^[^\t]*\t[^\t]*\t/,""); print p "\t" a "\t" ip "\t" s "\t" n "\t" $0; count++}
                 END {if(count!=1)exit 2}'
    done
