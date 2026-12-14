#!/bin/bash
# ev4.sh NAME...: benchmark-import as the gate runs it (default sizes), sampled by cycles at one in 20011, per
# compiler-NAME, a hold of the lock each; then the samples in the readers' code by the function of import.c that the
# innermost source line of each is in (obj/ev4-NAME.funcs: samples, function), and by line (obj/ev4-NAME.lines).
set -uo pipefail
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='one object reader' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
rm -f ev4.status
for name in "$@"; do
    (cd tree-o4 && ~/buster-fast-bench/exclusive.sh timeout -k 5 200 perf record -q -o ../obj/ev4-$name.data -e cycles:u -c 20011 \
        env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$name benchmark-import > ../obj/ev4-$name.out 2>&1)
    perf script -i obj/ev4-$name.data -F ip,sym 2>/dev/null | grep -E ' (import_object|import_object_vector|import_vector_[a-z_]*|import_store[0-9a-z_]*|import_load[0-9a-z_]*|link_transpose_words)$' | awk '{c[$1]+=1} END {for (k in c) print c[k], k}' | sort -rn > obj/ev4-$name.ips
    awk '{print $2}' obj/ev4-$name.ips | llvm-addr2line -e compiler-$name > obj/ev4-$name.where
    paste -d' ' obj/ev4-$name.ips obj/ev4-$name.where > obj/ev4-$name.lines
    python3 obj/linefuncs.py tree-$name/src/buster/compiler < obj/ev4-$name.lines > obj/ev4-$name.funcs
done
echo done > ev4.status
