#!/bin/bash
# perf9.sh COMPILER...: user-mode counters over 200 links of the kept small objects, on each path.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-2924 EXCLUSIVE_TITLE='link-foreign twins' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2924
mkdir -p p9
for c in "$@"; do
    for flag in "" --scalar; do
        cat > p9/loop.sh <<LOOP
#!/bin/bash
for i in \$(seq 1 200); do ./compiler-$c link-foreign $flag --lanes 1 -static -o /tmp/claude-fable-gc-out \$(cat lg-h1/objects.txt); done
LOOP
        chmod +x p9/loop.sh
        ~/buster-fast-bench/exclusive.sh perf stat -x, -e cycles:u,instructions:u,branch-misses:u,L1-dcache-load-misses:u,ls_dmnd_fills_from_sys.local_ccx:u,ex_no_retire.load_not_complete:u -o p9/$c$flag.stat taskset -c 2 ./p9/loop.sh > /dev/null 2>&1
    done
done
echo done > p9/done
