#!/bin/bash
# Short locked CPU-2 fault-child screen for #7187 successor diagnostic.
# Runs ONE level (O0 or O2) across all 8 pads, 5 reps, ctest220 + 32x int.c, real ASLR,
# equal-length /dev/shm paths, separate stderr capture, busy/load logging.
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000

tag=$1       # e.g. screen1
level=$2     # 0 or 2
reps=$3      # e.g. 5
shift 3
arms=("$@")  # list of arm names (found in parent bins/ or neon/successor/bins/)

PARENT=~/buster-fast-bench/7187-readiness-6b37965b
PRIV="$PARENT/neon/successor"
OUT="$PRIV/raw/${tag}-O${level}.tsv"
mkdir -p "$PRIV/raw" "$PRIV/logs" "$PRIV/places"

date -u --iso-8601=ns
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg
echo "command: fault-child screen tag=$tag level=O$level reps=$reps arms=(${arms[*]}) pads=8 jobs=(ctest220,int32)"
test -n "${BUSTER_9700X_HELD:-}"
grep -m1 "^model name" /proc/cpuinfo | grep -F 9700X
cat /sys/devices/system/cpu/online
test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2

list_sha=$(cut -c1-64 "$PARENT/small/list.sha256")
w=$(mktemp -d /dev/shm/wf7187-succ.XXXXXXXX)
trap 'rm -rf -- "$w"' EXIT

# Build 32-line sorted unique int.c list (equal-length copies in $w/int/)
mkdir -p "$w/int"
: > "$w/int32.list"
for n in $(seq -w 1 32); do
    cp "$PARENT/int.c" "$w/int/i${n}.c"
    echo "$w/int/i${n}.c" >> "$w/int32.list"
done
int32_sha=$(sha256sum "$w/int32.list" | cut -c1-64)

if [ "$level" = "0" ]; then
    pfx=00; pp=2; pb=40
    # Run places-script once for any private candidate arms
    echo "--- places check ---"
    p_args=()
    for arm in "${arms[@]}"; do
        if [ -d "$PRIV/bins/$arm" ]; then
            if [[ "$arm" == *s ]]; then
                p_args+=("${arm}:cc" "${arm}:shared")
            else
                p_args+=("${arm}:cc" "${arm}:embed")
            fi
        fi
    done
    if [ "${#p_args[@]}" -gt 0 ]; then
        bash "$PARENT/places-script" "$PARENT/tools/places" "$PRIV/places" "$PRIV/bins" "${p_args[@]}"
    fi
else
    pfx=E2; pp=1; pb=40
fi

: > "$OUT"
pads=(0 528 1056 1584 2112 2640 3168 3696)
for pad in "${pads[@]}"; do
    # Copy all arms for this pad to equal-length paths in /dev/shm
    for i in "${!arms[@]}"; do
        arm=${arms[i]}
        if [ -f "$PRIV/bins/$arm/p$pad/buster-cc" ]; then
            src="$PRIV/bins/$arm/p$pad/buster-cc"
        else
            src="$PARENT/bins/$arm/p$pad/buster-cc"
        fi
        exe=$(printf '%s/a%02d' "$w" "$i")
        cp --reflink=never "$src" "$exe"
    done
    # Interleaved reps over arms (rotated by rep)
    k=${#arms[@]}
    for ((rep=0; rep<reps; rep++)); do
        for ((pos=0; pos<k; pos++)); do
            i=$(((pos + rep) % k))
            arm=${arms[i]}
            exe=$(printf '%s/a%02d' "$w" "$i")
            # 1) ctest220
            printf '# BLOCK pad=%s rep=%s arm=%s job=ctest220\n' "$pad" "$rep" "$arm" >> "$OUT"
            env -i PATH=/usr/bin:/bin LC_ALL=C SOURCE_DATE_EPOCH=1700000000 \
                taskset -c 2 "$PARENT/tools/fault-child" --bin "$exe" \
                --list "$PARENT/small/list" --expect-list-sha256 "$list_sha" --expect-count 220 \
                --out "$w/tmp.o" --prefix "$pfx" --pad-ptrs "$pp" --pad-bytes "$pb" \
                --keep-last --verify --report-rusage >> "$OUT" 2> "$w/err" || { echo "FAIL ctest220 pad=$pad arm=$arm:" >&2; cat "$w/err" >&2; exit 1; }
            cat "$w/err" >> "$OUT"
            rm -f "$w/tmp.o"
            # 2) int32
            printf '# BLOCK pad=%s rep=%s arm=%s job=int32\n' "$pad" "$rep" "$arm" >> "$OUT"
            env -i PATH=/usr/bin:/bin LC_ALL=C SOURCE_DATE_EPOCH=1700000000 \
                taskset -c 2 "$PARENT/tools/fault-child" --bin "$exe" \
                --list "$w/int32.list" --expect-list-sha256 "$int32_sha" --expect-count 32 \
                --out "$w/tmp.o" --prefix "$pfx" --pad-ptrs "$pp" --pad-bytes "$pb" \
                --keep-last --verify --report-rusage >> "$OUT" 2> "$w/err" || { echo "FAIL int32 pad=$pad arm=$arm:" >&2; cat "$w/err" >&2; exit 1; }
            cat "$w/err" >> "$OUT"
            rm -f "$w/tmp.o"
        done
    done
done

ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg
date -u --iso-8601=ns
echo "DONE $OUT ($(wc -l < "$OUT") lines)"
