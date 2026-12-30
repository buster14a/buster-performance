#!/bin/bash
# shimsweep.sh TREE DIR PAD BASE HEAD CORPORA: a buster-opt sweep of HEAD over BASE, both with the same 64 bytes in the front end's warm section at PAD, where
# BASE has a function on the page offset of another pad (after shimsweep.sh of the record wavefront-redeclarations-6202-t4-2026-12-28)
set -e; S=/tmp/claude-0/s/459211951832/scratchpad; cd $1; B=$4; H=$5; W=$S/wt-shim; git worktree add -q --detach $W $B
patch() { python3 -I - "$W" "$1" <<'P'
import sys; f=sys.argv[1]+'/src/buster/compiler/engine.h'; s=open(f).read(); a='#else\n#define BUSTER_WF_HOT_HEAD_ALIGN 4096\n'; assert s.count(a)==1
open(f,'w').write(s.replace(a,'#if (BUSTER_WF_HOT_PAD_BYTES) == %s\n__asm__(".pushsection .text.wf_warm_fe,\\"ax\\",@progbits\\n.space 64, 0xcc\\n.popsection\\n"); // moves this pad off the page offset of another\n#endif\n'%sys.argv[2]+a))
P
}
cd $W; patch $3; git add -A; T=$(git write-tree); PB=$(git commit-tree $T -p $B -m "shim: base $B"); git checkout -q -f --detach $H; patch $3; git add -A; T=$(git write-tree); PH=$(git commit-tree $T -p $PB -p $H -m "shim: head $H"); git checkout -q -f --detach $PH; cd $1; git worktree remove $W
BUSTER_SWEEP_BASE=$PB BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_CORPORA=$6 /home/user/buster/build/wf_bench --sweep build $2 /tmp/wf-inputs $PH > $S/t/shim.txt 2>&1 || true; grep '^base is\|^head is\|COLLISION\|sweep: built\|MISMATCH' $S/t/shim.txt | cut -c1-260
