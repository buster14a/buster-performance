# buster#4247 (inline assembly on the tape path): G2 (plain -c sqlite3.c) and G1 code half (musl workload), HEAD (the PR) against BASE (main). Adapted from 4247-claude.
# both sides: `$OPTION -c`. HEAD's compiler takes it to the tape path (then the full pipeline where the path leaves a
# unit); BASE's (main, the PR's merge base) sends it to the full pipeline (Tier 0), the path the switch leaves. Each is a
# Release build of its own tree. G2 is the plain `-c sqlite3.c` of HEAD against BASE. The method is #3820's switch
# record's (tape-switch-g1-3820-2026-12-05), its inputs compiler-comparison-2026-11-30's, checked by hash.
# W keeps scripts, lists and results; T (tmpfs) the trees, objects and programs.
SLICE=${SLICE:?the slice: its own directory of lists and results}
OPTION=${OPTION?the option measured (empty for none)}
W=$HOME/buster-fast-bench/4247-claude
R=$W/$SLICE
T=/tmp/4247-claude
# Each slice's objects and programs in its own directory, as series may run at once between their lock holds (the first
# slice's, `refused`, began in T itself).
TS=$T/$SLICE
[ "$SLICE" = refused ] && TS=$T
HEAD_COMMIT=${HEAD_COMMIT:?}
BASE_COMMIT=${BASE_COMMIT:-001d551432b4e9e240cedb8874fae714086b1526}
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
MUSL=$CORPUS/libc/musl
MUSLGEN=$CORPUS/musl-generated
LUA=$W/inputs/lua-5.4.8/src
CONFIGS="tape full"
export EXCLUSIVE_OWNER=4247-claude
export EXCLUSIVE_TITLE="buster#4247: inline assembly on the tape path, G1 code half and G2"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4572
LOCK=$HOME/buster-fast-bench/exclusive.sh
compiler_of() # config -> compiler words
{
    case $1 in
        tape) echo $T/$HEAD_COMMIT/build/compiler $OPTION ;;
        full) echo $T/$BASE_COMMIT/build/compiler $OPTION ;;
        head) echo $T/$HEAD_COMMIT/build/compiler ;;
        base) echo $T/$BASE_COMMIT/build/compiler ;;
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
