#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Run one locked cycle hold (cyc0..cyc6 = 4 matched rounds, 2 PS + 2 SP, all 4 copies once)
# for Buster #7187 disputed startup comparisons (t6p vs t6s -O0, per 2399efe95d/PLAN.md).
#
# Inside every round: runs pad 0 (f0-0, 23 files) first, then pad 1056 (f0-1056, 29 files),
# preserving exact original slot names (a04c0k, a05c0k), relative order, and the EXACT SAME
# 4 physical tmpfs inodes per arm and pad across all 7 cycles (16 distinct inodes total).
#
# Usage:
#   bash trace-scripts/trace-wave.sh CYC_ID ROUND:REL:COPY ...
# Example:
#   bash trace-scripts/trace-wave.sh cyc0 0:SP:0 1:SP:1 2:PS:2 3:PS:3
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000

block_id=$1
shift
rounds=("$@")
test "${#rounds[@]}" = 4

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
    sha256sum --quiet -c probes.sha256 -c sources.sha256
    (cd bins && sha256sum --quiet -c ../four.sha256 -c ../trace-pins/target-images.sha256)
    (cd lists && sha256sum --quiet -c ../lists.sha256)
}

verify_stage
echo "Preflight hashes verified"

out_dir="blocks/$block_id"
test ! -e "$out_dir"
mkdir -p "$out_dir" trace-state

lhash_p0=$(sha256sum lists/f0-0 | cut -c1-64)
lhash_p1056=$(sha256sum lists/f0-1056 | cut -c1-64)
test "$(wc -l < lists/f0-0)" = 23
test "$(wc -l < lists/f0-1056)" = 29

# Initialize persistent 16 physical tmpfs copies once on cyc0; verify exact same 16 inodes on cyc1..cyc6
copies_manifest="trace-state/copies-manifest.txt"
dirs_env="trace-state/copy-dirs.env"

if [[ "$block_id" == "cyc0" ]]; then
    test ! -e "$copies_manifest" && test ! -e "$dirs_env"
    d_p0=$(mktemp -d /dev/shm/wf7187-units.XXXXXXXX)
    d_p1056=$(mktemp -d /dev/shm/wf7187-units.XXXXXXXX)
    test "$(printf %s "$d_p0" | wc -c)" = 30
    test "$(printf %s "$d_p1056" | wc -c)" = 30
    printf 'd_p0=%q\nd_p1056=%q\n' "$d_p0" "$d_p1056" > "$dirs_env"

    declare -A seen_ino=()
    : > "$copies_manifest"
    for pad in 0 1056; do
        dir_var="d_p${pad}"
        cdir="${!dir_var}"
        for arm_spec in "t6p:4" "t6s:5"; do
            IFS=: read -r arm aidx <<< "$arm_spec"
            src_bin="bins/${arm}/p${pad}/buster-cc"
            expected_sha=$(sha256sum "$src_bin" | cut -c1-64)
            for c in 0 1 2 3; do
                cname=$(printf 'a%02dc%02d' "$aidx" "$c")
                cp --reflink=never "$src_bin" "$cdir/$cname"
                actual_sha=$(sha256sum "$cdir/$cname" | cut -c1-64)
                test "$actual_sha" = "$expected_sha"
                st_info=$(stat -c '%d %i %h %a' "$cdir/$cname")
                read -r dev ino nlink mode <<< "$st_info"
                test "$nlink" = 1
                test -z "${seen_ino[$dev:$ino]:-}"
                seen_ino[$dev:$ino]=1
                echo "copy=$cname pad=$pad arm=$arm cidx=$c dev=$dev ino=$ino nlink=$nlink mode=$mode sha256=$actual_sha" >> "$copies_manifest"
            done
        done
    done
    test "$(wc -l < "$copies_manifest")" = 16
    echo "Created and verified 16 persistent physical tmpfs copies (4 copies x 2 arms x 2 pads)"
fi

# Load and verify all 16 persistent copies have identical (dev, ino, nlink=1, mode, sha256)
# shellcheck source=/dev/null
source "$dirs_env"

