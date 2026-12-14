#!/bin/bash
# buster#4991: graft's gates on the 9700X with the znver5 builds, through the client and its server (every graft build
# is buster-wf-graft-client; the reference is the production driver). Run under exclusive.sh. Prints one line per gate.
R=~/buster-fast-bench/4991-claude; BIN=$R/bin; W=/dev/shm/graft-4991; T=${2:-src-7464a409}
G=$BIN/buster-wf-graft-client; D=$BIN/buster-wf-graft; C=$BIN/buster-wf-cc; GATE=$BIN/wf_graft_gates
export BUSTER_GRAFT_SERVER_IDLE_MS=3000
SEED=${1:-101}
export SOURCE_DATE_EPOCH=1765584000
RADB=$W/rad/raddebugger-tape-5b0d5f6/raddebugger/build
RF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
LF="-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"
MF=$(cat $W/musl/flags.txt)
t() { echo "== $1"; }
t "run-dir"; $GATE --run-dir $R/$T/tests/graft --graft $G --work $W/g_run 2>&1 | tail -2
t "edits include_next_macro.c"; (rm -rf $W/g_inm && mkdir -p $W/g_inm/src && cp $R/$T/tests/graft/edits/include_next_macro.c $W/g_inm/src/ && cd $W/g_inm/src && $GATE --graft $G --ref $C --work $W/g_inm/w --mutate include_next_macro.c --trials 100 --seed $SEED --reset-every 25 --keep-going -- -c -w include_next_macro.c 2>&1 | grep "gates:\|MISMATCH\|FAIL")
t "edits command_line_macro.c, two forms of the command in turn"; (rm -rf $W/g_clm && mkdir -p $W/g_clm/src && cp $R/$T/tests/graft/edits/command_line_macro.c $W/g_clm/src/ && cd $W/g_clm/src && $GATE --graft $G --ref $C --work $W/g_clm/w --mutate command_line_macro.c --alternate-stat --trials 200 --seed $SEED --reset-every 100 --keep-going -- -c -w -DGRAFT_SCALE=3 -DGRAFT_WIDE '-DGRAFT_NAME="graft"' command_line_macro.c 2>&1 | grep "gates:\|MISMATCH\|FAIL")
t "batch include_next"; (rm -rf $W/g_in && mkdir -p $W/g_in && cp -r $R/$T/tests/graft/include_next $W/g_in/ && D=$W/g_in/include_next && cd $D && printf "$D/area.c\n$D/edge.c\n" > inputs.txt && printf "$D/far/shape.h\n" > headers.txt && $GATE --batch-inputs inputs.txt --batch-headers headers.txt --graft $G --ref $C --work $W/g_in/w --trials 80 --seed $SEED --reset-every 20 --keep-going -- -w -I$D/near -I$D/far 2>&1 | grep "gates:\|MISMATCH\|FAIL")
t "renumber sqlite3.c"; (cd $W/sq && $GATE --renumber --graft $G --work $W/g_rn -- -c -w sqlite3.c 2>&1 | tail -2)
t "renumber raddbg_main.c"; (cd $RADB && $GATE --renumber --graft $G --work $W/g_rn -- "${RF[@]}" ../src/raddbg/raddbg_main.c 2>&1 | tail -2)
t "renumber lvm.c"; (cd $W/lua && $GATE --renumber --graft $G --work $W/g_rn -- $LF -c src/lvm.c 2>&1 | tail -2)
t "edits sqlite3.c"; (cd $W/sq && rm -rf $W/g_s && $GATE --graft $G --ref $C --work $W/g_s --mutate sqlite3.c --trials 300 --seed $SEED --reset-every 50 --keep-going -- -c -w sqlite3.c 2>&1 | grep "gates:\|MISMATCH\|FAIL")
t "edits Lua units"; (cd $W/lua && for f in src/*.c; do b=$(basename $f .c); [ "$b" = luac ] && continue; rm -rf $W/g_l; $GATE --graft $G --ref $C --work $W/g_l --mutate $f --trials 40 --seed $SEED --reset-every 20 --keep-going -- $LF -c $f 2>&1 | grep "gates:\|MISMATCH\|FAIL"; done | awk '{for(i=1;i<=NF;i++){split($i,a,"="); if(a[1]=="trials")t+=a[2]; if(a[1]=="splice")s+=a[2]; if(a[1]=="mismatch")m+=a[2]} if ($0 ~ /MISMATCH|FAIL/) print} END{print "Lua units: trials",t,"patched",s,"mismatch",m}')
t "edits musl units"; (cd $W/musl && shuf --random-source=<(yes $SEED) inputs.txt | head -100 | while read f; do rm -rf $W/g_m; $GATE --graft $G --ref $C --work $W/g_m --mutate $f --trials 20 --seed $SEED --reset-every 10 --keep-going -- $MF -c $f 2>&1 | grep "gates:\|MISMATCH\|FAIL"; done | awk '{for(i=1;i<=NF;i++){split($i,a,"="); if(a[1]=="trials")t+=a[2]; if(a[1]=="splice")s+=a[2]; if(a[1]=="mismatch")m+=a[2]} if ($0 ~ /MISMATCH|FAIL/) print} END{print "musl units: trials",t,"patched",s,"mismatch",m}')
t "edits RAD"; (cd $RADB && for f in raddbg/raddbg_core.c base/base_strings.c dbg_engine/dbg_engine_core.c rdi_make/rdi_make_local.c; do rm -rf $W/g_r; $GATE --graft $G --ref $D --work $W/g_r --mutate ../src/$f --alternate-stat --trials 50 --seed $SEED --reset-every 25 --keep-going -- "${RF[@]}" ../src/raddbg/raddbg_main.c 2>&1 | grep "gates:\|MISMATCH\|FAIL" | sed "s|^|$f: |"; done)
t "batch Lua"; (cd $W/lua && rm -rf $W/g_bl && $GATE --batch-inputs inputs.txt --batch-headers headers.txt --graft $G --ref $C --work $W/g_bl --trials 200 --seed $SEED --reset-every 15 --keep-going -- $LF 2>&1 | grep "gates:\|MISMATCH\|FAIL")
t "batch musl"; (cd $W/musl && rm -rf $W/g_bm && $GATE --batch-inputs inputs.txt --batch-headers headers.txt --graft $G --ref $C --work $W/g_bm --trials 80 --seed $SEED --reset-every 20 --keep-going -- $MF 2>&1 | grep "gates:\|MISMATCH\|FAIL")
pkill -f "$BIN/buster-wf-graft --graft-serve" 2>/dev/null; pkill -f "buster-wf-graft --graft-serve /dev/shm/graft-4991" 2>/dev/null; echo GATES-DONE
