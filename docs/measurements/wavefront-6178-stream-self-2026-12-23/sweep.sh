#!/usr/bin/bash
# #6179: main and this change on N static literals that hold two addresses each, buster-wf-cc, one hold.
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-6178 EXCLUSIVE_TITLE='Wavefront: static literals, size sweep (#6179)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6204
for n in 2500 5000 10000 20000 40000; do
    { echo 'struct S { char *a; int *b; };'; echo 'struct S *q[] = {'; for ((i = 0; i < n; i++)); do echo "&(struct S){ \"x\", &(int){ $i } },"; done; echo '};'; } > "n$n.c"
done
"$HOME/buster-fast-bench/exclusive.sh" timeout -k 3 115 /usr/bin/bash -c '
    for n in 2500 5000 10000 20000 40000; do
        echo "== n$n"
        ./cc/wf_bench --cpu 2 --reps 7 --pair -- main ./cc/main-0 -c -w "n$n.c" -o m.o ::: head ./cc/head-0 -c -w "n$n.c" -o h.o || exit 1
        cmp m.o h.o && echo "objects identical"
    done' > sweep.log 2>&1
echo "sweep exit $?" > sweep.txt
