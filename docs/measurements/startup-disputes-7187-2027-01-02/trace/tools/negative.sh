#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Neon trace checks adapted to disposable copies of the measured streams.
set -euo pipefail
export LC_ALL=C
EV=$PWD
tmp=$(realpath "$1")
mkdir "$tmp/clean"
cp -a lists lists.sha256 blocks-meta.txt "$tmp/clean/"
cp -a "$tmp"/{records,tables} "$tmp/clean/"
mkdir "$tmp/clean/elf"
cp elf/*.sections.tsv "$tmp/clean/elf/"
run_xcheck() {
    local d=$1
    awk -f "$EV/tools/crosscheck.awk" \
        "$EV/pins/target-images.sha256" \
        "$EV/pins/schedule-28.tsv" \
        "$d/lists.sha256" \
        "$d/lists/f0-0" "$d/lists/f0-1056" \
        "$d/blocks-meta.txt" \
        "$d/elf/"*.sections.tsv \
        "$d/records/runs.tsv" \
        "$d/records/children-p0.tsv" "$d/records/children-p1056.tsv" \
        "$d/records/target-mmaps-p0.tsv" "$d/records/target-mmaps-p1056.tsv" \
        "$d/records/preexec-p0.tsv" "$d/records/preexec-p1056.tsv" \
        "$d/records/target-events-p0-w03.tsv" "$d/records/target-events-p0-w46.tsv" \
        "$d/records/target-events-p1056-w03.tsv" "$d/records/target-events-p1056-w46.tsv"
}
check_mutation() {
    local original=$1 changed=$2 rc=0
    cmp -s "$original" "$changed" || rc=$?
    if [[ "$rc" != 1 ]]; then
        echo "Expected a changed input, cmp returned $rc for $changed" >&2
        exit 1
    fi
}

expect_fail2() {
    local name=$1
    shift
    local rc=0
    "$@" >/dev/null 2>&1 || rc=$?
    if [[ "$rc" != 2 ]]; then
        echo "ERROR: corruption test '$name' exited $rc (expected 2)" >&2
        exit 1
    fi
}

# C1: nonzero perf_lost
cp -a "$tmp/clean" "$tmp/c1"
awk -F'\t' 'BEGIN{OFS="\t"} NR==2{$23=1} {print}' "$tmp/c1/records/runs.tsv" > "$tmp/c1/records/runs.tsv.new"
mv "$tmp/c1/records/runs.tsv.new" "$tmp/c1/records/runs.tsv"
check_mutation "$tmp/clean/records/runs.tsv" "$tmp/c1/records/runs.tsv"
expect_fail2 "c1_analyze_perf_lost" "$tmp/analyze_disputes" "$tmp/c1/records" "$tmp/c1/lists" "$tmp/c1/elf" "$EV/pins" "$tmp/c1/tables"
expect_fail2 "c1_xcheck_perf_lost" run_xcheck "$tmp/c1"

# C2: wait4 arithmetic mismatch
cp -a "$tmp/clean" "$tmp/c2"
awk -F'\t' 'BEGIN{OFS="\t"} NR==2{$13=$13+1} {print}' "$tmp/c2/records/children-p0.tsv" > "$tmp/c2/records/children-p0.tsv.new"
mv "$tmp/c2/records/children-p0.tsv.new" "$tmp/c2/records/children-p0.tsv"
check_mutation "$tmp/clean/records/children-p0.tsv" "$tmp/c2/records/children-p0.tsv"
expect_fail2 "c2_analyze_wait4" "$tmp/analyze_disputes" "$tmp/c2/records" "$tmp/c2/lists" "$tmp/c2/elf" "$EV/pins" "$tmp/c2/tables"
expect_fail2 "c2_xcheck_wait4" run_xcheck "$tmp/c2"

# C3: unredacted kernel IP
cp -a "$tmp/clean" "$tmp/c3"
awk -F'\t' 'BEGIN{OFS="\t"} $9=="K" && !done{$18="ffffffff81001234"; done=1} {print}' "$tmp/c3/records/target-events-p0-w03.tsv" > "$tmp/c3/records/target-events-p0-w03.tsv.new"
mv "$tmp/c3/records/target-events-p0-w03.tsv.new" "$tmp/c3/records/target-events-p0-w03.tsv"
check_mutation "$tmp/clean/records/target-events-p0-w03.tsv" "$tmp/c3/records/target-events-p0-w03.tsv"
expect_fail2 "c3_xcheck_unredacted_kip" run_xcheck "$tmp/c3"

# C4: changed inode across cycles (must be persistent across all 7 visits!)
cp -a "$tmp/clean" "$tmp/c4"
awk -F'\t' 'BEGIN{OFS="\t"} NR==10{$13=$13+999} {print}' "$tmp/c4/records/runs.tsv" > "$tmp/c4/records/runs.tsv.new"
mv "$tmp/c4/records/runs.tsv.new" "$tmp/c4/records/runs.tsv"
check_mutation "$tmp/clean/records/runs.tsv" "$tmp/c4/records/runs.tsv"
expect_fail2 "c4_analyze_changed_ino" "$tmp/analyze_disputes" "$tmp/c4/records" "$tmp/c4/lists" "$tmp/c4/elf" "$EV/pins" "$tmp/c4/tables"
expect_fail2 "c4_xcheck_changed_ino" run_xcheck "$tmp/c4"

# C5: swapped relative order PS<->SP
cp -a "$tmp/clean" "$tmp/c5"
awk -F'\t' 'BEGIN{OFS="\t"} NR==2{$8="PS"} {print}' "$tmp/c5/records/runs.tsv" > "$tmp/c5/records/runs.tsv.new"
mv "$tmp/c5/records/runs.tsv.new" "$tmp/c5/records/runs.tsv"
check_mutation "$tmp/clean/records/runs.tsv" "$tmp/c5/records/runs.tsv"
expect_fail2 "c5_xcheck_rel_order" run_xcheck "$tmp/c5"

# C6: fixed address outside ELF section bounds
cp -a "$tmp/clean" "$tmp/c6"
awk -F'\t' 'BEGIN{OFS="\t"} $11=="fixed_ro" && $12==".cc_ro" && !done{$13="480000"; $14="480000"; $15="480000"; done=1} {print}' "$tmp/c6/records/target-events-p0-w03.tsv" > "$tmp/c6/records/target-events-p0-w03.tsv.new"
mv "$tmp/c6/records/target-events-p0-w03.tsv.new" "$tmp/c6/records/target-events-p0-w03.tsv"
check_mutation "$tmp/clean/records/target-events-p0-w03.tsv" "$tmp/c6/records/target-events-p0-w03.tsv"
expect_fail2 "c6_xcheck_sec_bounds" run_xcheck "$tmp/c6"

# C7: wrong list line length (107 bytes)
cp -a "$tmp/clean" "$tmp/c7"
sed -i '1s/^.//' "$tmp/c7/lists/f0-0"
check_mutation "$tmp/clean/lists/f0-0" "$tmp/c7/lists/f0-0"
expect_fail2 "c7_analyze_list_len" "$tmp/analyze_disputes" "$tmp/c7/records" "$tmp/c7/lists" "$tmp/c7/elf" "$EV/pins" "$tmp/c7/tables"
expect_fail2 "c7_xcheck_list_len" run_xcheck "$tmp/c7"

# C8: PERF_RECORD_LOST in raw script
cp -a "$tmp/clean" "$tmp/c8"
cp -a "$tmp/streams" "$tmp/c8/blocks"
echo "fault-child 1/1 1000.0: PERF_RECORD_LOST 1" >> "$tmp/c8/blocks/cyc0/p0_r00_t6s_0.script"
check_mutation "$tmp/streams/cyc0/p0_r00_t6s_0.script" "$tmp/c8/blocks/cyc0/p0_r00_t6s_0.script"
expect_fail2 "c8_extract_lost" "$tmp/extract_trace" "$tmp/c8/blocks" "$tmp/c8/lists" "$tmp/c8/elf" "$EV/pins" "$tmp/c8/records"
xz -dc streams/cyc0/p0_r00_t6s_0.script.xz | cmp - "$tmp/streams/cyc0/p0_r00_t6s_0.script"

# C9: modal canonical selection + divergence logging when 1 of 28 launches differs
cp -a "$tmp/clean" "$tmp/c9"
awk -F'\t' 'BEGIN{OFS="\t"} $2==0 && $3==5 && $4=="t6s" && $11=="fixed_ro" && $12==".cc_ro" {$13="41a000"; $14="41a000"} {print}' \
    "$tmp/c9/records/target-events-p0-w03.tsv" > "$tmp/c9/records/target-events-p0-w03.tsv.new"
mv "$tmp/c9/records/target-events-p0-w03.tsv.new" "$tmp/c9/records/target-events-p0-w03.tsv"
check_mutation "$tmp/clean/records/target-events-p0-w03.tsv" "$tmp/c9/records/target-events-p0-w03.tsv"
"$tmp/analyze_disputes" "$tmp/c9/records" "$tmp/c9/lists" "$tmp/c9/elf" "$EV/pins" "$tmp/c9/tables" >/dev/null
awk -F'\t' '$1==0 && $3=="t6s" && $4=="all_28" { if ($7!=27 || $8!=27) exit 1; ok=1 } END { exit !ok }' "$tmp/c9/tables/fixed-consistency.tsv"
test "$(wc -l < "$tmp/c9/tables/fixed-divergences.tsv")" = 2

# C10: duplicate inode across slots in blocks-meta.txt
cp -a "$tmp/clean" "$tmp/c10"
sed -i 's/ino=151919573/ino=151919572/g' "$tmp/c10/blocks-meta.txt"
check_mutation "$tmp/clean/blocks-meta.txt" "$tmp/c10/blocks-meta.txt"
expect_fail2 "c10_xcheck_dup_ino" run_xcheck "$tmp/c10"

echo "Checked 10 trace mutations, including a one-round divergence."
