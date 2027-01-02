#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# All inputs are copies under the replay's temporary directory.
set -euo pipefail
r=$1
prior=$2
digest=$3
mkdir broken
cp -R raw dirs locks copies.tsv tables broken/
cd broken
cp "$r/pins/schedule.tsv" schedule.tsv
read_receipts() {
    awk -v digest="$digest" -f "$r/receipts.awk" "$r/pins/images.sha256" copies.tsv locks/*.log schedule.tsv
}
read_events() {
    ../reader "$r/build/sections.tsv" < ../tables/launches.tsv
}
cross_check() {
    awk -f "$r/audit.awk" "$prior/sites.tsv" tables/{children,events,pairs}.tsv raw/*.script
}
read_and_check() {
    read_events && cross_check
}
count=0
# Prove the damaged input changed and the expected validator rejected it for
# the expected reason. A missing file or reader crash is not a successful test.
reject() {
    local file=$1 pattern=$2 check=$3 reason=$4 rc=0
    cp "$file" clean
    sed -E "$pattern" clean > "$file"
    cmp -s clean "$file" || rc=$?
    test "$rc" = 1
    rc=0
    "$check" >output 2>error || rc=$?
    if [[ $rc != 2 ]] || ! grep -Fq "$reason" error; then
        echo "Expected $reason, got exit $rc for $file" >&2
        cat error >&2
        exit 1
    fi
    mv clean "$file"
    count=$((count+1))
}
reject raw/000.out 's/^1\t80\t0/1\t80\t1/' read_receipts 'child output'
reject raw/000.err 's/self_majflt=0/self_majflt=1/' read_receipts 'major or total'
reject raw/000.err 's/stack_bytes=332/stack_bytes=333/' read_receipts 'launcher identity'
reject copies.tsv '3s/151922733/151922732/' read_receipts 'inode reuse'
reject schedule.tsv '2s/\tt7s\t/\tt5s\t/' read_receipts 'slot'
reject locks/6.log 's/^launch 111 /launch 110 /' read_receipts 'execution order'
reject raw/000.stats '1a LOST events: 1' read_receipts 'lost events'
reject raw/000.script '$a PERF_RECORD_LOST 1' read_events 'truncated or lost event'
reject raw/000.script '/PERF_RECORD_MMAP2.*a05c00$/s/151922736/151922738/' read_events 'image mapping'
reject raw/000.script '/PERF_RECORD_COMM exec: a05c00/s/a05c00:/a01c00:/' read_events 'exec record'
reject raw/000.script '/^a05c00 .* K /s/ 0 _copy/ 1 _copy/' read_events 'IP redaction'
reject raw/000.script '/PERF_RECORD_MMAP2.*\[stack\]$/d' read_events 'incomplete mappings'
reject raw/000.script '/PERF_RECORD_EXIT\(2368237/d' read_events 'incomplete task'
# Change one BSS first-touch address but preserve its section, page and count.
reject raw/000.script '/a05c00.*c00010/s/c00010/c00014/' read_and_check 'archived ordered address/IP'
read_events
reject raw/000.script '/a05c00.*c00010/s/c00010/c00014/' cross_check 'event identity'
reject tables/pairs.tsv '2s/\t1\t0$/\t0\t0/' cross_check 'pair split'
cmp ../raw/000.script raw/000.script
echo "Rejected $count independently altered inputs behind the inventory check."
