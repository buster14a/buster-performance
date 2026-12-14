# The programs a command links (sourced after common.sh): program_sources, program_flags, program_libs.
PROGRAMS="hello lua shell speedtest1"
program_sources() # program -> its C files
{
    case $1 in
        hello) echo $W/inputs/hello.c ;;
        lua) for u in $LUA_UNITS; do echo $LUA/$u.c; done ;;
        shell) echo $SQLITE/shell.c $SQLITE/sqlite3.c ;;
        speedtest1) echo $O/inputs/speedtest1.c $SQLITE/sqlite3.c ;;
    esac
}
program_flags() # program -> its options
{
    case $1 in
        hello) echo ;;
        lua) echo $LUA_FLAGS ;;
        shell) echo -DSQLITE_DQS=0 -DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_EXPLAIN_COMMENTS -DSQLITE_ENABLE_UNKNOWN_SQL_FUNCTION -DSQLITE_ENABLE_STMTVTAB -DSQLITE_ENABLE_DBPAGE_VTAB -DSQLITE_ENABLE_DBSTAT_VTAB -DSQLITE_ENABLE_BYTECODE_VTAB -DSQLITE_ENABLE_OFFSET_SQL_FUNC -DSQLITE_ENABLE_PERCENTILE -DSQLITE_STRICT_SUBTYPE=1 -DSQLITE_ENABLE_MATH_FUNCTIONS -I$SQLITE ;;
        speedtest1) echo $SQLITE_FLAGS ;;
    esac
}
program_libs() # program -> its libraries
{
    case $1 in
        hello) echo ;;
        lua) echo -lm -ldl ;;
        shell|speedtest1) echo -lm ;;
    esac
}
object_of() { basename "$1" .c; }
cpus_of() { [ "$1" = 1 ] && echo 2 || echo 0-7; }
