# Gate 1 of buster#5701: shared settings for the 9700X scripts.
W="$HOME/buster-fast-bench/g1-leaf-01TiDLns"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
SQL_C="$CORP/sqlite/sqlite3.c"
SQL_FLAGS=(-w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
EV="cycles:u,instructions:u,branches:u,branch-misses:u"
CPU=2
