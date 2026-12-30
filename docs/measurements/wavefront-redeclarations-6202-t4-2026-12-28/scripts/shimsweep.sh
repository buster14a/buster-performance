#!/bin/bash
# shimsweep.sh TREE DIR PAD: builds a buster-opt sweep of TREE's head over its merge base with main, both with 64 bytes in the front end's section at PAD
set -e; cd $1; B=$(git merge-base origin/main HEAD); W=$(mktemp -d /root/t4/shim.XXXX); rmdir $W; git worktree add -q --detach $W $B
patch() { python3 - "$W" "$1" <<'P'
import sys; f=sys.argv[1]+'/src/buster/compiler/engine.h'; s=open(f).read(); a='#else\n#define BUSTER_WF_HOT_HEAD_ALIGN 4096\n'; assert s.count(a)==1
open(f,'w').write(s.replace(a,'#if (BUSTER_WF_HOT_PAD_BYTES) == %s\n__asm__(".pushsection .text.wf_warm_fe,\\"ax\\",@progbits\\n.space 64, 0xcc\\n.popsection\\n"); // moves this pad off the page offset of another\n#endif\n'%sys.argv[2]+a))
P
}
H=$(git rev-parse HEAD); cd $W; patch $3; git add -A; T=$(git write-tree); PB=$(git commit-tree $T -p $B -m "shim: base $B"); git checkout -q -f --detach $H; patch $3; git add -A; T=$(git write-tree); PH=$(git commit-tree $T -p $PB -p $H -m "shim: head $H"); git checkout -q -f --detach $PH; cd $1; git worktree remove --force $W
rm -rf $2; BUSTER_SWEEP_BASE=$PB BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_CORPORA=sqlite3,shell build/wf_bench --sweep build $2 /root/wf-inputs $PH > /tmp/li/swo.txt 2>&1 || true; grep '^base is\|^head is\|COLLISION\|sweep: built\|MISMATCH' /tmp/li/swo.txt | cut -c1-260
