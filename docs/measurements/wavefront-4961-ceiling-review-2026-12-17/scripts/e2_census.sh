#!/usr/bin/env bash
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
W="$DIR/base/buster-wf"
OUT=/dev/shm/wf_e2_claude
rm -rf "$OUT"; mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
for c in "$@"; do
  args_for "$c"
  cd "$RUNDIR"
  echo "=== census $c ==="
  # drop "-c file -o out" tail differences: buster-wf takes the same -c form
  "$W" --census --census-json "$OUT/c.json" --no-write "${ARGS[@]}" > "$OUT/census.txt" 2>&1 || true
  python3 - "$OUT/c.json" <<'PY'
import json,sys
d=json.load(open(sys.argv[1]))
def walk(o,p=''):
    if isinstance(o,dict):
        for k,v in o.items(): walk(v,p+'/'+k)
    elif isinstance(o,(int,float)):
        if any(s in p for s in ('toks','skip','dir','fs_','body','inl','lazy','func','macro_stops','mac')) and not isinstance(o,bool):
            print(p,o)
walk(d)
PY
done
