#!/bin/bash
# whole.sh TAG ROUNDS HEAD: whole compiles' user cycles and instructions (perf stat, 5 runs each) of --tier1 -c of
# sqlite3.c, Lua and musl, default passes and --tier1-passes=+all, by compiler-p-base, compiler-p-HEAD and a second copy
# of compiler-p-base (base-again, the A/A control): ROUNDS rounds, one lock hold a round and policy, fresh copies on
# tmpfs each hold, the order rotating. whole-TAG/results.txt: mode round label group cycles instructions.
cd ~/buster-fast-bench/3445-claude-epic || exit 1
tag=$1; rounds=$2; head=$3
export EXCLUSIVE_OWNER=claude-epic-3445 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3445
L=~/buster-fast-bench/exclusive.sh
out=$PWD/whole-$tag; mkdir -p $out; rm -f $out.status
cat > $out/sample.sh <<'RUN'
#!/bin/bash
set -uo pipefail
D=~/buster-fast-bench/3445-claude-epic
out=$1; head=$2; mode=$3; round=$4; shift 4
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
musl=$corpus/libc/musl
lua=$D/lua-5.4.8/src
export LC_ALL=C
policy=(--tier1 --lanes 1 -c)
[ $mode = all ] && policy+=(--tier1-passes=+all)
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$corpus/sqlite" "$corpus/sqlite/sqlite3.c")
M=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$corpus/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" -I "$corpus/musl-generated/obj/include" -I "$musl/include")
declare -A seen
for f in "$musl"/src/*/*.c "$musl"/src/*/x86_64/*.c; do
    b=${f##*/}
    if [[ -z ${seen[$b]:-} ]]; then seen[$b]=1; M+=("$f"); fi
done
dir=/dev/shm/3445-claude-epic-whole-$$
mkdir -p $dir/o
cp --reflink=never $D/compiler-p-base $dir/base
cp --reflink=never $D/compiler-p-base $dir/base-again
cp --reflink=never $D/compiler-p-$head $dir/head
sync
cd $dir/o || exit 1
for label in base head base-again; do taskset -c 2 $dir/$label "${policy[@]}" "$lua"/*.c > /dev/null 2>&1; done
for label in "$@"; do
    for group in sqlite lua musl; do
        case $group in
            sqlite) args=("${S[@]}") ;;
            lua) args=("$lua"/*.c) ;;
            musl) args=("${M[@]}") ;;
        esac
        perf stat -x, -o $dir/stat.txt -r 5 -e cycles:u,instructions:u taskset -c 2 $dir/$label "${policy[@]}" "${args[@]}" > /dev/null 2>&1
        echo "$mode $round $label $group $(awk -F, '/cycles/ {c = $1} /instructions/ {i = $1} END {print c, i}' $dir/stat.txt)" >> $out/results.txt
    done
done
cd /; rm -rf $dir
RUN
chmod +x $out/sample.sh
orders=('base head base-again' 'head base-again base' 'base-again base head' 'base base-again head' 'base-again head base' 'head base base-again')
for ((r = 1; r <= rounds; r++)); do
    for mode in default all; do
        $L timeout -k 5 420 $out/sample.sh $out $head $mode $r ${orders[$(((r - 1) % 6))]}
    done
done
echo done > $out.status
