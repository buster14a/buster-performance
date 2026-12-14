#!/bin/bash
# place.sh TAG ROUNDS: the same whole compiles at eight placements of main.c's code for each side. tree-pb (the base)
# and tree-p (the head, as mkp.sh left it) each link their own objects again with 64 to 2,560 bytes of padding before
# main.c's code (./build.sh shifts; main.c's shifts are whole 64-byte lines): the same instructions at other addresses. Placement 0 is the ordinary link
# (compiler-p-base, compiler-p-v6). Then ROUNDS rounds, one lock hold each: perf stat -r 3 of user cycles and
# instructions of --tier1 -c of sqlite3.c and Lua, default passes and every pass, by all sixteen executables, fresh
# copies on tmpfs, the order rotating. place-TAG/results.txt: round side shift mode group cycles instructions.
set -uo pipefail
cd ~/buster-fast-bench/3445-claude-epic || exit 1
tag=$1; rounds=$2
export EXCLUSIVE_OWNER=claude-epic-3445 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3445
L=~/buster-fast-bench/exclusive.sh
out=$PWD/place-$tag; mkdir -p $out; rm -f $out.status
shifts="64 192 448 832 1024 1600 2560"
(
    if [ ! -d tree-pb ]; then git clone -q --shared base tree-pb || exit 1; fi
    git -C tree-pb checkout -q -- . && git -C tree-pb checkout -q --detach "$(cat base.commit)" || exit 1
    (cd tree-pb && $L timeout -k 5 580 ./build.sh shifts $out/base main.c $shifts) || exit 1
    (cd tree-p && $L timeout -k 5 580 ./build.sh shifts $out/head main.c $shifts) || exit 1
    cmp tree-pb/build/compiler compiler-p-base && echo "base's ordinary link is compiler-p-base"
    cmp tree-p/build/compiler compiler-p-v6 && echo "head's ordinary link is compiler-p-v6"
    cp tree-pb/build/compiler $out/base/compiler-0 && cp tree-p/build/compiler $out/head/compiler-0
    sha256sum $out/base/compiler-* $out/head/compiler-* > $out/sha256.txt
) > $out/build.log 2>&1 || { echo "build failed" > $out.status; exit 1; }
cat > $out/sample.sh <<'RUN'
#!/bin/bash
set -uo pipefail
D=~/buster-fast-bench/3445-claude-epic
out=$1; round=$2
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
lua=$D/lua-5.4.8/src
export LC_ALL=C
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$corpus/sqlite" "$corpus/sqlite/sqlite3.c")
dir=/dev/shm/3445-claude-epic-place-$$
mkdir -p $dir/o
names=()
for side in base head; do
    for shift in 0 64 192 448 832 1024 1600 2560; do
        cp --reflink=never $out/$side/compiler-$shift $dir/$side-$shift
        names+=("$side-$shift")
    done
done
sync
cd $dir/o || exit 1
for n in "${names[@]}"; do taskset -c 2 $dir/$n --tier1 --lanes 1 -c "$lua"/*.c > /dev/null 2>&1; done
count=${#names[@]}
for ((k = 0; k < count; k++)); do
    # Sides alternate and the start rotates by round, so that neither side keeps the same turns.
    n=${names[$(((k * 9 + round * 5) % count))]}
    for mode in all default; do
        policy=(--tier1 --lanes 1 -c)
        [ $mode = all ] && policy+=(--tier1-passes=+all)
        for group in sqlite lua; do
            [ $group = sqlite ] && args=("${S[@]}") || args=("$lua"/*.c)
            perf stat -x, -o $dir/stat.txt -r 3 -e cycles:u,instructions:u taskset -c 2 $dir/$n "${policy[@]}" "${args[@]}" > /dev/null 2>&1
            echo "$round ${n%-*} ${n##*-} $mode $group $(awk -F, '/cycles/ {c = $1} /instructions/ {i = $1} END {print c, i}' $dir/stat.txt)" >> $out/results.txt
        done
    done
done
cd /; rm -rf $dir
RUN
chmod +x $out/sample.sh
for ((r = 1; r <= rounds; r++)); do
    $L timeout -k 5 420 $out/sample.sh $out $r
done
echo done > $out.status
