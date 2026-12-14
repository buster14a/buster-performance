#!/bin/bash
# pipeline.sh TAG ROUNDS HEAD: the optimizer's ticks a function (ir_optimize_verified_path, by trace.patch) over
# --tier1 -c of sqlite3.c, Lua and musl, default passes and --tier1-passes=+all, by compiler-t-base, compiler-t-HEAD and
# a second copy of compiler-t-base (base-again, the A/A control): ROUNDS rounds, one lock hold a round and policy,
# fresh copies on tmpfs each hold, the order rotating. pipeline-TAG/MODE-GROUP-LABEL-ROUND.ticks; summary.csv by
# summarize.py (the earlier session's): sums of the functions' median ticks by IR instruction count.
cd ~/buster-fast-bench/3445-claude-epic || exit 1
tag=$1; rounds=$2; head=$3
export EXCLUSIVE_OWNER=claude-epic-3445 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3445
L=~/buster-fast-bench/exclusive.sh
out=$PWD/pipeline-$tag; mkdir -p $out; rm -f $out.status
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
dir=/dev/shm/3445-claude-epic-pipeline-$$
mkdir -p $dir/o
cp --reflink=never $D/compiler-t-base $dir/base
cp --reflink=never $D/compiler-t-base $dir/base-again
cp --reflink=never $D/compiler-t-$head $dir/head
sync
for label in base head base-again; do (cd $dir/o && taskset -c 2 $dir/$label "${policy[@]}" "$lua"/*.c > /dev/null 2>&1; rm -f ./*.o); done
for label in "$@"; do
    for group in sqlite lua musl; do
        case $group in
            sqlite) args=("${S[@]}") ;;
            lua) args=("$lua"/*.c) ;;
            musl) args=("${M[@]}") ;;
        esac
        prefix=$out/$mode-$group-$label-$round
        (cd $dir/o && rm -f ./*.o ticks.pending && BUSTER_3445_OPTIMIZER_TRACE=$dir/o/ticks.pending taskset -c 2 $dir/$label "${policy[@]}" "${args[@]}" > /dev/null 2> "$prefix.stderr"; echo "$mode $round $label $group: $? $(ls ./*.o | wc -l) objects" >> $out/status.txt; [ $round = 1 ] && sha256sum ./*.o > "$prefix.sha"; mv ticks.pending "$prefix.ticks")
    done
done
rm -rf $dir
RUN
chmod +x $out/sample.sh
orders=('base head base-again' 'head base-again base' 'base-again base head' 'base base-again head' 'base-again head base' 'head base base-again')
for ((r = 1; r <= rounds; r++)); do
    for mode in default all; do
        $L timeout -k 5 300 $out/sample.sh $out $head $mode $r ${orders[$(((r - 1) % 6))]}
    done
done
for mode in default all; do
    for group in sqlite lua musl; do
        cmp -s $out/$mode-$group-base-1.sha $out/$mode-$group-head-1.sha && echo "$mode $group: objects identical" >> $out/objects.txt || echo "$mode $group: objects DIFFER" >> $out/objects.txt
    done
done
python3 summarize.py $out $rounds > $out/summary.csv 2> $out/summary.err
echo done > $out.status
