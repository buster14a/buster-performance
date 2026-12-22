#!/bin/bash
# mem3.sh INPUT: the daemon's own count of a cached link's bytes, KB, by options
cd /home/user/buster/build/5900; M=/tmp/claude-0/s/830749957746/scratchpad/measure; for o in "" "--dedup-unwind" "--merge-strings" "--merge-strings --dedup-unwind"; do
S=$(mktemp -u /dev/shm/m5900.XXXX); rm -f $M; ./ld-inst --daemon --socket $S 2>/dev/null & p=$!; while [ ! -S $S ]; do sleep .01; done
BUSTER_LD_SOCKET=$S ./ld-inst $o $(cat ../5898/line-$1) -o $S.out 2>/dev/null; ./ld-inst --stop --socket $S; wait $p; rm -f $S.out; echo "$1 ${o:-default}: $(cat $M)"; done
