#!/bin/bash
# usage: profl.sh NAME LUAUNIT [N] [SYMBOL] -> perf record of N cold cc compiles of one Lua unit; report by symbol; optional per-line annotate of SYMBOL
set -uo pipefail
D=~/buster-fast-bench/4961-session
NAME="$1"; U="$2"; N="${3:-1500}"; SYM="${4:-}"
OUT=$D/out/profl_${NAME}_${U}; mkdir -p $OUT /dev/shm/wfs_pl
cd $D/corpora/lua-src
CMD="$D/bin/$NAME-cc-p0 -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $U.c -o /dev/shm/wfs_pl/o.o"
cat > $OUT/loop.sh <<EOL
#!/bin/bash
cd $D/corpora/lua-src
for i in \$(seq $N); do $CMD; done
EOL
chmod +x $OUT/loop.sh
taskset -c 2 perf record -q -e cycles:u -c 10007 -o $OUT/perf.data $OUT/loop.sh > /dev/null 2>&1
perf report -i $OUT/perf.data --stdio --no-children --sort dso,symbol 2>/dev/null > $OUT/report.txt
grep -v "^#" $OUT/report.txt | grep -v "^$" | head -${TOP:-45}
if [ -n "$SYM" ]; then
  perf annotate -i $OUT/perf.data --stdio -l -s "$SYM" 2>/dev/null > $OUT/annotate_$SYM.txt
  awk '/Sorted summary/{p=1} p{print} /^$/{if(p&&n++>0)exit}' $OUT/annotate_$SYM.txt | head -40
fi
rm -rf /dev/shm/wfs_pl
