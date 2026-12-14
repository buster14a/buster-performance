#!/usr/bin/env bash
set -euo pipefail
src=$(cd "$(dirname "$0")" && pwd)
: "${BASE:?}" "${HEAD_COMPILER:?}" "${CLANG:?}" "${GIT_SRC:?Git 2.47.1 source}" "${GNULIB_DIR:?pinned gnulib lib/ directory}" "${BUSTER_FROZEN_CORPUS:?}" "${BUSTER_REPO:?}" "${OUTPUT_DIR:?}"
mkdir -p "$OUTPUT_DIR"; cd "$OUTPUT_DIR"; export INPUTS="$PWD"
cp "$src"/{config.h,control.c,divisors.h} .
bash "$src/extract-git.sh" "$GIT_SRC/base85.c" git-kernel.c
git -C "$BUSTER_REPO" ls-tree -r --full-tree a86d7d8aaef9a7c14763f084865cd48491c21cd7 | awk '$2=="blob" {print $3}' | LC_ALL=C sort -u >oid-list.txt
head -4096 oid-list.txt | python3 -c 'import sys; sys.stdout.buffer.write(bytes.fromhex(sys.stdin.read()))' >oids.bin
"$CLANG" -O2 "$src/generate.c" -o generate; ./generate > generated.c
for f in umaxtostr.c anytostr.c inttostr.h intprops.h intprops-internal.h; do cp "$GNULIB_DIR/$f" "$f"; done
sha256sum -c "$src/inputs.sha256"
"$CLANG" -O2 -c "$src/number-driver.c" -o decimal-driver.o
"$CLANG" -O2 -DSQLITE_CLIENT=1 -I"$BUSTER_FROZEN_CORPUS/sqlite" -c "$src/number-driver.c" -o sqlite-driver.o
for n in git control; do "$CLANG" -O2 -c "$src/$n-driver.c" -o "$n-driver.o"; done
"$CLANG" -O2 -c "$src/oracle.c" -o generated-driver.o
for side in base head; do
    bin=$BASE; [[ $side != head ]] || bin=$HEAD_COMPILER
    for n in decimal git sqlite control generated; do
        bash "$src/workload.sh" "$bin" "$n" "$PWD/$n-$side.o"
        readelf -p .comment "$n-$side.o" | grep -Fq 'buster tape'
        "$CLANG" -no-pie "$n-driver.o" "$n-$side.o" -lm -ldl -lpthread -o "$n-$side"
        args=(); [[ $n != git ]] || args=(oids.bin)
        "./$n-$side" "${args[@]}" > "$n-$side.output"
    done
done
for n in decimal git sqlite control generated; do cmp "$n-base.output" "$n-head.output"; cat "$n-head.output"; done
cmp control-base.o control-head.o
bash "$src/objects.sh" >observed.tsv
if test -f "$src/objects.tsv"; then cmp "$src/objects.tsv" observed.tsv; fi
