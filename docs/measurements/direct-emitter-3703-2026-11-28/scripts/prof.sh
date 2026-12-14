#!/bin/bash
# prof.sh NAME: bin/direct-NAME's profile by function (cycles, user mode, 41 compiles), under the lock; then
# results/prof-NAME-symbols.txt and the annotations of the emitting functions.
cd ~/buster-fast-bench/3703-claude-emit
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$C/sqlite/sqlite3.c
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $S)
export FEATURES=$PWD/features.txt
n=$1
mkdir -p results perf
./run1.sh "profile $n" perf record -q -e cycles:u -c 20011 -o perf/$n.perf ./bin/direct-$n "${H[@]}" --repeat 41 -o /dev/shm/3703-emit-p.o > /dev/null 2>&1
perf report -i perf/$n.perf --stdio --no-children --sort symbol --percent-limit 0.3 2>/dev/null | grep -v "^#" | sed '/^$/d' > results/prof-$n-symbols.txt
for f in fval_to_gp_full fval_store fval_emit_binary fast_expr_finish_call fval_convert_full fval_branch fval_flush_flags fval_spill_one_full fast_cc_compile_func; do
  perf annotate -i perf/$n.perf --stdio -s $f 2>/dev/null > perf/$n-$f.ann
done
rm -f /dev/shm/3703-emit-p.o
