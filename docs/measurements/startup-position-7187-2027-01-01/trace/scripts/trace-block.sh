#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Run a single locked trace block for Buster #7187 matched F/B/L position study.
# Usage: bash trace-block.sh BLOCK_ID PAD R:ORD:COPY ...
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000

block_id=$1
pad=$2
shift 2
rounds=("$@")

# Hardware and environment seals
test "$BUSTER_9700X_HELD" = 1
test "$(cat /proc/sys/kernel/randomize_va_space)" = 2
test "$(getconf PAGESIZE)" = 4096
test "$(awk '/^Cpus_allowed_list:/{print $2}' /proc/self/status)" = 2
test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2
test "$(printf %s "$PWD" | wc -c)" = 53
echo "seal cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53"
uname -srm
getconf GNU_LIBC_VERSION
perf --version
echo "perf_event_paranoid=$(cat /proc/sys/kernel/perf_event_paranoid)"
echo "kptr_restrict=$(cat /proc/sys/kernel/kptr_restrict)"
sha256sum /usr/lib/libc.so.6 /usr/lib/ld-linux-x86-64.so.2

verify_stage() {
    sha256sum --quiet -c probes.sha256 -c fixed.sha256 -c sources.sha256
    (cd bins && sha256sum --quiet -c ../build/candidate.sha256)
    (cd lists && sha256sum --quiet -c ../lists.sha256)
    for alias in slot0000001 slot0000002; do
        test "$(readlink "wavefront-inputs/c-testsuite/tests/$alias")" = single-exec
    done
}

verify_stage
echo "Preflight hashes verified"

out_dir="blocks/$block_id"
test ! -e "$out_dir"
mkdir -p "$out_dir"

case "$pad" in
    0)    count=23; target_pos_L=17;;
    3168) count=25; target_pos_L=17;;
    3696) count=28; target_pos_L=20;;
    *)    echo "unsupported pad $pad" >&2; exit 2;;
esac

if [[ ! -d checks ]]; then
    mkdir -p checks
    bash tools/places-script tools/places checks bins t7s:cc t7s:shared
    (cd checks && sha256sum --quiet -c ../build/places.sha256)
    echo "Places check verified"
fi

d=$(mktemp -d /dev/shm/wf7187-units.XXXXXXXX)
cleanup() {
    rm -f -- "$d"/a00c?? "$d"/tmp.o "$d"/perf.data "$d"/perf.data.old
    rmdir -- "$d" 2>/dev/null || true
}
trap cleanup EXIT

meta="$out_dir/meta.txt"
{
    echo "block=$block_id pad=$pad count=$count target_pos_L=$target_pos_L stage=$PWD copy_dir=$d"
    echo "uname=$(uname -srm)"
    echo "glibc=$(getconf GNU_LIBC_VERSION)"
    echo "perf=$(perf --version)"
    echo "paranoid=$(cat /proc/sys/kernel/perf_event_paranoid) kptr=$(cat /proc/sys/kernel/kptr_restrict)"
    sha256sum /usr/lib/libc.so.6 /usr/lib/ld-linux-x86-64.so.2
} > "$meta"

# Create 4 fresh physical copies on tmpfs (exact A/A naming a00c00..a00c03)
src_bin="bins/t7s/p${pad}/buster-cc"
expected_bin_sha=$(sha256sum "$src_bin" | cut -c1-64)
declare -A seen_ino=()
for c in 0 1 2 3; do
    cname=$(printf 'a00c%02d' "$c")
    cp --reflink=never "$src_bin" "$d/$cname"
    actual_sha=$(sha256sum "$d/$cname" | cut -c1-64)
    test "$actual_sha" = "$expected_bin_sha"
    st_info=$(stat -c '%d %i %h %a' "$d/$cname")
    read -r dev ino nlink mode <<< "$st_info"
    test "$nlink" = 1
    test -z "${seen_ino[$dev:$ino]:-}"
    seen_ino[$dev:$ino]=1
    echo "copy=$cname dev=$dev ino=$ino nlink=$nlink mode=$mode sha256=$actual_sha" >> "$meta"
done

declare -A list_sha=()
for k in F B L; do
    lfile="lists/${k}0-${pad}"
    list_sha[$k]=$(sha256sum "$lfile" | cut -c1-64)
    echo "list=${k}0-${pad} count=$count sha256=${list_sha[$k]}" >> "$meta"
done

for spec in "${rounds[@]}"; do
    IFS=: read -r r ord cidx <<< "$spec"
    test "${#ord}" = 3
    cname=$(printf 'a00c%02d' "$cidx")
    for pos in 0 1 2; do
        k="${ord:$pos:1}"
        tag=$(printf 'r%02d_%s_%d' "$r" "$k" "$pos")
        lpath="$PWD/lists/${k}0-${pad}"
        lhash="${list_sha[$k]}"
        pdata="$d/perf.data"
        rm -f "$pdata" "$pdata.old"
        perf record -q -B --no-buildid-cache -m 16M -e minor-faults -d -c 1 -o "$pdata" -- \
            env -i PATH=/usr/bin:/bin LC_ALL=C SOURCE_DATE_EPOCH=1700000000 \
            tools/fault-child \
                --bin "$d/$cname" \
                --list "$lpath" \
                --expect-list-sha256 "$lhash" \
                --expect-count "$count" \
                --out "$d/tmp.o" \
                --prefix 00 \
                --pad-ptrs 2 \
                --pad-bytes 40 \
                --verify \
                --report-rusage \
            > "$out_dir/${tag}.out" 2> "$out_dir/${tag}.err"

        # Compact perf report -D event summary tail + strict zero-loss check
        perf report -i "$pdata" -D 2>/dev/null | tail -n 30 > "$out_dir/${tag}.stats"
        if grep -qE 'LOST events:[[:space:]]*[1-9]|LOST_SAMPLES events:[[:space:]]*[1-9]' "$out_dir/${tag}.stats"; then
            echo "ERROR: lost perf events in $tag" >&2
            exit 3
        fi
        grep -q 'TOTAL events:' "$out_dir/${tag}.stats"

        # Extract full non-kernel-module MMAP2, FORK, COMM, EXIT, LOST, and SAMPLE stream
        perf script -i "$pdata" \
            --show-mmap-events --show-task-events --show-lost-events \
            -F comm,pid,tid,time,period,misc,addr,ip,sym,symoff,dso,dsoff \
            | grep -v 'PERF_RECORD_MMAP2 -1/0:' > "$out_dir/${tag}.script"
        rm -f "$pdata" "$pdata.old"
        echo "done $tag order=$ord copy=$cname"
    done
done

verify_stage
echo "Postflight hashes verified"
