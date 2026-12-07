#!/bin/bash
# count2.sh LENGTH NAME: count.py over main and head2 at the benchmark unit's copy of import_archive_vector.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='lazy archive index' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
mkdir -p c1
for v in main head2; do
    a=$(nm -S compiler-$v | awk '$4 == "import_archive_vector" { print $1, $2 }' | sort -k2 | tail -1 | cut -d' ' -f1)
    sed "s/break \*import_archive_vector if/break *0x$a if/" count.py > c1/count-$v.py
    COUNT_LENGTH=$1 COUNT_OUT=c1/$2-$v.txt ~/buster-fast-bench/exclusive.sh timeout 400 gdb -q -batch -x c1/count-$v.py ./compiler-$v > c1/$2-$v.log 2>&1
done
echo done > c1/$2.done
