# Shared settings of #3820's homes (2026-12-05): the code of builds of Lua, speedtest1 and the musl workload, each
# build's objects by one compiler tree's plain -c. Everything lives on tmpfs (benchpress's /home is full): W keeps
# scripts, lists and results, the trees are under $TREES. O is compiler-comparison-2026-11-30's harness, whose
# inputs, Lua scripts and musl workload are read from it.
W=/tmp/3820-claude-g1/homes
TREES=/tmp/3820-claude-g1/trees
O=$HOME/buster-fast-bench/compare-claude-hlhm2c
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
MUSL=$CORPUS/libc/musl
MUSLGEN=$CORPUS/musl-generated
LUA=$O/inputs/lua-5.4.8/src
RUNLIST=$HOME/buster-fast-bench/3820-claude-g1/runlist
export EXCLUSIVE_OWNER=3820-claude-g1
export EXCLUSIVE_TITLE="buster#3820: homes, the tape path's code against the direct path's build"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3820
LOCK=$HOME/buster-fast-bench/exclusive.sh
# A build's configuration, from $W/configs.tsv: NAME, TREE (a directory under $TREES), and the Lua units compiled
# with --no-tape (a comma list, or -).
config_tree() { awk -F'\t' -v n="$1" '$1 == n { print $2 }' $W/configs.tsv; }
config_full() { awk -F'\t' -v n="$1" '$1 == n { print $3 }' $W/configs.tsv; }
lua_flags="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"
sqlite_flags="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE -I$O/inputs"
musl_flags="-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include"
lua_units="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
