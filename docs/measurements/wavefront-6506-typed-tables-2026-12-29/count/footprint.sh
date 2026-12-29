#!/bin/bash
# Count distinct code spans of the untouched driver for the observed block sets.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
root=$(realpath "${WORK:?set WORK}")
cd "$root/offline"
scratch=$(mktemp -d "$root/footprint.XXXXXX")
clang -O2 -Wall -Wextra -Werror "$here/blocks.c" -o "$scratch/blocks"
printf 'arm\tunit\tstage\tcoverage_percent\tinstructions\tblocks\tstatic_instructions\tspan_bytes\tlines64\tmax_lines_per_set\n'
for a in "$@"; do
    # The label mode adds zero bytes. Check the original counter build and the actual linked text.
    "$scratch/blocks" "$scratch/plain.map" <"$a.s" >"$scratch/test.s"
    cmp "$a.map" "$scratch/plain.map"
    cmp "$a.block.s" "$scratch/test.s"
    "$scratch/blocks" "$scratch/label.map" --labels <"$a.s" >"$scratch/marked.s"
    cmp "$a.map" "$scratch/label.map"
    clang -no-pie "$scratch/marked.s" -lm -o "$scratch/marked"
    objcopy --dump-section .text="$scratch/base.text" "$root/stat/$a" "$scratch/base"
    objcopy --dump-section .text="$scratch/label.text" "$scratch/marked" "$scratch/copy"
    cmp "$scratch/base.text" "$scratch/label.text"
    nm -S --format=posix --radix=d "$scratch/marked" | awk '
        /^mark_first_/ { sub("^mark_first_", "", $1); b[$1]=$3 }
        /^mark_last_/  { sub("^mark_last_", "", $1); e[$1]=$3 }
        END {
            if (!length(b) || length(b)!=length(e)) exit 1
            for(i=0;i<length(b);i++) {
                if (!(i in b) || !(i in e) || e[i]<=b[i]) exit 1
                print i,b[i],e[i]
            }
        }
    ' >"$scratch/spans"
    test "$(wc -l <"$scratch/spans")" = "$(wc -l <"$a.map")"
    for u in raddbg_main radbin_main lnk sqlite3 shell lua33 ctest220 musl1336; do
        for pre in fs- ''; do
            stage=driver
            if [[ -n $pre ]]; then stage=FILE_SCOPE; fi
            f="$pre$a-$u"
            # Take the most frequently executed instruction spans first.
            awk 'FNR==NR {ops[$1]=$3;next}
                 {print $1,ops[$1],ops[$1]*$2}' "$a.map" "$f.out" |
                sort -k3,3nr -k1,1n >"$scratch/rank"
            awk -v total="$(awk '$1=="TOTAL"{print $2}' "$f.hist")" -v a="$a" -v u="$u" -v stage="$stage" '
                function emit(pct) {
                    printf "%s\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",a,u,stage,pct,weight,blocks,ops,bytes,lines,depth
                }
                FNR==NR {b[$1]=$2; e[$1]=$3;next}
                {
                    if (!($1 in b)) exit 1
                    blocks++
                    ops+=$2
                    weight+=$3
                    bytes+=e[$1]-b[$1]
                    for(line=int(b[$1]/64);line<=int((e[$1]-1)/64);line++) {
                        if (line in seen) continue
                        seen[line]=1
                        lines++
                        n=++sets[line%64]
                        if (depth<n) depth=n
                    }
                    if (!p90 && weight>=0.9*total) { emit(90);p90=1 }
                    if (!p99 && weight>=0.99*total) { emit(99);p99=1 }
                }
                END {
                    if (!total || weight!=total) exit 1
                    emit(100)
                }
            ' "$scratch/spans" "$scratch/rank"
        done
    done
done
rm -rf -- "$scratch"
