#!/bin/bash
# usage: insd.sh BASE CAND musl|lua -> per-symbol retired instructions (user) for both builds, largest differences first
set -uo pipefail
D=~/buster-fast-bench/4961-session
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
W="$3"; mkdir -p /dev/shm/wfs_insd && cd /dev/shm/wfs_insd
if [ "$W" = lua ]; then ARGS="-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls $D/corpora/lua-src/*.c | grep -v /luac.c | tr '\n' ' ')"; N=40
else ARGS="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c $(cat $D/musl_files.txt | tr '\n' ' ')"; N=12; fi
for n in $1 $2; do
  cat > loop_$n.sh <<EOL
#!/bin/bash
for i in \$(seq $N); do $D/bin/$n-cc-p0 $ARGS; done
EOL
  chmod +x loop_$n.sh
  taskset -c 2 perf record -q -e instructions:u -c 100003 -o perf_$n.data ./loop_$n.sh > /dev/null 2>&1
  perf report -i perf_$n.data --stdio --no-children --sort symbol -F period,symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | awk -v N=$N '{p=$1; $1=""; sub(/^ *\[\.\] /,""); sub(/^ */,""); printf "%s\t%.0f\n", $0, p/N}' | sort > sym_$n.txt
done
join -t "$(printf '\t')" -a1 -a2 -e 0 -o 0,1.2,2.2 sym_$1.txt sym_$2.txt | awk -F'\t' '{d=$3-$2; printf "%10.0f %10.0f %+9.0f  %s\n", $2, $3, d, $1}' | sort -k3 -n -r | head -${TOP:-22}
echo "..."; join -t "$(printf '\t')" -a1 -a2 -e 0 -o 0,1.2,2.2 sym_$1.txt sym_$2.txt | awk -F'\t' '{d=$3-$2; printf "%10.0f %10.0f %+9.0f  %s\n", $2, $3, d, $1}' | sort -k3 -n | head -8
cd / && rm -rf /dev/shm/wfs_insd
