# Shared settings of buster#4191's measurements (step 3 of #3817): what --tier1 takes of the checker (2026-12-05).
W=$HOME/buster-fast-bench/4191-claude-n1yezt
T=/tmp/4191-claude-n1yezt
R=$W/results
TREE=$W/tree
B=$TREE/build/compiler
COMMIT=fe606dc70c9dcefaac26b3fd87522a5acd6368c0
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
O=$HOME/buster-fast-bench/compare-claude-hlhm2c
INPUTS=$O/inputs
LUA=$INPUTS/lua-5.4.8/src
RUNLIST=$O/runlist
SQFLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE"
LUAFLAGS="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"
LUAUNITS="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
export EXCLUSIVE_OWNER=4191-claude-n1yezt
export EXCLUSIVE_TITLE="buster#4191 (step 3 of #3817): what --tier1 takes of the checker"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4191
LOCK=$HOME/buster-fast-bench/exclusive.sh
# The holder's own line of the lock's file (date, owner, command), and what else runs, before and after a hold's work.
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; head -1 /var/lib/buster-9700x/owner; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
# The words of a configuration: the compiler and its options before -c.
words_of()
{
    case $1 in
        tape) echo $B ;;
        tier0) echo $B --no-tape ;;
        tier1) echo $B --tier1 ;;
        tier1-nolife) echo $B --tier1 --tier1-no-lifetimes ;;
        tier1-noinline) echo $B --tier1 --tier1-no-inline ;;
    esac
}
