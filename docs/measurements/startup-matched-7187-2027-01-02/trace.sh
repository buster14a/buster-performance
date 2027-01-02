#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Adapted from startup-disputes-7187-2027-01-02/trace/scripts/trace-wave.sh
# at 41a4c0f669 for the two singleton pairs, retaining their original names.
set -euo pipefail
cycle=$1
[[ $cycle =~ ^[0-6]$ ]]
log=evidence/locks/$cycle.log
test ! -e "$log"
exec > "$log" 2>&1
date -u --iso-8601=ns
test "$BUSTER_9700X_HELD" = 1
head -1 /var/lib/buster-9700x/owner | cut -d' ' -f1-2 | grep -F "$EXCLUSIVE_OWNER"
grep -m1 '^model name' /proc/cpuinfo | grep -F 9700X
test "$(awk '/^Cpus_allowed_list:/{print $2}' /proc/self/status)" = 2
test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2
test "$(cat /proc/sys/kernel/randomize_va_space)" = 2
test "$(getconf PAGESIZE)" = 4096
test "${#PWD}" = 53
test "$(wc -l < pins/list)" = 1
test "$(cat pins/list)" = "$PWD/wavefront-inputs/c-testsuite/tests/single-exec/00162.c"
echo 'cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53'
uname -srm
getconf GNU_LIBC_VERSION
perf --version
cat /proc/loadavg
sha256sum --quiet -c freeze.sha256
sha256sum -c pins/runtime.sha256
sha256sum -c pins/inputs.sha256
(cd bins && sha256sum -c ../pins/images.sha256)
sha256sum freeze.sha256 pins/schedule.tsv
digest=$(sha256sum pins/list | cut -d' ' -f1)
manifest=evidence/copies.tsv
if [[ $cycle == 0 ]]; then
    test ! -e "$manifest"
    printf 'pad\tarm\tcopy\tname\tdevice\tinode\tsha256\n' > "$manifest"
    declare -A seen=()
    for pad in 3168 3696; do
        dst=$(mktemp -d /dev/shm/wf7187-units.XXXXXXXX)
        echo "$dst" > "evidence/dirs/$pad"
        arms=(t5s:3 t7s:5)
        if [[ $pad == 3696 ]]; then arms=(t4s:1 t7s:5); fi
        for item in "${arms[@]}"; do
            arm=${item%:*}
            id=${item#*:}
            src=bins/$arm/p$pad/buster-cc
            for k in {0..3}; do
                name=a0${id}c0$k
                cp --reflink=never "$src" "$dst/$name"
                cmp "$src" "$dst/$name"
                read -r dev ino links < <(stat -c '%d %i %h' "$dst/$name")
                test "$links" = 1
                test -z "${seen[$dev:$ino]:-}"
                seen[$dev:$ino]=1
                hash=$(sha256sum "$dst/$name" | cut -d' ' -f1)
                printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$pad" "$arm" "$k" "$name" "$dev" "$ino" "$hash" >> "$manifest"
            done
        done
    done
fi
verify_copies() {
    test "$(wc -l < "$manifest")" = 17
    while read -r p a c file device inode expected; do
        dir=$(cat "evidence/dirs/$p")
        test "$(stat -c '%d %i %h' "$dir/$file")" = "$device $inode 1"
        test "$(sha256sum "$dir/$file" | cut -d' ' -f1)" = "$expected"
        cmp "bins/$a/p$p/buster-cc" "$dir/$file"
    done < <(tail -n +2 "$manifest")
    sha256sum "$manifest"
}
verify_copies
tmp=$(mktemp -d /dev/shm/wf7187-perf.XXXXXXXX)
trap 'rm -f -- "$tmp/data" "$tmp/data.old" "$tmp/raw"; rmdir -- "$tmp"' EXIT
n=0
while read -r ordinal wave round pad slot arm copy name historic <&3; do
    test "$ordinal" = "$((cycle*16+n))"
    test "$wave" = "$cycle"
    dst=$(cat "evidence/dirs/$pad")
    tag=$(printf 'evidence/raw/%03d' "$ordinal")
    test ! -e "$tag.out"
    printf 'launch %s %s %s %s %s %s %s\n' "$ordinal" "$round" "$pad" "$slot" "$arm" "$copy" "$name"
    perf record -q -B --no-buildid-cache -m 16M -e minor-faults -d -c 1 -o "$tmp/data" -- \
        env -i PATH=/usr/bin:/bin LC_ALL=C SOURCE_DATE_EPOCH=1700000000 \
        tools/fault-child --bin "$dst/$name" --list "$PWD/pins/list" --expect-list-sha256 "$digest" \
        --expect-count 1 --out "$dst/tmp.o" --prefix 00 --pad-ptrs 2 --pad-bytes 40 \
        --verify --report-rusage > "$tag.out" 2> "$tag.err" 3<&-
    perf report -i "$tmp/data" -D | sed -n '/^Aggregated stats:/,$p' > "$tag.stats"
    grep -q 'TOTAL events:' "$tag.stats"
    if grep -Eq 'LOST(_SAMPLES)? events:[[:space:]]*[1-9]' "$tag.stats"; then exit 3; fi
    perf script -i "$tmp/data" --no-demangle --show-mmap-events --show-task-events --show-lost-events \
        -F comm,pid,tid,time,period,misc,addr,ip,sym,symoff,dso,dsoff \
        | grep -v 'PERF_RECORD_MMAP2 -1/0:' > "$tmp/raw"
    # Preserve kernel symbols and fault addresses but never numerical kernel IPs.
    awk '/PERF_RECORD_/ {print; next}
         substr($3,1,1)=="K" {if(NF!=11) exit 3; $9="0"} {print}' "$tmp/raw" > "$tag.script"
    if grep -q PERF_RECORD_LOST "$tag.script"; then exit 3; fi
    test "$(wc -l < "$tmp/raw")" = "$(wc -l < "$tag.script")"
    rm -f -- "$tmp/data" "$tmp/raw"
    n=$((n+1))
done 3< <(awk -v c="$cycle" 'NR>1 && $2==c' pins/schedule.tsv)
test "$n" = 16
verify_copies
(cd bins && sha256sum --quiet -c ../pins/images.sha256)
sha256sum --quiet -c freeze.sha256
cat /proc/loadavg
date -u --iso-8601=ns
echo "complete cycle=$cycle"
