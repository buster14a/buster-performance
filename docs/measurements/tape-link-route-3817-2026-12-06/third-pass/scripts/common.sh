# Shared settings of #3817 step 2's link measurement, second pass (2026-12-06): a command that links C files before the
# switch (BASE: buster main with #4238, whose links are the full pipeline's units and its own link) and after it
# (HEAD_COMMIT: the units by the tape path, their objects linked from memory by the foreign objects' link). The first
# pass (scripts-first-pass/) measured the head cea5e7cb; this one the head with tape_cc_discard inline again.
# W keeps the tree, scripts, lists and results; T the timed runs' outputs and each build's cache directory.
# F is the several-file measurement's directory (its runner and synthetic units are read);
# O is compiler-comparison-2026-11-30's harness, whose inputs (Lua, speedtest1), Lua scripts and runner are read.
# (W is on the host's tmpfs: its /home, a btrfs, had no metadata space left on 2026-12-06 and refused every write.)
W=/tmp/3817-claude-link4
# P is the first pass's directory (the head then was cea5e7cb): its tree's clone, its base's build, inputs and runner are read.
P=/tmp/3817-claude-link3
T=$W/t
F=$HOME/buster-fast-bench/3817-claude-files
O=$HOME/buster-fast-bench/compare-claude-hlhm2c
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
LUA=$O/inputs/lua-5.4.8/src
# The two commits, and their trees: the host's clone is shallow, so the bundle carries each tree as a commit of its own.
BASE=591953a4e7c971b61e87f0a930bd972dced2db94
BASE_TREE=c0e51777f76c52c88d87ea8bc4e61a67b7d79245
HEAD_COMMIT=4f273dadee214463ac0bba380364339d7ad12d0b
HEAD_TREE=d963cd6f9dcb5814d0bbef61852f07e30a3946dc
export EXCLUSIVE_OWNER=3817-claude-link4
export EXCLUSIVE_TITLE="buster#3817 step 2: links by the tape path, G1 and G2"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3817
LOCK=$HOME/buster-fast-bench/exclusive.sh
SQLITE_FLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE -I$O/inputs"
SHELL_FLAGS="-DSQLITE_DQS=0 -DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_EXPLAIN_COMMENTS -DSQLITE_ENABLE_UNKNOWN_SQL_FUNCTION -DSQLITE_ENABLE_STMTVTAB -DSQLITE_ENABLE_DBPAGE_VTAB -DSQLITE_ENABLE_DBSTAT_VTAB -DSQLITE_ENABLE_BYTECODE_VTAB -DSQLITE_ENABLE_OFFSET_SQL_FUNC -DSQLITE_ENABLE_PERCENTILE -DSQLITE_STRICT_SUBTYPE=1 -DSQLITE_ENABLE_MATH_FUNCTIONS -I$SQLITE"
LUA_FLAGS="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"
LUA_UNITS="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
# The commands: a program's C files, on one line, its options and its libraries.
# hello is one unit; pair two; synth test-check-units' generated program (512 units of 200 functions); luaagain Lua
# with a unit whose uncalled static function refers to a name nothing defines: the tape path's object has the
# reference, so its objects' link fails and the command links again the way it did before (the command's worst case).
PROGRAMS="speedtest1 hello luaagain pair lua shell synth"
program_sources()
{
    case $1 in
        hello) echo $W/inputs/hello.c ;;
        pair) echo $W/inputs/first.c $W/inputs/second.c ;;
        lua) for u in $LUA_UNITS; do printf '%s ' $LUA/$u.c; done; echo ;;
        luaagain) for u in $LUA_UNITS; do printf '%s ' $LUA/$u.c; done; echo $W/inputs/spare.c ;;
        shell) echo $SQLITE/shell.c $SQLITE/sqlite3.c ;;
        speedtest1) echo $O/inputs/speedtest1.c $SQLITE/sqlite3.c ;;
        synth) ls $F/inputs/synth/*.c | tr '\n' ' '; echo ;;
    esac
}
program_flags()
{
    case $1 in
        hello|pair|synth) echo ;;
        lua|luaagain) echo $LUA_FLAGS ;;
        shell) echo $SHELL_FLAGS ;;
        speedtest1) echo $SQLITE_FLAGS ;;
    esac
}
program_libs()
{
    case $1 in
        hello|pair|synth) echo ;;
        lua|luaagain) echo -lm -ldl ;;
        shell|speedtest1) echo -lm ;;
    esac
}
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
