# Shared settings. W: work directory on the host; T: tmpfs outputs.
W=$HOME/buster-fast-bench/compare-claude-hlhm2c
T=/tmp/compare-claude-hlhm2c
B=$W/tree/build/compiler
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
MUSL=$CORPUS/libc/musl
MUSLGEN=$CORPUS/musl-generated
LUA=$W/inputs/lua-5.4.8/src
CONFIGS="tcc clang-O0 clang-O3 gcc-O0 gcc-O3 buster-tape buster-direct buster-tier0 buster-tier1"
CORPORA="sqlite lua musl"
export EXCLUSIVE_OWNER=claude-compare-hlhm2c
export EXCLUSIVE_TITLE="tcc/clang/gcc/buster compile speed and code quality on sqlite, Lua, musl"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01NNmNQsgncDdvw8mJ6UiX9P
LOCK=$HOME/buster-fast-bench/exclusive.sh
compiler_of() # config -> compiler words
{
    case $1 in
        tcc) echo /usr/bin/tcc ;;
        clang-O0) echo /usr/bin/clang -O0 ;;
        clang-O3) echo /usr/bin/clang -O3 ;;
        gcc-O0) echo /usr/bin/gcc -O0 ;;
        gcc-O3) echo /usr/bin/gcc -O3 ;;
        buster-tape) echo $B --tape ;;
        buster-direct) echo $B ;;
        buster-tier0) echo $B --no-direct ;;
        buster-tier1) echo $B --tier1 ;;
    esac
}
flags_of() # corpus config -> flags
{
    case $1 in
        sqlite) echo -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE -I$W/inputs ;;
        lua) if [ "$2" = tcc ]; then echo -DLUA_COMPAT_5_3 -DLUA_USE_LINUX; else echo -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX; fi ;;
        musl) echo -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include ;;
    esac
}
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
