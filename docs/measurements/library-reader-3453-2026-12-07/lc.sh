#!/bin/bash
# lc.sh: #3453, import_library_scalar's reach: every shared library under /usr/lib of the 9700X read by main's
# benchmark-import, sixteen a process, which reads each on both paths and says where the vector path leaves one to the
# exact path. Each process under the lock on CPU 2.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='library import census' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
L=~/buster-fast-bench/exclusive.sh
mkdir -p lc
find /usr/lib /usr/lib32 -maxdepth 3 -name '*.so*' -type f 2>/dev/null | sort > lc/candidates.txt
: > lc/libraries.txt
while read -r f; do
    [ "$(head -c 4 "$f" | od -An -tx1 | tr -d ' ')" = 7f454c46 ] && echo "$f" >> lc/libraries.txt
done < lc/candidates.txt
: > lc/census.txt
split -l 16 lc/libraries.txt lc/chunk-
for chunk in lc/chunk-*; do
    arguments=""
    while read -r f; do arguments="$arguments --library $f"; done < $chunk
    $L taskset -c 2 ./compiler-m4 benchmark-import --units 1 --functions 1 $arguments 2>&1 | awk '/runtime_import_static_pie/ { seen = 1; getline; next } seen' >> lc/census.txt
    rm -f $chunk
done
echo done > lc.done
