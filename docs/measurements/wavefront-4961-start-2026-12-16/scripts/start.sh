#!/bin/bash
# usage: start.sh NAME [REPS] -> exec floor against wf-cc on a trivial unit: cycles, faults, kernel symbols
set -uo pipefail
D=~/buster-fast-bench/4961-session
NAME="$1"; R="${2:-500}"
T=/dev/shm/wfs_start; mkdir -p $T; cd $T
printf 'int x;\n' > empty.c
printf '#include <stdio.h>\nint x;\n' > stdio.c
printf 'int main(void){return 0;}\n' > t.c
printf 'void _start(void){__asm__ volatile("mov $60,%%eax\\nxor %%edi,%%edi\\nsyscall");}\n' > n.c
clang -O2 -static t.c -o t_static 2>/dev/null || gcc -O2 -static t.c -o t_static
clang -O2 -static -nostdlib n.c -o n_static 2>/dev/null || gcc -O2 -static -nostdlib n.c -o n_static
EV=cycles:u,cycles:k,page-faults,instructions:u,instructions:k
run() { local l="$1"; shift
  out=$(taskset -c 2 perf stat -r $R -x, -e $EV "$@" 2>&1 >/dev/null)
  echo "$l $(echo "$out" | awk -F, '{ if ($3 ~ /page-faults/) printf "%s=%.1f ", $3, $1; else printf "%s=%.3fM ", $3, $1/1e6 }')"
}
run nostdlib ./n_static
run static_glibc ./t_static
run wf_empty $D/bin/$NAME-cc-p0 -c -w empty.c -o o.o
run wf_stdio $D/bin/$NAME-cc-p0 -c -w stdio.c -o o.o
size $D/bin/$NAME-cc-p0 t_static | cat
readelf -lW $D/bin/$NAME-cc-p0 | grep -E "LOAD|GNU_RELRO|TLS" | cat
echo "-- kernel symbols, wf_empty"
cat > loop.sh <<EOS
for i in \$(seq 1 400); do $D/bin/$NAME-cc-p0 -c -w empty.c -o o.o; done
EOS
taskset -c 2 perf record -q -e cycles:k -c 20011 -o perf.data bash loop.sh >/dev/null 2>&1
perf report -i perf.data --comm $NAME-cc-p0 --sort sym --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -45
echo "-- user symbols, wf_empty"
taskset -c 2 perf record -q -e cycles:u -c 5003 -o perf2.data bash loop.sh >/dev/null 2>&1
perf report -i perf2.data --comm $NAME-cc-p0 --sort sym --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -30
cd /; rm -rf $T
