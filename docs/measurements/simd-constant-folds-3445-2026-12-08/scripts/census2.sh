#!/bin/bash
# census2.sh COMMIT: a tree at COMMIT with both census patches, built Release under the lock; then -c --tier1 of
# sqlite3.c, Lua and musl, and --tier1-passes=+all of each, with the vector folds and the scalar floating folds counted
# (census-2/census-INPUT.bin and float-INPUT.bin, census-2/census.txt).
set -uo pipefail
D=~/buster-fast-bench/3445-claude-epic
mkdir -p $D && cd $D || exit 1
export EXCLUSIVE_OWNER=claude-epic-3445 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3445
L=~/buster-fast-bench/exclusive.sh
rm -f census2.status
{
    if [ ! -d tree-c2 ]; then git clone -q --shared base tree-c2 || exit 1; fi
    git -C tree-c2 fetch -q origin && git -C tree-c2 checkout -q -- . && git -C tree-c2 checkout -q --detach "$1" || exit 1
    python3 census_patch.py tree-c2 || exit 1
    python3 census2_patch.py tree-c2 || exit 1
    (cd tree-c2 && $L timeout -k 5 560 ./build.sh --config Release) || exit 1
    cp tree-c2/build/compiler compiler-census2 && sha256sum compiler-census2 > compiler-census2.sha256
    cat > census2-run.sh <<'RUN'
#!/bin/bash
D=~/buster-fast-bench/3445-claude-epic
cd $D || exit 1
out=$D/census-2; rm -rf "$out"; mkdir -p "$out"
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$corpus/sqlite
musl=$corpus/libc/musl
lua=$D/lua-5.4.8/src
export LC_ALL=C
files=()
declare -A seen
for f in "$musl"/src/*/*.c "$musl"/src/*/x86_64/*.c; do
    b=${f##*/}
    if [[ -z ${seen[$b]:-} ]]; then seen[$b]=1; files+=("$f"); fi
done
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" "$sqlite/sqlite3.c")
M=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$corpus/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" -I "$corpus/musl-generated/obj/include" -I "$musl/include")
work=/dev/shm/claude-epic-3445-census
rm -rf "$work"; mkdir -p "$work"
c=$D/compiler-census2
for passes in tier1 all; do
    [ $passes = all ] && opt=(--tier1 --tier1-passes=+all) || opt=(--tier1)
    for input in sqlite lua musl; do
        o=$work/$input-$passes; mkdir -p "$o"
        export BUSTER_SIMD_FOLD_CENSUS=$out/census-$input-$passes.bin
        export BUSTER_FLOAT_FOLD_CENSUS=$out/float-$input-$passes.bin
        case $input in
            sqlite) (cd "$o" && "$c" -c "${opt[@]}" "${S[@]}" -o sqlite3.o > /dev/null 2>> "$out/stderr.txt") ;;
            lua) (cd "$o" && "$c" -c "${opt[@]}" "$lua"/*.c > /dev/null 2>> "$out/stderr.txt") ;;
            musl) (cd "$o" && "$c" -c "${opt[@]}" "${M[@]}" "${files[@]}" > /dev/null 2>> "$out/stderr.txt") ;;
        esac
        echo "$input $passes: $? $(ls "$o" | wc -l) objects" >> "$out/status.txt"
    done
done
rm -rf "$work"
python3 census_read.py "$out"/census-*.bin > "$out/census.txt" 2>&1
python3 census2_read.py "$out"/float-*.bin >> "$out/census.txt" 2>&1
RUN
    chmod +x census2-run.sh
    $L timeout -k 5 540 ./census2-run.sh || exit 1
} > census2.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > census2.status || echo "failure $status" > census2.status
