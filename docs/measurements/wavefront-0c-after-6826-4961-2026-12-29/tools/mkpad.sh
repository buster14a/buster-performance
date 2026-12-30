#!/bin/bash
# mkpad.sh BASE HEAD PAD: two local-only commits for a sweep of buster-opt whose base has two placements at one page offset: both sides with 64 bytes in .text.wf_warm_fe at PAD. Prints them
cd /home/user/buster; for a in base head; do r=$1; [ $a = head ] && r=$2; T=/dev/shm/uq/idx.$a; rm -f $T; GIT_INDEX_FILE=$T git read-tree $r; git show $r:src/buster/compiler/engine.h > /dev/shm/uq/eng.$a.h; python3 - /dev/shm/uq/eng.$a.h $3 <<'P'
import sys
F=sys.argv[1]; s=open(F).read(); a='    BUSTER_WF_HOT_PAD_SPACE\n    ".popsection\\n"\n);\n'; assert s.count(a)==1
s=s.replace(a,a+'#if (BUSTER_WF_HOT_PAD_BYTES) == %s\n__asm__(".pushsection .text.wf_warm_fe,\\"ax\\",@progbits\\n.space 64, 0xcc\\n.popsection\\n"); // moves this pad off pad 0\'s page offset\n#endif\n'%sys.argv[2]); open(F,'w').write(s)
P
B=$(git hash-object -w /dev/shm/uq/eng.$a.h); GIT_INDEX_FILE=$T git update-index --cacheinfo 100644,$B,src/buster/compiler/engine.h; eval "tree_$a=$(GIT_INDEX_FILE=$T git write-tree)"; done
PB=$(echo "Sweep only: 64 bytes at pad $3 (not for merging)" | git commit-tree $tree_base -p $1); PH=$(echo "Sweep only: the head with the same 64 bytes (not for merging)" | git commit-tree $tree_head -p $PB -p $2); echo "$PB $PH"
