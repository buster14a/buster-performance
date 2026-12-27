# timed.sh DRIVER...: hash over the objects of the programs that were timed, compiled with the flags of the timing (vbuild.sh)
S=/tmp/claude-0/s/038137940478/scratchpad; I=$S/wf-inputs; Q=$I/corpus/sqlite; . $S/rad-flags.sh; sq=(-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$Q"); lua=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX '-Dluai_makeseed(L)=0x5eedu')
for drv in "$@"; do d=/dev/shm/timed; rm -rf $d; mkdir -p $d
 (cd $I/raddebugger/build; $drv -O2 "${rad[@]}" -c ../src/linker/lnk.c -o $d/link.o; $drv -O2 "${rad[@]}" -c ../src/radbin/radbin_main.c -o $d/rad.o) 2>/dev/null
 $drv -O2 "${sq[@]}" -c $Q/sqlite3.c -o $d/sqlite3.o; $drv -O2 "${sq[@]}" -c $S/step0/in/speedtest1.c -o $d/speedtest1.o
 for f in $I/lua/src/*.c; do n=$(basename $f .c); [ $n = luac ] || $drv -O2 "${lua[@]}" -c $f -o $d/lua_$n.o; done
 echo "$(basename $drv) $(ls $d/*.o | wc -l) objects $(cd $d; sha256sum *.o | sha256sum | cut -c1-32)"; done
