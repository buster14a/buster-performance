#!/bin/bash
# buster#4991: RAD through the client and server in the bench's own order (small function three times and back, then
# the largest function), every line the driver and the server print.
R=~/buster-fast-bench/4991-claude; BIN=$R/bin-trace; W=/dev/shm/graft-4991
G=$BIN/buster-wf-graft-client
export SOURCE_DATE_EPOCH=1765584000 BUSTER_GRAFT_SERVER_TRACE=/dev/shm/graft-4991/server.trace BUSTER_GRAFT_SERVER_IDLE_MS=3000
RR=$W/rad/raddebugger-tape-5b0d5f6; S=$RR/raddebugger/src
D=$W/radtrace; rm -rf $D; mkdir -p $D/cache; cd $D
F1=$S/base/base_strings.c; F2=$S/raddbg/raddbg_core.c
cp $F1 $D/f1.pristine; cp $F2 $D/f2.pristine
FL="-w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I$S -I$RR/raddebugger/local -I$RR/headers/gui/freetype2 -I$RR/headers/gui/libpng16 -isystem $RR/headers/gui -isystem $RR/headers/clang -isystem $RR/headers/system"
run() { local t0=$(date +%s%N); taskset -c 2 $G --graft-dir $D/cache --graft-stats "$@" $FL -c $S/raddbg/raddbg_main.c -o $D/unit.o > $D/err.txt 2>&1; local t1=$(date +%s%N); cut -c1-330 $D/err.txt | sed "s/^/   /"; echo "   wall $(( (t1 - t0) / 1000 )) us"; local t2=$(date +%s%N); taskset -c 2 $G --graft-dir $D/cache --graft-sync; echo "   sync $(( ($(date +%s%N) - t2) / 1000 )) us"; }
cat > edit.py <<'PY'
import sys
p, n, pristine, anchor = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4].encode()
s = open(pristine, 'rb').read()
at = s.index(anchor) + len(anchor)
open(p, 'wb').write(s[:at] + b" { volatile int graft_bench_v = %s; (void)graft_bench_v; }" % n.encode() + s[at:])
PY
echo first; run; echo null; run; run --graft-trust-stat; run --graft-trust-stat
A1="  B32 result = 0;"; A2="  rd_state->frame_depth += 1;"
python3 edit.py $F1 1 $D/f1.pristine "$A1"; sleep 0.03; echo "small 1"; run
python3 edit.py $F1 2 $D/f1.pristine "$A1"; sleep 0.03; echo "small 2"; run
python3 edit.py $F1 3 $D/f1.pristine "$A1"; sleep 0.03; echo "small 3 (stat)"; run --graft-trust-stat
cp $D/f1.pristine $F1; sleep 0.03; echo "small restored"; run
python3 edit.py $F2 4 $D/f2.pristine "$A2"; sleep 0.03; echo "largest 1"; run
python3 edit.py $F2 5 $D/f2.pristine "$A2"; sleep 0.03; echo "largest 2"; run
python3 edit.py $F2 6 $D/f2.pristine "$A2"; sleep 0.03; echo "largest 3 (stat)"; run --graft-trust-stat
cp $D/f2.pristine $F2
pkill -f "buster-wf-graft --graft-serve /dev/shm/graft-4991" 2>/dev/null
