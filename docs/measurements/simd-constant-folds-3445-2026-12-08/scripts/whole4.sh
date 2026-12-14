#!/bin/bash
# whole4.sh TAG ROUNDS: is the head's extra time with every pass the fold's code or where the code after it sits?
# compiler-p-base, compiler-p-v6 (the head) and the same two with 32 bytes of no-operations at the start of the float fold
# (pad.patch, v6pad.patch: compiler-p-basepad, compiler-p-v6pad), which move every later function of the part by 32 bytes within
# its 64-byte lines: the head's functions to the base's offsets, the base's to the head's. ROUNDS rounds, one lock
# hold a round: perf stat -r 5 of user cycles and instructions of --tier1 -c of sqlite3.c and Lua, every pass and
# the default passes, fresh copies on tmpfs, the order rotating. whole4-TAG/results.txt: round label mode group
# cycles instructions.
set -uo pipefail
cd ~/buster-fast-bench/3445-claude-epic || exit 1
tag=$1; rounds=$2
export EXCLUSIVE_OWNER=claude-epic-3445 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3445
L=~/buster-fast-bench/exclusive.sh
out=$PWD/whole4-$tag; mkdir -p $out; rm -f $out.status
for n in base v6 basepad v6pad; do
    echo "$n $(nm -n compiler-p-$n | awk '$3 == "tier1_cfg_finish" {print $1; exit}') $(sha256sum < compiler-p-$n | cut -c1-64)"
done > $out/placement.txt
cat > $out/sample.sh <<'RUN'
#!/bin/bash
set -uo pipefail
D=~/buster-fast-bench/3445-claude-epic
out=$1; round=$2
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
lua=$D/lua-5.4.8/src
export LC_ALL=C
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$corpus/sqlite" "$corpus/sqlite/sqlite3.c")
dir=/dev/shm/3445-claude-epic-whole4-$$
mkdir -p $dir/o
names=(base v6 basepad v6pad)
for n in "${names[@]}"; do cp --reflink=never $D/compiler-p-$n $dir/$n; done
sync
cd $dir/o || exit 1
for n in "${names[@]}"; do taskset -c 2 $dir/$n --tier1 --lanes 1 -c "$lua"/*.c > /dev/null 2>&1; done
for ((k = 0; k < 4; k++)); do
    n=${names[$(((k + round) % 4))]}
    for mode in all default; do
        policy=(--tier1 --lanes 1 -c)
        [ $mode = all ] && policy+=(--tier1-passes=+all)
        for group in sqlite lua; do
            [ $group = sqlite ] && args=("${S[@]}") || args=("$lua"/*.c)
            perf stat -x, -o $dir/stat.txt -r 5 -e cycles:u,instructions:u taskset -c 2 $dir/$n "${policy[@]}" "${args[@]}" > /dev/null 2>&1
            echo "$round $n $mode $group $(awk -F, '/cycles/ {c = $1} /instructions/ {i = $1} END {print c, i}' $dir/stat.txt)" >> $out/results.txt
        done
    done
done
cd /; rm -rf $dir
RUN
chmod +x $out/sample.sh
for ((r = 1; r <= rounds; r++)); do
    $L timeout -k 5 300 $out/sample.sh $out $r
done
echo done > $out.status