verify_persistent_copies() {
    local count_ok=0
    while read -r f_copy f_pad f_arm f_cidx f_dev f_ino f_nlink f_mode f_sha; do
        cname=${f_copy#copy=}
        pad=${f_pad#pad=}
        exp_dev=${f_dev#dev=}
        exp_ino=${f_ino#ino=}
        exp_sha=${f_sha#sha256=}
        dir_var="d_p${pad}"
        cdir="${!dir_var}"
        st_info=$(stat -c '%d %i %h %a' "$cdir/$cname")
        read -r dev ino nlink mode <<< "$st_info"
        test "$dev" = "$exp_dev"
        test "$ino" = "$exp_ino"
        test "$nlink" = 1
        got_sha=$(sha256sum "$cdir/$cname" | cut -c1-64)
        test "$got_sha" = "$exp_sha"
        count_ok=$(( count_ok + 1 ))
    done < "$copies_manifest"
    test "$count_ok" = 16
}

verify_persistent_copies
echo "Persistent 16 copy inodes verified preflight"

meta="$out_dir/meta.txt"
{
    echo "block=$block_id stage=$PWD copy_dir_p0=$d_p0 copy_dir_p1056=$d_p1056"
    echo "uname=$(uname -srm)"
    echo "glibc=$(getconf GNU_LIBC_VERSION)"
    echo "perf=$(perf --version)"
    echo "paranoid=$(cat /proc/sys/kernel/perf_event_paranoid) kptr=$(cat /proc/sys/kernel/kptr_restrict)"
    echo "list=f0-0 count=23 target_pos=4 target_file=00068.c sha256=$lhash_p0"
    echo "list=f0-1056 count=29 target_pos=21 target_file=00181.c sha256=$lhash_p1056"
    sha256sum /usr/lib/libc.so.6 /usr/lib/ld-linux-x86-64.so.2
    cat "$copies_manifest"
} > "$meta"

# Temp work dir for perf.data and raw.script (never leaves binary perf.data behind)
work_tmp=$(mktemp -d /dev/shm/wf7187-perf.XXXXXXXX)
cleanup_tmp() {
    rm -f -- "$work_tmp/perf.data" "$work_tmp/perf.data.old" "$work_tmp/raw.script"
    rmdir -- "$work_tmp" 2>/dev/null || true
}
trap cleanup_tmp EXIT

for spec in "${rounds[@]}"; do
    IFS=: read -r r rel cidx <<< "$spec"
    case "$rel" in
        PS) pair=("t6p:4" "t6s:5") ;;
        SP) pair=("t6s:5" "t6p:4") ;;
        *)  echo "invalid relative order: $rel" >&2; exit 2 ;;
    esac

    # Per 2399efe95d/PLAN.md: per round, run pad 0 (f0-0) first, then pad 1056 (f0-1056)
    for pad in 0 1056; do
        if [[ "$pad" == 0 ]]; then
            count=23; lpath="$PWD/lists/f0-0"; lhash="$lhash_p0"; cdir="$d_p0"
        else
            count=29; lpath="$PWD/lists/f0-1056"; lhash="$lhash_p1056"; cdir="$d_p1056"
        fi

        for ppos in 0 1; do
            IFS=: read -r arm aidx <<< "${pair[$ppos]}"
            cname=$(printf 'a%02dc%02d' "$aidx" "$cidx")
            tag=$(printf 'p%d_r%02d_%s_%d' "$pad" "$r" "$arm" "$ppos")
            pdata="$work_tmp/perf.data"
            rawsc="$work_tmp/raw.script"
            rm -f "$pdata" "$pdata.old" "$rawsc"

            perf record -q -B --no-buildid-cache -m 16M -e minor-faults -d -c 1 -o "$pdata" -- \
                env -i PATH=/usr/bin:/bin LC_ALL=C SOURCE_DATE_EPOCH=1700000000 \
                tools/fault-child \
                    --bin "$cdir/$cname" \
                    --list "$lpath" \
                    --expect-list-sha256 "$lhash" \
                    --expect-count "$count" \
                    --out "$cdir/tmp.o" \
                    --prefix 00 \
                    --pad-ptrs 2 \
                    --pad-bytes 40 \
                    --verify \
                    --report-rusage \
                > "$out_dir/${tag}.out" 2> "$out_dir/${tag}.err"

            # Compact perf report -D summary + strict zero-loss check
            perf report -i "$pdata" -D 2>/dev/null | tail -n 30 > "$out_dir/${tag}.stats"
            if grep -qE 'LOST events:[[:space:]]*[1-9]|LOST_SAMPLES events:[[:space:]]*[1-9]' "$out_dir/${tag}.stats"; then
                echo "ERROR: lost perf events in $tag" >&2
                exit 3
            fi
            grep -q 'TOTAL events:' "$out_dir/${tag}.stats"

            # Extract non-kernel-module MMAP2, FORK, COMM, EXIT, LOST, and SAMPLE stream
            perf script -i "$pdata" --no-demangle \
                --show-mmap-events --show-task-events --show-lost-events \
                -F comm,pid,tid,time,period,misc,addr,ip,sym,symoff,dso,dsoff \
                | grep -v 'PERF_RECORD_MMAP2 -1/0:' > "$rawsc"

            if grep -q 'PERF_RECORD_LOST' "$rawsc"; then
                echo "ERROR: PERF_RECORD_LOST in $tag" >&2
                exit 3
            fi

            # Redact numeric kernel IPs (misc starting with K) to 0 while preserving kernel symbol+offset & DSO.
            awk '
                /PERF_RECORD_/ { print; next }
                substr($3, 1, 1) == "K" && NF == 11 {
                    $9 = "0"
                    print
                    next
                }
                { print }
            ' "$rawsc" > "$out_dir/${tag}.script"
            test "$(wc -l < "$rawsc")" = "$(wc -l < "$out_dir/${tag}.script")"
            if awk '!/PERF_RECORD_/ && substr($3, 1, 1) == "K" && $9 != "0" { bad=1 } END { exit bad }' "$out_dir/${tag}.script"; then
                :
            else
                echo "ERROR: unredacted kernel IP remained in $tag" >&2
                exit 3
            fi
            rm -f "$pdata" "$pdata.old" "$rawsc"
            echo "done $tag rel=$rel arm=$arm copy=$cname"
        done
    done
done

verify_persistent_copies
verify_stage
echo "Postflight hashes and 16 persistent inodes verified"
