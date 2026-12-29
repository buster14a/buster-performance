#!/usr/bin/env bash
# Run from the output directory prepared by reproduce.sh.
set -euo pipefail
export LC_ALL=C
recipe=$(dirname "$(realpath "$0")")
ld=$1
read -ra link < link
read -ra joint < parent-link
joint+=(-Wl,-T,../combined.ld)
printf 'pad\tfrom\tto\tfunctions\tmoved_9\tbytes_changed_9\tmoved_all\tbytes_changed_all\n' > joint.tsv
printf 'pad\tlink\tdebug_entry\tdebug_line_710_711_712\tverified\n' > line.tsv
printf 'pad\tfrom_pre_m1_to\tmoved_9\tbytes_changed_9\tmoved_names\n' > source.tsv
: > joint.sha256
for n in 0 528 1056 1584 2112 2640 3168 3696; do
    (
        cd tree
        p=../head/p$n
        plain=("$p/buster-cc-pad.o" "$p/buster-cc.o")
        clang "${plain[@]}" -o "$p/plain" "${link[@]}"
        clang "${plain[@]}" -o "$p/plain-ld" "${joint[@]}"
        cmp "$p/plain" "$p/plain-ld"
        clang "${plain[@]}" ../head/dbg4160.o -o "$p/dbg4160" "${link[@]}"
        for f in wf_cc_dbg dbg4160; do
            clang "${plain[@]}" "../head/$f.o" -o "$p/$f.joint" "${joint[@]}"
        done
    )
    p=head/p$n
    python3 "$recipe/compare.py" "$n" >> joint.tsv
    sha256sum "$p"/{plain,buster-cc,dbg4160,wf_cc_dbg.joint,dbg4160.joint} >> joint.sha256
    for f in buster-cc dbg4160 wf_cc_dbg.joint dbg4160.joint grown; do
        nm --defined-only "$p/$f" | grep -w 'T wf_cc_dbg_run' >/dev/null
        readelf -Wl "$p/$f" > "$p/$f.segments"
        if grep -q ' RWE ' "$p/$f.segments"; then exit 1; fi
        "$p/$f" -g1 -c line.c -o "$p/$f.line.o"
        llvm-dwarfdump --verify "$p/$f.line.o" > "$p/$f.verify"
        grep -q '^No errors\.' "$p/$f.verify"
        llvm-dwarfdump --debug-line "$p/$f.line.o" > "$p/$f.rows"
        grep -A1 -E '^file_names\[ +1\]:' "$p/$f.rows" | grep 'name: "check-6775.c"' >/dev/null
        for l in 710 711 712; do
            grep -Eq "^0x[^ ]+ +$l +[0-9]+ +1 +.*is_stmt" "$p/$f.rows"
        done
        printf '%s\t%s\tstrong\tpass\tpass\n' "$n" "$f" >> line.tsv
        cmp "$p/buster-cc.line.o" "$p/$f.line.o"
    done
    "$p/plain" -c line.c -o "$p/plain-basic.o"
    for f in wf_cc_dbg.joint dbg4160.joint; do
        "$p/$f" -c line.c -o "$p/$f-basic.o"
        cmp "$p/plain-basic.o" "$p/$f-basic.o"
    done
    tail -1 joint.tsv
done
for f in wf_cc_dbg.joint dbg4160.joint; do
    BUSTER_WF_HOST_TIER=zen5 bin/wf_gates --fixture debug "$PWD/head/p0/$f" "$(command -v clang)" "$ld" \
        > "$f.fixtures" 2>&1 || { tail -12 "$f.fixtures"; exit 1; }
    tail -1 "$f.fixtures"
done
