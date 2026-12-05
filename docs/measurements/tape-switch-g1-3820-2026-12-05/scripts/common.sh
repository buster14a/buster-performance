# Shared settings of #3820's G1 (2026-12-05): the tape path against the direct path, in one binary (buster at
# COMMIT): `--tape -c` (the tape path, then the full pipeline) against `-c` (the direct path, then the full pipeline).
# W keeps scripts, lists and results; T, on tmpfs (benchpress's /home was full), the tree, its build and the objects.
# O is compiler-comparison-2026-11-30's harness, whose inputs, Lua scripts and musl workload are read from it.
W=$HOME/buster-fast-bench/3820-claude-g1
T=/tmp/3820-claude-g1
B=$T/tree/build/compiler
O=$HOME/buster-fast-bench/compare-claude-hlhm2c
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
MUSL=$CORPUS/libc/musl
MUSLGEN=$CORPUS/musl-generated
LUA=$O/inputs/lua-5.4.8/src
COMMIT=c84011a1f0fa8f7aceec75da863311f04f2b5401
CONFIGS="tape direct"
CORPORA="sqlite lua musl empty"
export EXCLUSIVE_OWNER=3820-claude-g1
export EXCLUSIVE_TITLE="buster#3820 step 1: G1, the tape path against the direct path"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3820
LOCK=$HOME/buster-fast-bench/exclusive.sh
compiler_of() # config -> compiler words
{
    case $1 in
        tape) echo $B --tape ;;
        direct) echo $B ;;
    esac
}
flags_of() # corpus -> flags
{
    case $1 in
        sqlite) echo -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE -I$O/inputs ;;
        lua) echo -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX ;;
        musl) echo -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include ;;
        empty) echo ;;
    esac
}
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
