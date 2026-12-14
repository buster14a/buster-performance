#!/bin/bash
# prof.sh TAG RUNS: where the head's extra user cycles with every pass go. One lock hold: perf record (cycles:u, one
# sample per 100,003 cycles) of --tier1 --tier1-passes=+all -c of sqlite3.c by the base's and the head's ordinary
# links (place-2's compiler-0, fresh copies on tmpfs), RUNS runs a side, alternating. Then, outside the lock, each
# side's samples by symbol: prof-TAG/base.txt, head.txt.
set -uo pipefail
cd ~/buster-fast-bench/3445-claude-epic || exit 1
tag=$1; runs=$2
export EXCLUSIVE_OWNER=claude-epic-3445 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3445
L=~/buster-fast-bench/exclusive.sh
out=$PWD/prof-$tag; mkdir -p $out; rm -f $out.status
dir=/dev/shm/3445-claude-epic-prof
cat > $out/record.sh <<'RUN'
#!/bin/bash
set -uo pipefail
out=$1; runs=$2; dir=$3
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$corpus/sqlite" "$corpus/sqlite/sqlite3.c")
mkdir -p $dir/o
cp --reflink=never $out/../place-2/base/compiler-0 $dir/cc-base
cp --reflink=never $out/../place-2/head/compiler-0 $dir/cc-head
sync
cd $dir/o || exit 1
for side in base head; do taskset -c 2 $dir/cc-$side --tier1 --lanes 1 --tier1-passes=+all -c "${S[@]}" > /dev/null 2>&1; done
for ((r = 1; r <= runs; r++)); do
    for side in base head; do
        perf record -q -e cycles:u -c 100003 -o $dir/$side-$r.data taskset -c 2 $dir/cc-$side --tier1 --lanes 1 --tier1-passes=+all -c "${S[@]}" > /dev/null 2>&1
    done
done
RUN
chmod +x $out/record.sh
$L timeout -k 5 300 $out/record.sh $out $runs $dir || { echo "record failed" > $out.status; exit 1; }
for side in base head; do
    : > $out/$side.txt
    for ((r = 1; r <= runs; r++)); do
        perf report -i $dir/$side-$r.data --stdio --sort symbol -F sample,symbol 2> /dev/null | grep -v '^#' | grep -v '^$' >> $out/$side.txt
    done
done
ls -la $dir > $out/files.txt
echo done > $out.status
