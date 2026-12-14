# Shared settings of the homes' compile cost (buster#3743, 2026-12-06). Inputs are compiler-comparison-2026-11-30's
# ($O) and the 9700X's frozen corpus, as tape-homes-3820-2026-12-05's harness reads them.
W=$HOME/buster-fast-bench/3743-claude-homes-cost
TREES=$W/trees
SHIFTS=$W/shifts
O=$HOME/buster-fast-bench/compare-claude-hlhm2c
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
MUSL=$CORPUS/libc/musl
MUSLGEN=$CORPUS/musl-generated
LUA=$O/inputs/lua-5.4.8/src
# RUNLIST (compare-claude-hlhm2c/runlist) was removed on 2026-12-06: profile.sh loops in the shell.
export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:-3743-claude-homes-cost}"
export EXCLUSIVE_TITLE="${EXCLUSIVE_TITLE:-"buster#3743: the compile time homes cost the tape path"}"
export EXCLUSIVE_LINK="${EXCLUSIVE_LINK:-https://github.com/buster14a/buster/issues/3743#issuecomment-7456320943}"
LOCK=$HOME/buster-fast-bench/exclusive.sh
# The placements of a tree's tape code (c_tape.c's unit): 528-byte steps, as tape-rad-tables-3743-2026-12-01's.
PLACEMENTS="0 528 1056 1584 2112 2640 3168 3696"
lua_flags="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"
sqlite_flags="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE"
musl_flags="-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include"
lua_units="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; grep -E 'AnonHugePages|MemFree' /proc/meminfo; }
