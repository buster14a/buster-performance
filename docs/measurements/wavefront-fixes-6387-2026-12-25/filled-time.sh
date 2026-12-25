#!/bin/bash
# filled-time.sh DIR FILLED PLACEMENT...: times DIR/base, DIR/head and FILLED (the head with 1,328 bytes more behind its cold code), buster-wf-opt -O2,
# on musl's 1,336 units (buster#6387)
D=$1; F=$2; shift 2
C=$D/wavefront-inputs/corpus
O=$(mktemp -d /dev/shm/claude-6318.XXXXXX); mkdir $O/obj $O/copies; cd $O/obj || exit 1
python3 - $C > $O/units <<'PY'
import os,sys
r=sys.argv[1]+"/libc/musl/src"; seen=set()
for sub in ("/x86_64",""):
    for d in sorted(os.listdir(r)):
        p=r+"/"+d+sub
        if os.path.isdir(p):
            for f in sorted(os.listdir(p)):
                if f.endswith(".c") and f not in seen: seen.add(f); print(p+"/"+f)
PY
A=(-O2 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c $(cat $O/units))
for p in "$@"; do
  echo "=== $p"
  $D/wf_bench --cpu 2 --reps ${REPS:-11} --copies 4 --copy-dir $O/copies --pair -- main $D/base/$p/buster-wf-cc "${A[@]}" ::: head $D/head/$p/buster-wf-cc "${A[@]}" ::: filled $F/$p/buster-wf-cc "${A[@]}" ::: main-again $D/base/$p/buster-wf-cc "${A[@]}" > ~/buster-fast-bench/6249-equiv/perf/filled.$p.txt 2>&1; grep -v "wall_ns=" ~/buster-fast-bench/6249-equiv/perf/filled.$p.txt | cut -c1-600 | tail -30
done
cd /; rm -r $O
