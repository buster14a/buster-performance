#!/usr/bin/env bash
# usage: kprof2.sh BIN OUT [N] : kernel cycles of N cold sqlite3.c compiles, the compiler process only (comm cc):
#   inclusive cost by kernel function, callers of the top symbols, and the faults by data address with mmaps
set -uo pipefail
bin="$1"; out=$(realpath -m "$2"); n="${3:-40}"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$(mktemp -d /dev/shm/wfkp2.XXXXXX); trap 'rm -rf "$S"' EXIT
mkdir -p "$out"
cp --reflink=never "$bin" "$S/cc"; sync
args="-c -w -I$C/sqlite $C/sqlite/sqlite3.c -o $S/a.o"
"$S/cc" $args
ls -l "$S/a.o" > "$out/obj-size.txt"
taskset -c 2 perf record -q -e cycles:k -c 10007 -g -o "$S/k.data" -- sh -c "for i in \$(seq $n); do $S/cc $args; done" > /dev/null 2>&1
perf report -i "$S/k.data" --comm cc --children --sort sym --stdio -g none --percent-limit 0.4 2> /dev/null | grep -v "^#" | grep -v "^$" > "$out/children.txt"
perf report -i "$S/k.data" --comm cc --no-children --sort sym --stdio -g none --percent-limit 0.4 2> /dev/null | grep -v "^#" | grep -v "^$" > "$out/self.txt"
perf report -i "$S/k.data" --comm cc --no-children --sort sym --stdio -g caller,0.5,callee,function,percent --percent-limit 1.5 --max-stack 14 2> /dev/null | grep -v "^$" > "$out/callers.txt"
perf report -i "$S/k.data" --sort comm --stdio -g none 2> /dev/null | grep -v "^#" | grep -v "^$" > "$out/comm.txt"
# every fault of one compile with its data address and the code address that took it
taskset -c 2 perf record -q -e page-faults -c 1 -d -o "$S/f.data" -- "$S/cc" $args > /dev/null 2>&1
perf script -i "$S/f.data" -F addr,ip,sym --show-mmap-events 2> /dev/null > "$out/faults-raw.txt"
xz -9 -f "$out/faults-raw.txt"
