#!/bin/bash
# g2.sh DIR NAMES...: G2 for #4252 (run under exclusive.sh on the 9700X, taskset -c 2), zen5 bundle settings, in DIR:
# each named compiler's sqlite3.c plain -c user instructions (measure-compile's median of 3) in three orders (forward,
# reverse, forward); then each binary's sqlite3.c object and the tape path's bails on it.
dir=$1; shift
cd "$dir" || exit 1
K=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$K/sqlite
printf '%s  %s\n' 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" | sha256sum --check || exit 1
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
sha256sum "$@"
names=("$@")
reversed=()
for ((i=${#names[@]}-1; i>=0; i--)); do reversed+=("${names[$i]}"); done
for order in forward reverse forward; do
    list=("${names[@]}")
    [ $order = reverse ] && list=("${reversed[@]}")
    for name in "${list[@]}"; do
        out=$(taskset -c 2 ./$name measure-compile --runs 3 --instructions-baseline compile-instructions.txt -- "${options[@]}" 2>&1 | grep -o "the default compile.s median is [0-9]* user instructions" | grep -o "[0-9][0-9]*")
        echo "sqlite $order $name $out"
    done
done
for name in "$@"; do
    rm -f $name.bails
    BUSTER_TEST_TAPE_BAILS=$dir/$name.bails taskset -c 2 ./$name "${options[@]}" -o $dir/$name.o
    echo "$name exit $? bails $(cat $dir/$name.bails 2>/dev/null | wc -l) tape $(readelf -p .comment $dir/$name.o | grep -c 'buster tape')"
done
sha256sum *.o
