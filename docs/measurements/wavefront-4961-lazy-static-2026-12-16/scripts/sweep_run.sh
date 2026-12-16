#!/bin/bash
# usage: sweep_run.sh "bin1 bin2 ..." CORPUS [REPS] -> cold perf stat (user cycles, instr, L1I misses, branch misses) per binary
set -uo pipefail
D=~/buster-fast-bench/4961-session
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD=$D/corpora/rad/raddebugger/build
RAD_FLAGS=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
SET="$2"; R="${3:-15}"
EV="${EV:-cycles:u,instructions:u,L1-icache-load-misses:u,branch-misses:u}"
for b in $1; do
  case $SET in
    sq) out=$(cd $C/sqlite && taskset -c 2 perf stat -r $R -x, -e $EV $D/bin/$b -c -w -I. sqlite3.c -o /dev/shm/wfs_sw.o 2>&1) ;;
    sh) out=$(cd $C/sqlite && taskset -c 2 perf stat -r $R -x, -e $EV $D/bin/$b -c -w -I. shell.c -o /dev/shm/wfs_sw.o 2>&1) ;;
    rad) out=$(cd $RAD && taskset -c 2 perf stat -r $R -x, -e $EV $D/bin/$b "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/wfs_sw.o 2>&1) ;;
    radbin) out=$(cd $RAD && taskset -c 2 perf stat -r $R -x, -e $EV $D/bin/$b "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o /dev/shm/wfs_sw.o 2>&1) ;;
    lnk) out=$(cd $RAD && taskset -c 2 perf stat -r $R -x, -e $EV $D/bin/$b "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o /dev/shm/wfs_sw.o 2>&1) ;;
    metagen) out=$(cd $RAD && taskset -c 2 perf stat -r $R -x, -e $EV $D/bin/$b "${RAD_FLAGS[@]}" ../src/metagen/metagen_main.c -o /dev/shm/wfs_sw.o 2>&1) ;;
    server) out=$(cd $RAD && taskset -c 2 perf stat -r $R -x, -e $EV $D/bin/$b "${RAD_FLAGS[@]}" ../src/raddbg_server/raddbg_server_main.c -o /dev/shm/wfs_sw.o 2>&1) ;;
    lua_*) out=$(cd $D/corpora/lua-src && taskset -c 2 perf stat -r $R -x, -e $EV $D/bin/$b -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX ${SET#lua_}.c -o /dev/shm/wfs_sw.o 2>&1) ;;
    ctall) mkdir -p /dev/shm/wfs_swc; printf '#!/bin/bash\nfor f in %s/corpora/ctest/*.c; do "$1" -c -w "$f" -o /dev/shm/wfs_swc/o.o; done\n' "$D" > /dev/shm/wfs_swc/run.sh; chmod +x /dev/shm/wfs_swc/run.sh; out=$(taskset -c 2 perf stat -r $R -x, -e $EV /dev/shm/wfs_swc/run.sh $D/bin/$b 2>&1) ;;
    musl67) mkdir -p /dev/shm/wfs_swc; { echo '#!/bin/bash'; awk 'NR % 20 == 0' $D/musl_files.txt | while read -r f; do echo "\"\$1\" -c -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include $f -o /dev/shm/wfs_swc/o.o"; done; } > /dev/shm/wfs_swc/run.sh; chmod +x /dev/shm/wfs_swc/run.sh; out=$(taskset -c 2 perf stat -r $R -x, -e $EV /dev/shm/wfs_swc/run.sh $D/bin/$b 2>&1) ;;
    lua) mkdir -p /dev/shm/wfs_swl; out=$(cd /dev/shm/wfs_swl && taskset -c 2 perf stat -r $R -x, -e $EV $D/bin/$b -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls $D/corpora/lua-src/*.c | grep -v /luac.c | tr '\n' ' ') 2>&1) ;;
    musl) mkdir -p /dev/shm/wfs_swm; out=$(cd /dev/shm/wfs_swm && taskset -c 2 perf stat -r $R -x, -e $EV $D/bin/$b -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c $(cat $D/musl_files.txt | tr '\n' ' ') 2>&1) ;;
  esac
  echo "$SET $b $(echo "$out" | awk -F, '{printf "%s=%.3fM ", $3, $1/1e6}')"
done
rm -rf /dev/shm/wfs_sw.o /dev/shm/wfs_swl /dev/shm/wfs_swm /dev/shm/wfs_swc
