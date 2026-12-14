# buster#4251 (PR #4499): G1 and G2 of the -fno-builtin switch on the 9700X. The command measured is the same on both
# sides: `-fno-builtin -c`. HEAD's compiler takes it to the tape path (then the full pipeline where the path leaves a
# unit); BASE's (main, the PR's merge base) sends it to the full pipeline (Tier 0), the path the switch leaves. Each is a
# Release build of its own tree. G2 is the plain `-c sqlite3.c` of HEAD against BASE. The method is #3820's switch
# record's (tape-switch-g1-3820-2026-12-05), its inputs compiler-comparison-2026-11-30's, checked by hash.
# W keeps scripts, lists and results; T (tmpfs) the trees, objects and programs.
W=$HOME/buster-fast-bench/4251-claude
T=/tmp/4251-claude
HEAD_COMMIT=9b5617912573ec5332c7ac14b9b340cbf0d493b6
BASE_COMMIT=cc041060f8ecbebe85c189dc768b4b788a810000
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
MUSL=$CORPUS/libc/musl
MUSLGEN=$CORPUS/musl-generated
LUA=$W/inputs/lua-5.4.8/src
CONFIGS="tape full"
export EXCLUSIVE_OWNER=4251-claude
export EXCLUSIVE_TITLE="buster#4251: -fno-builtin to the tape path, G1 and G2"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4499
LOCK=$HOME/buster-fast-bench/exclusive.sh
compiler_of() # config -> compiler words
{
    case $1 in
        tape) echo $T/head/build/compiler -fno-builtin ;;
        full) echo $T/base/build/compiler -fno-builtin ;;
        head) echo $T/head/build/compiler ;;
        base) echo $T/base/build/compiler ;;
    esac
}
flags_of() # corpus -> flags
{
    case $1 in
        sqlite|sqliteplain) echo -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE -I$W/inputs ;;
        lua) echo -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX ;;
        musl) echo -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include ;;
        empty) echo ;;
    esac
}
configs_of() # corpus -> the two configs it compares
{
    case $1 in
        sqliteplain) echo head base ;;
        *) echo tape full ;;
    esac
}
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
