#!/bin/bash
# usage: profr.sh NAME rad|radbin|lnk [N] -> perf record (user cycles) of N cold cc compiles of a RAD unit; report by symbol
set -uo pipefail
D=~/buster-fast-bench/4961-session
NAME="$1"; W="$2"; N="${3:-12}"
RAD=$D/corpora/rad/raddebugger/build
case $W in rad) U=raddbg/raddbg_main ;; radbin) U=radbin/radbin_main ;; lnk) U=linker/lnk ;; esac
OUT=$D/out/profk_${NAME}_${W}; mkdir -p $OUT
cat > $OUT/loop.sh <<EOL
#!/bin/bash
cd $RAD
for i in \$(seq $N); do $D/bin/$NAME-cc-p0 -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/$U.c -o /dev/shm/wfs_pk.o; done
EOL
chmod +x $OUT/loop.sh
taskset -c 2 perf record -q -e cycles:k -c 20011 -o $OUT/perf.data $OUT/loop.sh > /dev/null 2>&1
perf report -i $OUT/perf.data --stdio --no-children --comm $NAME-cc-p0 --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" > $OUT/report.txt
total=$(perf report -i $OUT/perf.data --stdio --no-children --comm $NAME-cc-p0 --sort symbol 2>/dev/null | grep "Event count" | awk '{print $NF}')
echo "event count $total over $N runs"
head -${TOP:-40} $OUT/report.txt
rm -f /dev/shm/wfs_pk.o
cd $RAD && taskset -c 2 perf stat -x, -e cycles:u,cycles:k,page-faults,minor-faults $D/bin/$NAME-cc-p0 -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/$U.c -o /dev/shm/wfs_pk.o 2>&1 | awk -F, '{print $3, $1}'
strace -c -f $D/bin/$NAME-cc-p0 -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/$U.c -o /dev/shm/wfs_pk.o 2>&1 | awk '$4 ~ /^[0-9]+$/ {printf "%s:%s ", $NF, $4}'; echo
rm -f /dev/shm/wfs_pk.o
