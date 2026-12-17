#!/usr/bin/env bash
# Cold buster-wf-cc profile, user+kernel, by symbol. CPU 2. Usage: e4_kprof.sh CORPUS RUNS [KLINES] [ULINES]
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CC="${WFCC:-$DIR/base/buster-wf-cc-p0}"
OUT=/dev/shm/wf_e4k_claude
rm -rf "$OUT"; mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
c="$1"; runs="${2:-20}"
args_for "$c"
cd "$RUNDIR"
"$CC" "${ARGS[@]}"
# A tiny C-free launcher: the compiler is started by perf itself, once a run, so no shell sits in the samples.
for ((i=0;i<runs;i++)); do
  taskset -c 2 perf record -q -e cycles -c 50021 -o "$OUT/p$i.data" -- "$CC" "${ARGS[@]}" >/dev/null 2>&1
done
perf report $(for ((i=0;i<1;i++)); do echo -i "$OUT/p$i.data"; done) --stdio --no-children --sort dso,symbol > "$OUT/r0.txt" 2>/dev/null || true
# Merge all runs' samples by symbol.
for ((i=0;i<runs;i++)); do
  perf report -i "$OUT/p$i.data" --stdio --no-children --sort dso,symbol -F period,dso,symbol 2>/dev/null > "$OUT/r$i.txt" || true
done
python3 - "$OUT" "$runs" "${3:-50}" "${4:-70}" <<'PY'
import sys,re,collections
out,runs,kl,ul=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4])
per=collections.Counter()
for i in range(runs):
    for line in open(f"{out}/r{i}.txt"):
        m=re.match(r'\s*(\d+)\s+(\S+)\s+\[(.)\]\s+(\S+)',line)
        if m: per[(m.group(2),m.group(3),m.group(4))]+=int(m.group(1))
tot=sum(per.values())
k=sum(v for (d,t,s),v in per.items() if t=='k'); u=tot-k
print(f"total period {tot/runs/1e6:.2f} M cycles a run; kernel {k/runs/1e6:.2f} M ({100*k/tot:.1f}%), user {u/runs/1e6:.2f} M")
print("=== kernel symbols (M cycles a run, % of total) ===")
n=0
for (d,t,s),v in per.most_common():
    if t=='k':
        print(f"{v/runs/1e6:8.3f} {100*v/tot:6.2f}%  {s}"); n+=1
        if n>=kl: break
print("=== user symbols ===")
n=0
for (d,t,s),v in per.most_common():
    if t!='k':
        print(f"{v/runs/1e6:8.3f} {100*v/tot:6.2f}%  {s}"); n+=1
        if n>=ul: break
PY
