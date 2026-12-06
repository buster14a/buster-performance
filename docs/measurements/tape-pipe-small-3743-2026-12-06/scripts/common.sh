# Shared settings of the small units' pipe measurements (buster#3743, 2026-12-06): one thread against --tape-pipe on
# empty units, Lua's 33, musl's 1,355 and sqlite3.c. W keeps scripts, lists and results; T (tmpfs: the 9700X's /tmp
# was full) the binaries and the objects. O is compiler-comparison-2026-11-30's harness, whose inputs and musl list
# are read from it, as tape-switch-g1-3820-2026-12-05's were.
W=$HOME/buster-fast-bench/3743-claude-small
T=/dev/shm/3743-claude-small
O=$HOME/buster-fast-bench/compare-claude-hlhm2c
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
MUSL=$CORPUS/libc/musl
MUSLGEN=$CORPUS/musl-generated
LUA=$O/inputs/lua-5.4.8/src
export EXCLUSIVE_OWNER=3743-claude-small
export EXCLUSIVE_TITLE="buster#3743: the tape pipe on small units"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
LOCK=$HOME/buster-fast-bench/exclusive.sh
flags_of() # corpus -> flags
{
    case $1 in
        sqlite) echo -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE -I$O/inputs ;;
        lua) echo -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX ;;
        musl) echo -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include ;;
        empty) echo ;;
    esac
}
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; }
