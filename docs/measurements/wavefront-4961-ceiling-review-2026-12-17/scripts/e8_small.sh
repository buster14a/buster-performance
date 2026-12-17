#!/usr/bin/env bash
# E8: where a small unit's fresh process spends kernel time (hello.c with <stdio.h>), with and without --hdr-cache.
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CC="$DIR/base/buster-wf-cc-p0"
OUT=/dev/shm/wf_e8_claude
rm -rf "$OUT"; mkdir -p "$OUT/hc"
trap 'rm -rf "$OUT"' EXIT
printf '#include <stdio.h>\nint main(void){printf("hi\\n");return 0;}\n' > "$OUT/hello.c"
printf 'int x;\n' > "$OUT/x.c"
cd "$OUT"
"$CC" -c hello.c -o a.o; "$CC" --hdr-cache "$OUT/hc" -c hello.c -o b.o; "$CC" --hdr-cache "$OUT/hc" -c hello.c -o b.o
for v in plain hc; do
  if [ $v = plain ]; then A=(-c hello.c -o a.o); else A=(--hdr-cache "$OUT/hc" -c hello.c -o b.o); fi
  echo "=== $v: syscall counts ==="
  strace -c "$CC" "${A[@]}" 2>&1 | awk 'NR>2 && $4+0>0 {printf "%s:%s ", $NF, $4}'; echo
  echo "=== $v: kernel symbols, 300 runs ==="
  for ((i=0;i<300;i++)); do taskset -c 2 perf record -q -e cycles:k -c 20011 -o "$OUT/p$i.data" -- "$CC" "${A[@]}" >/dev/null 2>>"$OUT/err.txt" || true; done; tail -2 "$OUT/err.txt" 2>/dev/null || true
  for ((i=0;i<300;i++)); do perf report -i "$OUT/p$i.data" --stdio --no-children --sort symbol -F period,symbol 2>/dev/null > "$OUT/r$i.txt" || true; done
  python3 - "$OUT" 300 <<'PY'
import sys,re,collections
out,runs=sys.argv[1],int(sys.argv[2])
per=collections.Counter()
for i in range(runs):
    try:
        for line in open(f"{out}/r{i}.txt"):
            m=re.match(r'\s*(\d+)\s+\[(.)\]\s+(\S+)',line)
            if m: per[m.group(3)]+=int(m.group(1))
    except FileNotFoundError: pass
tot=sum(per.values())
print(f"kernel period {tot/runs/1e6:.3f} M cycles a run")
for s,v in per.most_common(28): print(f"  {v/runs/1e3:8.1f} K {100*v/tot:5.1f}%  {s}")
PY
  rm -f "$OUT"/p*.data "$OUT"/r*.txt
done
echo "=== int x; ==="
taskset -c 2 perf stat -r 50 -x, -e cycles:u -e cycles:k -- "$CC" -c x.c -o x.o 2>&1 >/dev/null | awk -F, '{printf "%s=%.3fM ", $3, $1/1e6}'; echo
