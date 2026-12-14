#!/usr/bin/env bash
set -euo pipefail

case "$1" in
    st) unit=speedtest1; symbol=sqlite3VdbeExec ;;
    lua) unit=lvm; symbol=luaV_execute ;;
    *) exit 2 ;;
esac
mkdir -p base aligned results
{
    date -u +%FT%TZ
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8 || true
} >> results/builds.txt

cc -std=c17 -O2 -Wall -Wextra -Werror -o align-dispatch align-dispatch.c
./align-dispatch "$1" < "original/$unit.s" > "base/$unit.s" 2> "results/$1-candidates.txt" ||
    { cat "results/$1-candidates.txt" >&2; exit 1; }
as -o "base/$unit.o" "base/$unit.s"
nm -nS --defined-only "base/$unit.o" |
    gawk -v symbol="$symbol" '
        $NF ~ /^buster3909_begin_/ { key = substr($NF, 18); start[key] = strtonum("0x" $1) }
        $NF ~ /^buster3909_end_/ { key = substr($NF, 16); stop[key] = strtonum("0x" $1) }
        END {
            if (length(start) == 0 || length(start) != length(stop)) exit 2
            for (key = 1; key <= length(start); key++) {
                if (stop[key] <= start[key] || stop[key] - start[key] > 64) exit 3
                printf "%d\t%d\n", key, stop[key] - start[key]
            }
        }' > "results/$1-spans.tsv"
./align-dispatch "$1" "results/$1-spans.tsv" < "original/$unit.s" > "aligned/$unit.s" 2> "results/$1-aligned.txt"
as -o "aligned/$unit.o" "aligned/$unit.s"
variants=(original base aligned)
if [[ $1 == st ]]; then
    # Anchor the containing atom at 64 bytes and choose the first 16-byte
    # entry phase that fits the dispatch, keeping the function body intact.
    shift=$(nm -nS --defined-only "base/$unit.o" | gawk -v symbol="$symbol" '
        $NF == symbol { origin = strtonum("0x" $1) }
        $NF == "buster3909_begin_1" { first = strtonum("0x" $1) }
        $NF == "buster3909_end_1" { last = strtonum("0x" $1) - 1 }
        END {
            if (!origin || first < origin || last < first) exit 2
            for (shift = 0; shift < 64; shift += 16) {
                if (int((first - origin + shift) / 64) == int((last - origin + shift) / 64)) {
                    print shift
                    exit
                }
            }
            exit 3
        }')
    mkdir -p entry
    awk -v sym="$symbol:" -v shift="$shift" '
        $0 == sym { print "\t.p2align 6, 0xcc"; if (shift) printf "\t.skip %d, 0xcc\n", shift }
        { print }
    ' "base/$unit.s" > "entry/$unit.s"
    as -o "entry/$unit.o" "entry/$unit.s"
    printf 'entry padding %s bytes\n' "$shift"
    variants+=(entry)
fi
for variant in "${variants[@]}"; do
    objcopy --dump-section ".text=$variant/$unit.text" "$variant/$unit.o" "$variant/$unit.copy.o"
    nm -S --defined-only "$variant/$unit.o" | awk -v sym="$symbol" -v var="$variant" '$NF == sym { print var, $0 }'
    size -A "$variant/$unit.o" | awk -v var="$variant" '$1 == ".text" { print var, $0 }'
done
if cmp -s "original/$unit.text" "base/$unit.text"; then
    echo "$unit original and base .text match byte for byte"
else
    echo "$unit original and base .text differ before relocations"
fi
for variant in "${variants[@]}"; do sha256sum "$variant/$unit".{s,o}; done > "results/$1-objects.sha256"
{
    date -u +%FT%TZ
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8 || true
} >> results/builds.txt
