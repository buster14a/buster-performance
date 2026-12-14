# Shared settings of #3817 step 2's link measurement, fourth pass (2026-12-06): a command that links C files before the
# switch (BASE: buster main with #4200, the tape path's homes; its links are the full pipeline's units and its own
# link) and after it (HEAD_COMMIT: the PR's branch with that main merged; the units by the tape path, their objects
# linked from memory by the foreign objects' link). The earlier passes measured the PR's heads against main before #4200.
# W keeps the tree, scripts, lists and results; T the timed runs' outputs and each build's cache directory.
# F is the several-file measurement's directory (its runner and synthetic units are read);
# O is compiler-comparison-2026-11-30's harness, whose inputs (Lua, speedtest1), Lua scripts and runner are read.
# (W is on the host's tmpfs: its /home, a btrfs, had no metadata space left on 2026-12-06 and refused every write.)
W=/tmp/3817-claude-link6
# P is the second pass's directory: its tree's clone, inputs and runner are read.
P=/tmp/3817-claude-link4
T=$W/t
F=$HOME/buster-fast-bench/3817-claude-files
O=$HOME/buster-fast-bench/compare-claude-hlhm2c
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
LUA=$O/inputs/lua-5.4.8/src
# The two commits, and their trees: the host's clone is shallow, so the bundle carries each tree as a commit of its own.
BASE=bd9bf13a956fb795a239b51a0bb21872d6cc85dc
BASE_TREE=e2b609552954f3b6491dc7c41c9019532095307d
HEAD_COMMIT=4b87782ae62b86a3d6f4aff8cb9c5286f84fb79f
HEAD_TREE=a56edc3edd9c12628984293f050960cc693d4cd2
export EXCLUSIVE_OWNER=3817-claude-link6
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
