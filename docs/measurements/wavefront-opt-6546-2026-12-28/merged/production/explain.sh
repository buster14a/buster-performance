#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Follow compare.sh with a small replay of only the files with unequal frames.
set -euo pipefail
export LC_ALL=C BUSTER_TOOLCHAIN=path
if [[ $# != 3 ]]; then
    echo "usage: bash explain.sh SNAPSHOTS COMPARISON NEW_DIRECTORY" >&2
    exit 2
fi
src=$(realpath -e -- "$1")/resolved
run=$(realpath -e -- "$2")
out=$(realpath -m -- "$3")
q=$(cd "$(dirname "$0")" && pwd -P)
k=$(dirname "$q")
r=$(dirname "$k")
mkdir -- "$out"
cd "$out"
mkdir before after
mapfile -d '' -t host < "$run/host.args"
[[ ${#host[@]} -gt 3 ]]
flags=(-O1 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror
       -Wno-unused-function -I"$src/src")
clang -std=c17 -Wall -Wextra -Werror -O2 "$q/live-split.c" -o split
clang "${host[@]}" "${flags[@]}" "$r/irdiff.c" -o diagnose -lm
clang "${host[@]}" "${flags[@]}" "$q/print.c" -o print -lm
sys=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
dates=('-D__TIME__="12:34:56"' '-D__DATE__="Dec 24 2026"')
printf 'unit\tfunction\tlive\tbytes\tfile\n' > modules.tsv
for a in corrected resolved; do
    prev=parent
    if [[ $a == resolved ]]; then prev=corrected; fi
    while read -r stream; do
        key=${stream%.stream}
        [[ $key =~ ^values-[a-zA-Z0-9_]+$ ]]
        file="$src/src/samples/compiler/values/${key#values-}.c"
        for arm in "$prev" "$a"; do
            "$run/$arm/buster-opt" -w -c -O2 "$file" -o "$arm-$key.o" "${sys[@]}" "${dates[@]}" \
                > "$arm.bin" 2> "$arm-$key.log"
            cmp "$arm-$key.o" "$run/extra/$arm/$key.o"
        done
        ./split "$key" "$prev.bin" "$a.bin" >> modules.tsv
    done < "$q/$a.delta"
done
cmp modules.tsv "$q/current-modules.tsv"
awk 'NR>1{p=$1=="values-type_quals"?0:1;print $1,$2,$3,p,p+1}' modules.tsv | sort > actual
awk 'NR>1&&$4+1==$5{print $1,$2,$3,$4,$5}' "$q/current-different.tsv" | sort | cmp - actual
for a in before after; do
    (cd "$a" && sha256sum --quiet -c "$q/extracted-$a.sha256" && [[ $(find . -name '*.ir' | wc -l) == 81 ]])
    ./print "$a/values-type_quals-00005.ir" | cmp - "$q/tq-$a.ir"
    echo "PASS 81 $a dumps agree with the independent extraction"
done
: > flags.txt
: > residual.txt
(
    cd before
    for file in *.ir; do
        status=0
        ../diagnose "$file" "../after/$file" >> ../flags.txt 2>> ../residual.txt || status=$?
        if [[ $file == values-type_quals-00005.ir ]]; then
            [[ $status == 1 ]]
        else
            [[ $status == 0 ]]
        fi
    done
)
cmp flags.txt "$q/current-flags.txt"
cmp residual.txt "$q/current-unexplained.txt"
grep -v '^values-type_quals-' flags.txt | cmp - "$q/extracted-fields.txt"
sed -E 's/-[0-9]{5}\.ir /.ir /' "$q/extracted-fields.txt" | cmp - "$k/ir/fields-O2.txt"
echo "PASS 80 live bodies with the same 108 field changes as standalone O2"
echo "PASS tq_old alone has additional changes, both text dumps match"
