# objs.sh CC OUTDIR: compile the corpora
cc=$1; o=$2; mkdir -p $o; I=$S/wf-inputs; C=$I/corpus; M=$C/libc/musl; cd $S
s="-w -I$C/sqlite"; f="-DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_FTS5 -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_GEOPOLY -DSQLITE_ENABLE_MATH_FUNCTIONS -DSQLITE_ENABLE_EXPLAIN_COMMENTS"
$cc -c $s $C/sqlite/sqlite3.c -o $o/sq0.o; $cc -c $s $f $C/sqlite/sqlite3.c -o $o/sq14.o; $cc -c $s $f $C/sqlite/shell.c -o $o/shell.o; $cc -c $s $C/sqlite/shell.c -o $o/shell0.o
for x in $I/lua/src/*.c $I/lua/*.c; do [ -e $x ] && $cc -c -w -DLUA_USE_LINUX $x -o $o/lua_$(basename $x).o; done
for x in $(find $I/c-testsuite -name '*.c'); do $cc -c -w $x -o $o/ct_$(basename $x).o; done
n=0; for x in $(cd $M && find src -name '*.c' | sort); do $cc -c -w -std=c99 -nostdinc -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include $M/$x -o $o/musl_$(echo $x|tr / _).o; done
