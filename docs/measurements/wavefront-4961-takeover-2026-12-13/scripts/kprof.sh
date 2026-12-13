#!/usr/bin/env bash
# usage: kprof.sh BIN OUT [N] : kernel cycles of N cold compiles each of sqlite3.c and an empty unit, by syscall and
# by symbol (call graphs), plus syscall counts and page faults
set -uo pipefail
bin="$1"; out=$(realpath -m "$2"); n="${3:-40}"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$(mktemp -d /dev/shm/wfkp.XXXXXX); trap 'rm -rf "$S"' EXIT
mkdir -p "$out"
cp --reflink=never "$bin" "$S/cc"; sync
printf 'int f(void) { return 1; }\n' > "$S/e.c"
for w in sqlite empty; do
  if [ $w = sqlite ]; then args="-c -w -I$C/sqlite $C/sqlite/sqlite3.c -o $S/a.o"; else args="-c -w $S/e.c -o $S/e.o"; fi
  "$S/cc" $args
  taskset -c 2 perf record -q -e cycles:k -c 20011 -g -o "$S/$w.data" -- sh -c "for i in \$(seq $n); do $S/cc $args; done" > /dev/null 2>&1
  perf report -i "$S/$w.data" --no-children --sort sym --stdio -g none --percent-limit 0.7 2> /dev/null | grep -v "^#" | grep -v "^$" > "$out/$w-sym.txt"
  perf report -i "$S/$w.data" --children --sort sym --stdio -g none --percent-limit 2 2> /dev/null | grep -E "__x64_sys|do_syscall|exc_page_fault|asm_exc_page_fault|do_exit|execve|ksys|sys_" | head -40 > "$out/$w-children.txt"
  taskset -c 2 perf stat -x, -e cycles:k,cycles:u,page-faults,minor-faults -r 10 "$S/cc" $args 2> "$out/$w-stat.txt" > /dev/null
  strace -f -c -o "$out/$w-strace.txt" "$S/cc" $args > /dev/null 2>&1
done
