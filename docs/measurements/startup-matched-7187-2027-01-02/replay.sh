#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
export LC_ALL=C
r=$(realpath "$(dirname "$0")")
cd "$r"
find . -type f ! -path ./SHA256SUMS -printf '%P\n' | sort | cmp - <(cut -c67- SHA256SUMS)
sha256sum --quiet -c SHA256SUMS -c freeze.sha256
old=$(realpath ../startup-00162-7187-2027-01-01)
(cd "$old" && sha256sum --quiet -c SHA256SUMS)
(cd .. && sha256sum --quiet -c "$r/history.sha256")
grep -hE '  (t5s/p3168|t4s/p3696|t7s/p(3168|3696))/buster-cc$' \
    "$old"/build/{trial,frozen,candidate}.sha256 | sort -k2 | cmp - pins/images.sha256
{ grep 'tools/fault-child$' "$old/probes.sha256"; grep '/00162.c$' "$old/sources.sha256"; } | cmp - pins/inputs.sha256
awk -f schedule.awk "$old"/raw/00-s0-{3168,3696}.log | cmp - pins/schedule.tsv
test "$(wc -c < pins/list)" = 109
test "$(grep -c '55fffd:.*c5 c9 ef f6.*vpxor' build/crossing.txt)" = 2
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cp -R evidence/. "$tmp/"
read -r -a flags <<< "${CFLAGS:--O2}"
cc=${CC:-cc}
"$cc" -std=c17 -Wall -Wextra -Werror "${flags[@]}" reader.c -o "$tmp/reader"
"$cc" -std=c17 -Wall -Wextra -Werror "${flags[@]}" "$old/trace.c" -o "$tmp/history"
# Revalidate the original raw event sequences, including t6s, without launching an image.
(
    cd "$old"
    mapfile -t digests < <(for id in 00162 00129; do
        echo "/home/david/buster-fast-bench/7187-neon-00162-6b38047/wavefront-inputs/c-testsuite/tests/single-exec/$id.c" |
            sha256sum | cut -c1-64
    done)
    "$tmp/history" "${digests[@]}" | cmp - events.tsv
)
cd "$tmp"
mkdir tables
awk -f "$r/controls.awk" "$old"/{sites,events}.tsv "$old"/raw/00-s*.log >tables/controls.tsv
cmp tables/controls.tsv "$r/tables/controls.tsv"
echo 'Verified the archived skip fetch at both high pads, pad-0 tie and optimized strict wins.'
xz -T1 -d raw/*.script.xz
test "$(find raw -type f | wc -l)" = 448
test "$(wc -l < acquired.sha256)" = 465
sha256sum --quiet -c acquired.sha256
freeze=$(sha256sum "$r/freeze.sha256" | cut -c1-64)
schedule=$(sha256sum "$r/pins/schedule.tsv" | cut -c1-64)
copies=$(sha256sum copies.tsv | cut -c1-64)
{
    echo "$freeze  freeze.sha256"
    for cycle in {0..6}; do
        log=locks/$cycle.log
        grep -Fq 'codex-7187-6b38b170:' "$log"
        grep -Fq 'Ryzen 7 9700X' "$log"
        grep -Fxq 'cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53' "$log"
        grep -Fxq 'Linux 6.18.50-2-lts x86_64' "$log"
        grep -Fxq 'glibc 2.44' "$log"
        grep -Fxq 'perf version 7.2.9-1' "$log"
        grep -Fxq "$freeze  freeze.sha256" "$log"
        grep -Fxq "$schedule  pins/schedule.tsv" "$log"
        test "$(grep -Fxc "$copies  evidence/copies.tsv" "$log")" = 2
        test "$(grep -c '^launch ' "$log")" = 16
        awk '/^launch /{print $2}' "$log" | cmp - <(seq "$((cycle*16))" "$((cycle*16+15))")
        while read -r hash file; do grep -Fxq "$file: OK" "$log"; done < <(cat "$r"/pins/{images,inputs,runtime}.sha256)
        test "$(tail -1 "$log")" = "complete cycle=$cycle"
        echo "completed cycle $cycle"
    done
    echo "$(sha256sum acquired.sha256 | cut -c1-64)  evidence/acquired.sha256"
    echo COMPLETE
} | cmp - run.log
echo 'Verified seven locked cycles, 16 persistent inodes and the acquisition ledger.'
digest=$(sha256sum "$r/pins/list" | cut -c1-64)
awk -v digest="$digest" -f "$r/receipts.awk" "$r/pins/images.sha256" copies.tsv locks/*.log \
    "$r/pins/schedule.tsv" >tables/launches.tsv
./reader "$r/build/sections.tsv" <tables/launches.tsv
awk -f "$r/pairs.awk" tables/children.tsv > tables/pairs.tsv
awk -f "$r/audit.awk" "$old/sites.tsv" tables/{children,events,pairs}.tsv raw/*.script
awk 'NR>1 && $7=="stack" && $12!="0" {print $2,$3,$12,$14}' tables/events.tsv |
    sort | uniq -c | awk '{print $2,$3,$4,$5,$1}' |
    cmp - <(awk 'NR>1 {print $1,$2,$3,$4,$5}' "$r/build/stack.tsv")
diff -r "$r/tables" tables
awk 'NR==1 || $2=="all"' tables/summary.tsv
bash "$r/negative.sh" "$r" "$old" "$digest"
sha256sum --quiet -c acquired.sha256
echo 'Reproduced all tables from archived streams. Original stop retained.'
