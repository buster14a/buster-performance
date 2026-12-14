# Shared settings of #3817 step 2's several-file measurement (2026-12-05): a -c of several C files before the switch
# (buster main at BASE, every unit the full pipeline's) and after it (HEAD: each C unit to the tape path on its lane).
# W keeps the trees, scripts, lists and results; T, on tmpfs, the timed runs' outputs.
# O is compiler-comparison-2026-11-30's harness, whose inputs (Lua, speedtest1) and runner are read from it.
W=$HOME/buster-fast-bench/3817-claude-files
T=/tmp/3817-claude-files
L=$HOME/buster-fast-bench/3817-claude-link
O=$HOME/buster-fast-bench/compare-claude-hlhm2c
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
LUA=$O/inputs/lua-5.4.8/src
BASE=fe606dc70c9dcefaac26b3fd87522a5acd6368c0
HEAD=${HEAD:-1153c484}
export EXCLUSIVE_OWNER=3817-claude-files
export EXCLUSIVE_TITLE="buster#3817 step 2: several files by the tape path, G1 and G2"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3817
LOCK=$HOME/buster-fast-bench/exclusive.sh
SQLITE_FLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE -I$O/inputs"
SHELL_FLAGS="-DSQLITE_DQS=0 -DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_EXPLAIN_COMMENTS -DSQLITE_ENABLE_UNKNOWN_SQL_FUNCTION -DSQLITE_ENABLE_STMTVTAB -DSQLITE_ENABLE_DBPAGE_VTAB -DSQLITE_ENABLE_DBSTAT_VTAB -DSQLITE_ENABLE_BYTECODE_VTAB -DSQLITE_ENABLE_OFFSET_SQL_FUNC -DSQLITE_ENABLE_PERCENTILE -DSQLITE_STRICT_SUBTYPE=1 -DSQLITE_ENABLE_MATH_FUNCTIONS -I$SQLITE"
LUA_FLAGS="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"
LUA_UNITS="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
# The commands: a program's C files, on one line, and its options.
PROGRAMS="pair lua shell speedtest1 synth"
program_sources()
{
    case $1 in
        pair) echo $W/inputs/hello.c $W/inputs/second.c ;;
        lua) for u in $LUA_UNITS; do printf '%s ' $LUA/$u.c; done; echo ;;
        shell) echo $SQLITE/shell.c $SQLITE/sqlite3.c ;;
        speedtest1) echo $O/inputs/speedtest1.c $SQLITE/sqlite3.c ;;
        synth) ls $W/inputs/synth/*.c | tr '\n' ' '; echo ;;
    esac
}
program_flags()
{
    case $1 in
        pair|synth) echo ;;
        lua) echo $LUA_FLAGS ;;
        shell) echo $SHELL_FLAGS ;;
        speedtest1) echo $SQLITE_FLAGS ;;
    esac
}
cpus_of() { [ "$1" = 1 ] && echo 2 || echo 0-7; }
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
