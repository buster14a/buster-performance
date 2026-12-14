#!/bin/bash
# buster#4991: one project's graft timings on the 9700X, through the client and its server. Run under exclusive.sh,
# one project per hold.
#   bench3.sh sqlite|rad|lua|musl [rounds]
R=~/buster-fast-bench/4991-claude; BIN=$R/bin; W=/dev/shm/graft-4991
G=$BIN/buster-wf-graft-client; D=$BIN/buster-wf-graft; C=$BIN/buster-wf-cc; BASE=$BIN/buster-wf-cc-base; B=$BIN/wf_graft_bench
P=$1; N=${2:-15}
export SOURCE_DATE_EPOCH=1765584000
export BUSTER_GRAFT_SERVER_IDLE_MS=3000
rm -rf $W/bench-$P
case $P in
sqlite)
  F=$W/sq/sqlite3.c
  $B --graft $G --sync --ref $C --extra "wavefront at #4982's head, from scratch=$BASE" --extra "a process that does nothing=$BIN/noop" --work $W/bench-$P --name "sqlite3.c" --cpu 2 --rounds $N \
     --edit "edit in a small function=$F=SQLITE_PRIVATE int sqlite3Strlen30(const char *z){
  if( z==0 ) return 0;" \
     --edit "edit in the largest function=$F=/*** INSERT STACK UNION HERE ***/" \
     --line-edit "edit that moves lines=$F=  *pnOpt = sizeof(sqlite3azCompileOpt) / sizeof(sqlite3azCompileOpt[0]);" \
     --outer-edit "edit outside any function=$F=#define SQLITE_CORE 1" \
     -- -w -c $F;;
rad)
  RR=$W/rad/raddebugger-tape-5b0d5f6; S=$RR/raddebugger/src
  $B --graft $G --sync --ref $D --time-ref $C --extra "wavefront at #4982's head, from scratch=$BASE" --extra "a process that does nothing=$BIN/noop" --work $W/bench-$P --name "RAD raddbg_main.c" --cpu 2 --rounds $N \
     --edit "edit in a small function=$S/base/base_strings.c=  B32 result = 0;" \
     --edit "edit in the largest function=$S/raddbg/raddbg_core.c=  rd_state->frame_depth += 1;" \
     --line-edit "edit that moves lines=$S/raddbg/raddbg_core.c=  RD_ViewState *view_state = &rd_nil_view_state;" \
     --outer-edit "edit outside any function=$S/raddbg/raddbg_core.c=#define LAYER_COLOR 0xf0a215ff" \
     -- -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I$S -I$RR/raddebugger/local -I$RR/headers/gui/freetype2 -I$RR/headers/gui/libpng16 -isystem $RR/headers/gui -isystem $RR/headers/clang -isystem $RR/headers/system -c $S/raddbg/raddbg_main.c;;
lua)
  S=$W/lua/src
  $B --graft $G --sync --ref $C --extra "wavefront at #4982's head, from scratch=$BASE" --extra "a process that does nothing=$BIN/noop" --batch --work $W/bench-$P --name "Lua, 33 units in one command" --cpu 2 --rounds $N \
     --edit "edit in one unit (lvm.c)=$S/lvm.c=  CallInfo *ci = L->ci;" \
     --outer-edit "edit in a header (lua.h)=$S/lua.h=#define LUA_VERSION_MAJOR	\"5\"" \
     -- -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(cat $W/lua/inputs.txt);;
musl)
  M=$W/musl
  $B --graft $G --sync --ref $C --extra "wavefront at #4982's head, from scratch=$BASE" --extra "a process that does nothing=$BIN/noop" --batch --work $W/bench-$P --name "musl, 1,336 units in one command" --cpu 2 --rounds $N \
     --edit "edit in one unit (strlen.c)=$M/libc/musl/src/string/strlen.c=	const char *a = s;" \
     --outer-edit "edit in a header (libc.h)=$M/libc/musl/src/internal/libc.h=#define LIBC_H" \
     -- $(cat $M/flags.txt) -c $(cat $M/inputs.txt);;
esac
pkill -f "buster-wf-graft --graft-serve /dev/shm/graft-4991" 2>/dev/null
