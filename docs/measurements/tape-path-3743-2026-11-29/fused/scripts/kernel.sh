#!/bin/bash
# kernel.sh TREE MODE: where the kernel's cycles of a product compile go (cycles:k by symbol, 200 processes), and the
# system calls a compile makes (strace -c -f is not used: its tracing would be the cost; -c counts only).
W=$(cd "$(dirname "$0")" && pwd)
tree=$1; mode=$2
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
flag=""; [ "$mode" = tape ] && flag="--tape"
cd "$tree"
cat > /dev/shm/3743-kernel-loop.sh <<LOOP
#!/bin/bash
for i in \$(seq 200); do build/compiler -c $flag ${H[@]} -o /dev/shm/3743-kernel.o; done
LOOP
chmod +x /dev/shm/3743-kernel-loop.sh
taskset -c 2 perf record -q -e cycles:k -c 20011 -o /dev/shm/3743-kernel.data /dev/shm/3743-kernel-loop.sh > /dev/null 2>&1
echo "== $mode: the kernel's cycles by command"
perf report -i /dev/shm/3743-kernel.data --no-children --stdio -s comm 2>/dev/null | grep -v "^#" | grep -v "^$" | head -5
echo "== $mode: the compiler's kernel cycles by symbol"
perf report -i /dev/shm/3743-kernel.data --no-children --stdio --comm compiler -s symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -45 | cut -c1-110
echo "== $mode: system calls of one compile"
strace -c -o /dev/shm/3743-kernel.strace build/compiler -c $flag "${H[@]}" -o /dev/shm/3743-kernel.o; sort -k4 -n -r /dev/shm/3743-kernel.strace | head -16 | cut -c1-100
rm -f /dev/shm/3743-kernel.data /dev/shm/3743-kernel.o /dev/shm/3743-kernel-loop.sh /dev/shm/3743-kernel.strace
