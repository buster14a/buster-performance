#!/usr/bin/env bash
set -euo pipefail

W="$HOME/buster-fast-bench/pregrp-agy"
SRC="$W/src"
RAW="$W/raw"
S="/dev/shm/pregrp-5698-agy"
BIN="$S/bin"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"

rm -rf "$S"
mkdir -p "$BIN" "$S/out_orig" "$S/out_lex" "$S/out_bkt" "$S/copies" "$RAW/stat" "$RAW/unit" "$RAW/pair"

cleanup() {
    rm -rf "$S"
}
trap cleanup EXIT

{
    echo "=== PRE-RUN LOAD & PS ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 15
    echo "=== CPU 2 & SIBLING ==="
    cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || true
    cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || true
} > "$RAW/host_state.txt"

echo "=== 1. Building binaries into /dev/shm (0 disk writeback) ==="
"$CLANG" --version | head -n 2
mapfile -d '' -t zen5 < <(cd "$SRC" && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
read -r -a compile < <(sed -n 's/^buster-wf-cc compile //p' "$SRC/tools/wavefront/drivers.flags")
read -r -a link < <(sed -n 's/^buster-wf-cc link //p' "$SRC/tools/wavefront/drivers.flags")

"$CLANG" "${zen5[@]}" "${compile[@]}" -I"$SRC/src" -I"$SRC/tools/wavefront" "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-cc" "${link[@]}"
"$CLANG" "${zen5[@]}" "${compile[@]}" -DBUSTER_WF_ENABLE_TRACE=0 -I"$SRC/src" -I"$SRC/tools/wavefront" "$W/wf_census_5698.c" -o "$BIN/buster-wf-cc-unit" "${link[@]}"
"$CLANG" -O2 -Wall -Wextra -Werror "$SRC/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm
"$CLANG" "${zen5[@]}" -O3 -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -I"$SRC/src" "$W/pre_key_dump.c" -o "$BIN/pre_key_dump"
sha256sum "$BIN/buster-wf-cc" "$BIN/buster-wf-cc-unit" "$BIN/wf_bench" "$BIN/pre_key_dump" > "$RAW/binaries.sha256"
cat "$RAW/binaries.sha256"

echo "=== 2. Building exact musl1336 lists: orig, grp_lex, grp_bucket ==="
python3 - <<'PY' > "$RAW/musl_orig.list"
import os
corpus = "/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
root = os.path.join(corpus, "libc/musl/src")
parts = sorted(os.path.join(root, d) for d in os.listdir(root) if not d.startswith(".") and os.path.isdir(os.path.join(root, d)))
seen = set()
units = []
for p in (0, 1):
    for part in parts:
        d = os.path.join(part, "x86_64") if p == 0 else part
        if not os.path.isdir(d): continue
        for f in sorted(os.listdir(d)):
            if not f.endswith(".c"): continue
            fp = os.path.join(d, f)
            if os.path.isfile(fp) and f not in seen:
                seen.add(f)
                units.append(fp)
assert len(units) == 1336
for u in units: print(u)
PY

taskset -c 2 "$BIN/pre_key_dump" --dump "$RAW/musl_orig.list" > "$RAW/musl_pre_keys.tsv"

python3 - "$RAW/musl_pre_keys.tsv" "$RAW/musl_grp_lex.list" "$RAW/musl_grp_bucket.list" <<'PY'
import csv, os, sys
from collections import OrderedDict

rows = list(csv.DictReader(open(sys.argv[1]), delimiter="\t"))
assert len(rows) == 1336

# 1. grp_lex: already sorted by (canon, dir, orig_idx) from pre_key_dump!
with open(sys.argv[2], "w") as f:
    for r in rows:
        f.write(r["path"] + "\n")

# 2. grp_bucket: stable first-seen bucket grouping by exact (full_hash, canon, dir_len)
by_orig = sorted(rows, key=lambda r: int(r["orig_idx"]))
buckets = OrderedDict()
for r in by_orig:
    key = (r["full_hash"], r["canon"], r["dir_len"], os.path.dirname(r["path"]) if int(r["dir_len"]) > 0 else "")
    buckets.setdefault(key, []).append(r["path"])
with open(sys.argv[3], "w") as f:
    for grp in buckets.values():
        for p in grp:
            f.write(p + "\n")
print(f"unique exact preamble keys = {len(buckets)}, non-singleton groups = {sum(1 for g in buckets.values() if len(g) >= 2)}, units in groups>=2 = {sum(len(g) for g in buckets.values() if len(g) >= 2)}/1336, max_group = {max(len(g) for g in buckets.values())}")
PY

mapfile -t F_ORIG < "$RAW/musl_orig.list"
mapfile -t F_LEX  < "$RAW/musl_grp_lex.list"
mapfile -t F_BKT  < "$RAW/musl_grp_bucket.list"

MUSL_FLAGS=(
    -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    "-I$CORPUS/libc/musl/arch/x86_64"
    "-I$CORPUS/libc/musl/arch/generic"
    "-I$CORPUS/musl-generated/obj/src/internal"
    "-I$CORPUS/libc/musl/src/include"
    "-I$CORPUS/libc/musl/src/internal"
    "-I$CORPUS/musl-generated/obj/include"
    "-I$CORPUS/libc/musl/include"
    -c
)

echo "=== 3. Exact 1,336/1,336 .o SHA-256 parity & --preamble-stats ==="
(cd "$S/out_orig" && taskset -c 2 "$BIN/buster-wf-cc" --preamble-stats "${MUSL_FLAGS[@]}" "${F_ORIG[@]}" 2> "$RAW/pre_stats_orig.txt")
(cd "$S/out_lex"  && taskset -c 2 "$BIN/buster-wf-cc" --preamble-stats "${MUSL_FLAGS[@]}" "${F_LEX[@]}"  2> "$RAW/pre_stats_lex.txt")
(cd "$S/out_bkt"  && taskset -c 2 "$BIN/buster-wf-cc" --preamble-stats "${MUSL_FLAGS[@]}" "${F_BKT[@]}"  2> "$RAW/pre_stats_bkt.txt")

(cd "$S/out_orig" && ls -1 *.o | sort | xargs sha256sum) > "$S/sha_orig.txt"
(cd "$S/out_lex"  && ls -1 *.o | sort | xargs sha256sum) > "$S/sha_lex.txt"
(cd "$S/out_bkt"  && ls -1 *.o | sort | xargs sha256sum) > "$S/sha_bkt.txt"
diff -u "$S/sha_orig.txt" "$S/sha_lex.txt" > "$RAW/parity_lex.diff"
diff -u "$S/sha_orig.txt" "$S/sha_bkt.txt" > "$RAW/parity_bkt.diff"
{
    echo "orig_count=$(wc -l < "$S/sha_orig.txt")"
    echo "lex_diff_lines=$(wc -l < "$RAW/parity_lex.diff")"
    echo "bkt_diff_lines=$(wc -l < "$RAW/parity_bkt.diff")"
    sha256sum "$S/sha_orig.txt" "$S/sha_lex.txt" "$S/sha_bkt.txt"
} > "$RAW/parity_summary.txt"
cat "$RAW/parity_summary.txt"
echo "--- pre_stats_orig ---"; cat "$RAW/pre_stats_orig.txt"
echo "--- pre_stats_lex ---";  cat "$RAW/pre_stats_lex.txt"
echo "--- pre_stats_bkt ---";  cat "$RAW/pre_stats_bkt.txt"

echo "=== 4. Paired wall-time comparison via wf_bench --pair (ABBA, --copies 4) ==="
(cd "$S/out_orig" && "$BIN/wf_bench" --cpu 2 --reps 15 --repeat 2 --copies 4 --copy-dir "$S/copies" --raw "$RAW/pair/orig_vs_lex.raw" --pair -- \
    orig1 "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" "${F_ORIG[@]}" ::: \
    lex1  "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" "${F_LEX[@]}" ::: \
    lex2  "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" "${F_LEX[@]}" ::: \
    orig2 "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" "${F_ORIG[@]}") | tee "$RAW/pair/orig_vs_lex.txt"

(cd "$S/out_orig" && "$BIN/wf_bench" --cpu 2 --reps 11 --repeat 2 --copies 2 --copy-dir "$S/copies" --raw "$RAW/pair/orig_vs_bkt.raw" --pair -- \
    orig1 "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" "${F_ORIG[@]}" ::: \
    bkt1  "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" "${F_BKT[@]}" ::: \
    bkt2  "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" "${F_BKT[@]}" ::: \
    orig2 "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" "${F_ORIG[@]}") | tee "$RAW/pair/orig_vs_bkt.txt"

echo "=== 5. Non-multiplexed 4-PMC perf stat -j -r 5 on stock buster-wf-cc ==="
G1="cycles:u,instructions:u,L1-icache-load-misses:u,branch-misses:u"
G2="instructions:u,ic_tag_hit_miss.instruction_cache_miss:u,ic_cache_fill_l2:u,ic_cache_fill_sys:u"
G3="cycles:u,op_cache_hit_miss.op_cache_miss:u,r1000001a0:u,l2_cache_req_stat.ic_access_in_l2:u"
G4="cycles:k,minor-faults,l2_cache_req_stat.ic_fill_miss:u,L1-dcache-load-misses:u"

for gname in G1 G2 G3 G4; do
    ev="${!gname}"
    (cd "$S/out_orig" && taskset -c 2 perf stat -j -r 5 -e "$ev" -- "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" "${F_ORIG[@]}" 2> "$RAW/stat/orig_${gname}.json")
    (cd "$S/out_lex"  && taskset -c 2 perf stat -j -r 5 -e "$ev" -- "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" "${F_LEX[@]}"  2> "$RAW/stat/lex_${gname}.json")
    (cd "$S/out_bkt"  && taskset -c 2 perf stat -j -r 5 -e "$ev" -- "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" "${F_BKT[@]}"  2> "$RAW/stat/bkt_${gname}.json")
done

echo "=== 6. Measuring C pre-pass scan+sort overhead (in-memory & with I/O) ==="
taskset -c 2 "$BIN/pre_key_dump" --bench-scan 20 "$RAW/musl_orig.list" > "$RAW/prepass_wall.txt"
taskset -c 2 "$BIN/pre_key_dump" --bench-io-scan 5 "$RAW/musl_orig.list" >> "$RAW/prepass_wall.txt"
cat "$RAW/prepass_wall.txt"
taskset -c 2 perf stat -j -r 5 -e "cycles:u,cycles:k,instructions:u,minor-faults" -- "$BIN/pre_key_dump" --bench-scan 1 "$RAW/musl_orig.list" >/dev/null 2> "$RAW/stat/prepass_mem1.json"
taskset -c 2 perf stat -j -r 5 -e "cycles:u,cycles:k,instructions:u,minor-faults" -- "$BIN/pre_key_dump" --bench-scan 21 "$RAW/musl_orig.list" >/dev/null 2> "$RAW/stat/prepass_mem21.json"

echo "=== 7. TRACE=0 per-unit census on orig vs grp_lex (remaining L1I intercept check) ==="
for p in 1 2 3; do
    for r in 1 2 3; do
        (cd "$S/out_orig" && taskset -c 2 "$BIN/buster-wf-cc-unit" --census-pass "$p" --census-out "$RAW/unit/orig_p${p}_r${r}.tsv" "${MUSL_FLAGS[@]}" "${F_ORIG[@]}")
        (cd "$S/out_lex"  && taskset -c 2 "$BIN/buster-wf-cc-unit" --census-pass "$p" --census-out "$RAW/unit/lex_p${p}_r${r}.tsv"  "${MUSL_FLAGS[@]}" "${F_LEX[@]}")
    done
done

{
    echo "=== POST-RUN LOAD & PS ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 15
} >> "$RAW/host_state.txt"

echo "PREGRP_CEILING_OK"
