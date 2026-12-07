#!/bin/bash
# finalchain.sh: main (8ba994fe40240647dda9af4d76b6fbef5542b29a, fm) and main with fh4.patch (fh5) built and linked at four more placements;
# fh5's linker tests; the string tables' census; then the gates: the small input over five placements, hello and many at
# two, and benchmark-foreign at two. Each step takes the lock itself.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='foreign header and symbol reports' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
rm -rf tree-fm tree-fh5 compiler-fm* compiler-fh5* mk-fm.* mk-fh5.* final.status tests-fh5.txt census.txt
./mk3.sh fm 8ba994fe40240647dda9af4d76b6fbef5542b29a
./mk3.sh fh5 8ba994fe40240647dda9af4d76b6fbef5542b29a fh4.patch
[ "$(cat mk-fm.status)" = ok ] && [ "$(cat mk-fh5.status)" = ok ] || { echo "build failed" > final.status; exit 1; }
./shiftchain.sh fm fh5
[ "$(cat shift-fm.status)" = ok ] && [ "$(cat shift-fh5.status)" = ok ] || { echo "shifts failed" > final.status; exit 1; }
for t in "test-foreign --cross-check" "test-import --cross-check" "test-link" "test-bind --cross-check" "test-dynamic --cross-check" "test-static --cross-check" "test-foreign-corpus"; do
    (cd tree-fh5 && ~/buster-fast-bench/exclusive.sh timeout -k 5 600 ./build/compiler $t > ../test-fh5.log 2>&1; echo "$t: $? $(tail -1 ../test-fh5.log | cut -c1-200)") >> tests-fh5.txt
done
~/buster-fast-bench/exclusive.sh timeout -k 5 600 python3 tables.py /usr/lib /usr/local/lib > census.txt 2>&1
./fhgate.sh g17-small inputs/small.args 1 5 fm fh5 fms64 fh5s64 fms448 fh5s448 fms1024 fh5s1024 fms2560 fh5s2560 > g17.log 2>&1
./fhgate.sh g17-hello inputs/hello.args 1 5 fm fh5 fms448 fh5s448 >> g17.log 2>&1
./fhgate.sh g17-many inputs/many.args 1 5 fm fh5 fms448 fh5s448 >> g17.log 2>&1
./bf.sh b5 3 fm fh5 fms448 fh5s448 > b5.log 2>&1
for i in small hello many; do
    echo "## $i"
    INPUT=$i ~/buster-fast-bench/exclusive.sh timeout -k 5 60 ./statin.sh '' fm fh5 2>&1 | grep -E '^==|instructions|branches|cycles'
done > stat-final.txt
echo done > final.status
