#!/usr/bin/env bash
# One lock hold: IBS op samples in cycle mode of B2's kernels on the stock dump, by symbol and source line, to split
# K-LiveDCE's and K-Match's cycles by code site (a row loop, a per-item loop, the leaf-fold bookkeeping).
set -euo pipefail
. "$(dirname "$0")/common.sh"
cd "$W"
KMODE="${1:-match}"
ITERS="${2:-300}"
mkdir -p perf out
perf record -q -e ibs_op// -c 100003 -o "perf/$KMODE.data" -- taskset -c "$CPU" bin/b2 --dump dumps/m0.wfir --kernel "$KMODE" --iters "$ITERS" --quiet > /dev/null
perf report -i "perf/$KMODE.data" --stdio --no-children --sort sym -F overhead,sample,sym 2> /dev/null | grep -v '^$' > "out/sites_${KMODE}_sym.txt"
perf report -i "perf/$KMODE.data" --stdio --no-children --sort sym,srcline -F overhead,sample,sym,srcline 2> /dev/null | grep -v '^$' > "out/sites_${KMODE}_srcline.txt"
head -n 30 "out/sites_${KMODE}_sym.txt"
wc -l "out/sites_${KMODE}_srcline.txt"
