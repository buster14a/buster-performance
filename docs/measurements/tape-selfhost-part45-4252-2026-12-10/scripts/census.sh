#!/bin/bash
# census.sh COMPILER OUT [extra flags...]: each unit of ./build.sh print-sources (from the current tree) compiled one at a
# time by COMPILER with the bootstrap's flags (tools/ci/selfhost.c's: build.sh's Release export less -O3, -Wall and
# -Werror), --lanes 1, -c; SOURCE_DATE_EPOCH unset unless the caller sets CENSUS_EPOCH. Extra flags (e.g. -w) follow.
# Writes OUT/status.tsv (source, exit, 1 when the tape path wrote the object) and OUT/bails.txt (each first reason).
# Runs JOBS units at once (default 4).
set -u
L=/home/user/buster/build/selfhost-4252
compiler=$(realpath "$1"); out=$2; shift 2
mkdir -p "$out"; : > "$out/bails.txt"; : > "$out/status.tsv"
mapfile -d '' -t flags < <(tr '\0' '\n' < $L/flags.argv | grep -v -x -e -O3 -e -Wall -e -Werror | tr '\n' '\0')
flags+=("$@")
./build.sh print-sources > "$out/sources.argv" || exit 1
mapfile -d "" -t sources < "$out/sources.argv"
export LC_ALL=C TZ=UTC
if [ -n "${CENSUS_EPOCH:-}" ]; then export SOURCE_DATE_EPOCH=$CENSUS_EPOCH; else unset SOURCE_DATE_EPOCH; fi
one() {
    local i=$1 s=$2
    local o="$out/unit-$(printf %04d $i).o"; rm -f "$o"
    BUSTER_TEST_TAPE_BAILS="$out/bails-$i.txt" timeout 900 "$compiler" --lanes 1 "${flags[@]}" -c -o "$o" "$s" > "$out/unit-$i.log" 2>&1
    local st=$?
    local producer=$(readelf -p .comment "$o" 2>/dev/null | grep -c "buster tape")
    printf '%s\t%s\t%s\n' "$s" "$st" "$producer" > "$out/status-$i.tsv"
}
i=0
for s in "${sources[@]}"; do
    one $i "$s" &
    i=$((i+1))
    while [ "$(jobs -r | wc -l)" -ge "${JOBS:-4}" ]; do wait -n; done
done
wait
for ((j=0; j<i; j++)); do cat "$out/status-$j.tsv" >> "$out/status.tsv"; [ -f "$out/bails-$j.txt" ] && cat "$out/bails-$j.txt" >> "$out/bails.txt"; rm -f "$out/status-$j.tsv" "$out/bails-$j.txt"; done
echo "tape wrote $(awk -F'\t' '$3>0' "$out/status.tsv" | wc -l) of $i; nonzero exits $(awk -F'\t' '$2!=0' "$out/status.tsv" | wc -l)"
