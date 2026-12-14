#!/bin/bash
# perflink.sh NAME COMPILER...: cycles:u samples (one a 100,000 cycles) of 200 link-foreign links of gcdir's objects by
# each compiler, pinned to CPU 2, a hold of the lock a compiler; the reports are made outside the lock.
cd ~/buster-fast-bench/3453-claude-epic || exit 1
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
name=$1; shift
mkdir -p perflink-$name; rm -f perflink-$name.status
ls gcdir/*/gc_all_*_u*.o > perflink-$name/objects.txt
cat > perflink-$name/links.sh <<'TURN'
#!/bin/bash
for i in $(seq 200); do
    ./compiler-$1 link-foreign --lanes 1 -static -o /dev/shm/claude-epic-gc-out $(cat $2/objects.txt)
done
rm -f /dev/shm/claude-epic-gc-out
TURN
chmod +x perflink-$name/links.sh
for c in "$@"; do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 120 taskset -c 2 perf record -q -e cycles:u -c 100000 -o perflink-$name/$c.data -- ./perflink-$name/links.sh $c perflink-$name > perflink-$name/$c.log 2>&1
    echo "$c $?" >> perflink-$name.status
done
for c in "$@"; do
    perf report -i perflink-$name/$c.data --stdio --sort symbol 2>/dev/null | grep -v "^#" | head -60 > perflink-$name/$c.syms
done
echo done >> perflink-$name.status
