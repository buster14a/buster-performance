# sourced: J=(arguments) of job $1, and its directory
case $1 in
sq0) W=.; J=(-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION=1 -c sqlite3.c);;
sq2) W=.; J=(-O2 -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION=1 -c sqlite3.c);;
rad0|rad2) W=rad/build; O=-O2; [ $1 = rad0 ] && O=-O0; y=../sys/usr
  J=($O -c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I$y/include/freetype2 -I$y/include/libpng16 -isystem $y/lib/llvm-23/lib/clang/23/include -isystem $y/include/x86_64-linux-gnu -isystem $y/include ../src/radbin/radbin_main.c);;
esac
