#!/usr/bin/env bash
# benchpress side: coldtop.sh "BINS" "CORPORA" RUNS: where cold runs of the shipped drivers lose dispatch slots, a run's mean in K: user cycles, instructions, mispredicts, L1I tag misses, instruction fills L2 served and missed, op-cache misses, slots without ops from the front end and lost to the back end, ops retired, L1D fills.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh
G1='cycles:u,instructions:u,branch-misses:u,cpu/event=0x18e,umask=0x18,name=icmiss/u,cpu/event=0x64,umask=0x06,name=icL2hit/u,cpu/event=0x64,umask=0x01,name=icL2miss/u'
G2='cycles:u,cpu/event=0x28f,umask=0x04,name=ocmiss/u,cpu/event=0x1a0,umask=0x01,name=slotFE/u,cpu/event=0x1a0,umask=0x1e,name=slotBE/u,cpu/event=0xc1,name=ops/u,cpu/event=0x44,umask=0xff,name=dfill/u'
for c in $2; do for b in $1; do
  args_for "$c" "$T/ct_$c.o"; bin="$D/bin-$b/buster-wf-cc"; l=""
  for ev in "$G1" "$G2"; do l="$l$(cd "$RUNDIR"; taskset -c 2 perf stat -x, -r "$3" -e "$ev" "$bin" "${ARGS[@]}" 2>&1 >/dev/null | awk -F, '$3!=""&&$1+0>0{sub(/:u$/,"",$3); printf "%s %.1f  ", $3, $1/1000}')| "; done
  printf '%-5s %-5s %s\n' "$c" "$b" "$l"
done; done; rm -f "$T"/ct_*
