#!/usr/bin/env bash
# Run from buster at fdadc03e58ca4ee9c384386b6e86b673434b18f2 with the pinned Clang and build tools on PATH.
# Give an empty output directory. Keep the two alternative scripts beside this file.
set -euo pipefail
export LC_ALL=C
root=$PWD
recipe=$(dirname "$(realpath "$0")")
mkdir -p "$1"
R=$(realpath "$1")
test -z "$(ls -A "$R")"
D=$(mktemp -d)
echo "Build directory $D" >&2
mkdir "$D/current"
cp "$recipe/tail.ld" "$recipe/warm.ld" "$D/"
git show c9bc9002d44b010be71917b8c7b3b02bc70ceee6:src/buster/app/drivers.flags | sed -n 's/^buster-cc link //p' > "$D/link"
mapfile -d '' -t host < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
read -ra compile <<< "$(sed -n 's/^buster-cc compile //p' src/buster/app/drivers.flags)"
clang -O2 src/buster/tools/dev/bench.c -o "$D/wf_bench" -lm
for n in 0 528 1056 1584 2112 2640 3168 3696; do
    clang "${host[@]}" "${compile[@]}" -DBUSTER_WF_HOT_PAD_BYTES="$n" -Isrc -c src/buster/app/cc.c -o "$D/current/cc$n.o"
    clang -DWF_PAD_BYTES="$n" -c src/buster/tools/dev/pad.c -o "$D/pad$n.o"
done
cd "$D/current"
printf 'order\tpad\tsection\tbytes\tordinary\twarm\thot\tchanged_ordinary\tchanged_warm\tchanged_hot\n' > "$R/movement.tsv"
printf 'order\tpad\ttext_size\n' > "$R/size.tsv"
printf 'order\tpad\tsymbol\taddress\n' > "$R/addresses.tsv"
: > "$R/links.sha256"
: > "$R/placements.txt"
printf 'order\tsection\tbytes\tchanged_ordinary\tchanged_warm\tchanged_hot\n' > "$R/other-growth.tsv"
for arm in base tail warm head; do
    flags=$(cat ../link)
    case "$arm" in
      head) flags="$flags -Wl,-T,$root/src/buster/app/cc.ld" ;;
      warm|tail) flags="$flags -Wl,-T,../$arm.ld" ;;
    esac
    for n in 0 528 1056 1584 2112 2640 3168 3696; do
        objdump -t cc$n.o | awk '$3=="F" && ($4==".text" || $4~/^\.text.wf_(hot|warm)_/){print $6, ($4==".text" ? "ordinary" : ($4~/hot/?"hot":"warm"))}' | sort > names
        bin=$arm$n
        clang ../pad$n.o cc$n.o -o $bin $flags
        sha256sum $bin >> "$R/links.sha256"
        size "$bin" | awk -v a=$arm -v p=$n 'NR==2{print a"\t"p"\t"$1}' >> "$R/size.tsv"
        nm --defined-only "$bin" | awk '$2~/^[tT]$/ {print $3,"0x"$1}' | sort > before
        awk -v a=$arm -v p=$n '$1~/^wf_(cc_start|eval_expr|lower_function_body_fast|lex_tile_core|pp_expand_raw_to_tile|encode_flush|handle_directive|warp_inactive_if|lower_function)$/ {print a"\t"p"\t"$1"\t"$2}' before >> "$R/addresses.tsv"
        tests=(.text.unlikely.:4080 .text.unlikely.:4160 .text.wf_cold_tail:4160 .text.wf_cold:4160 .text.wf_cold_end:4160)
        if [ "$n" = 0 ]; then tests+=(.text:4160 .text.wf_warm_fe:4160 .text.wf_diagnostic:4160 .text.wf_eh:4160); fi
        for test in "${tests[@]}"; do
            section=${test%:*}; bytes=${test#*:}
            llvm-objcopy -O binary --only-section="$section" cc$n.o code.bin
            test -s code.bin
            truncate -s +$bytes code.bin
            llvm-objcopy --update-section="$section=code.bin" cc$n.o grow.o
            llvm-objcopy -O binary --only-section="$section" grow.o check.bin
            cmp code.bin check.bin
            clang ../pad$n.o grow.o -o grown $flags
            nm --defined-only grown | awk '$2~/^[tT]$/ {print $3,"0x"$1}' | sort > after
            join names before | join - after > both
            test "$(wc -l < both)" = "$(wc -l < names)"
            case "$section" in
                .text.unlikely.*|.text.wf_cold*) ;;
                *)
                    awk -v a="$arm" -v s="$section" -v b="$bytes" 'BEGIN{OFS="\t"}$3!=$4{c[$2]++} END{print a,s,b,c["ordinary"]+0,c["warm"]+0,c["hot"]+0}' both >> "$R/other-growth.tsv"
                    continue
                    ;;
            esac
            awk -v a=$arm -v p=$n -v s="$section" -v b=$bytes 'BEGIN{OFS="\t"}{t[$2]++;if($3!=$4)c[$2]++} END{print a,p,s,b,t["ordinary"],t["warm"],t["hot"],c["ordinary"]+0,c["warm"]+0,c["hot"]+0}' both >> "$R/movement.tsv"
            if [ "$arm" = head ]; then awk '$3!=$4{print;exit 1}' both; fi
        done
    done
    "$D/wf_bench" --check-placements --line-places 4 ${arm}{0,528,1056,1584,2112,2640,3168,3696} >> "$R/placements.txt"
    tail -1 "$R/placements.txt"
done
