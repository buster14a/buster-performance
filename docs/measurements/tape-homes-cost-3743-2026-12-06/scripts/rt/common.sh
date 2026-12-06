# Shared settings of the run-time half of the homes' compile cost (buster#3743, 2026-12-06): tape-homes-3820-2026-12-05's
# harness (objects.sh, run.sh, summarize.sh) over this measurement's trees. W is on tmpfs; a configuration's compiler is
# its tree's first placement ($SHIFTS/TREE/compiler-0). `direct` is not rebuilt: its programs are the record's
# (/tmp/3820-claude-g1/homes/bin/*-direct, the direct path's build c84011a1), copied by setup.sh.
W=/tmp/3743-claude-homes-cost-rt
H=$HOME/buster-fast-bench/3743-claude-homes-cost
SHIFTS=$H/shifts
O=$W/O
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
MUSL=$CORPUS/libc/musl
MUSLGEN=$CORPUS/musl-generated
LUA=$O/inputs/lua-5.4.8/src
RUNLIST=$HOME/buster-fast-bench/3820-claude-g1/runlist
export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:-3743-claude-homes-cost}"
export EXCLUSIVE_TITLE="${EXCLUSIVE_TITLE:-"buster#3743: the compile time homes cost the tape path (run time)"}"
export EXCLUSIVE_LINK="${EXCLUSIVE_LINK:-https://github.com/buster14a/buster/issues/3743#issuecomment-7456320943}"
LOCK=$HOME/buster-fast-bench/exclusive.sh
config_tree() { awk -F'\t' -v n="$1" '$1 == n { print $2 }' $W/configs.tsv; }
config_full() { awk -F'\t' -v n="$1" '$1 == n { print $3 }' $W/configs.tsv; }
lua_flags="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"
sqlite_flags="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE -I$O/inputs"
musl_flags="-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include"
lua_units="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
# A configuration's compiler: the record's direct path's build, or its tree's first placement.
config_cc() { t=$(config_tree $1); if [ "$t" = direct ]; then echo /tmp/3820-claude-g1/trees/direct/build/compiler; else echo $SHIFTS/$t/compiler-0; fi; }
