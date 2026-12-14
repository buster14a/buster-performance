#!/bin/bash
# chain6.sh: main with fh6.patch (fh6: the header pass returns a flag and writes its report only when it fails) built
# and linked at four more placements, its linker tests, then the gates against main (fm) as finalchain.sh ran them.
# Waits for finalchain.sh first. Each step takes the lock itself.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='foreign header and symbol reports' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
until [ -e final.status ]; do sleep 15; done
rm -rf tree-fh6 compiler-fh6* mk-fh6.* chain6.status tests-fh6.txt
./mk3.sh fh6 8ba994fe40240647dda9af4d76b6fbef5542b29a fh6.patch
[ "$(cat mk-fh6.status)" = ok ] || { echo "build failed" > chain6.status; exit 1; }
./shiftchain.sh fh6
[ "$(cat shift-fh6.status)" = ok ] || { echo "shifts failed" > chain6.status; exit 1; }
./fhgate.sh g18-small inputs/small.args 1 5 fm fh6 fms64 fh6s64 fms448 fh6s448 fms1024 fh6s1024 fms2560 fh6s2560 > g18.log 2>&1
echo gate-small > chain6.status
for t in "test-foreign --cross-check" "test-import --cross-check" "test-link" "test-bind --cross-check" "test-dynamic --cross-check" "test-static --cross-check" "test-foreign-corpus"; do
    (cd tree-fh6 && ~/buster-fast-bench/exclusive.sh timeout -k 5 600 ./build/compiler $t > ../test-fh6.log 2>&1; echo "$t: $? $(tail -1 ../test-fh6.log | cut -c1-200)") >> tests-fh6.txt
done
./fhgate.sh g18-hello inputs/hello.args 1 5 fm fh6 fms448 fh6s448 >> g18.log 2>&1
./fhgate.sh g18-many inputs/many.args 1 5 fm fh6 fms448 fh6s448 >> g18.log 2>&1
./bf.sh b6 3 fm fh6 fms448 fh6s448 > b6.log 2>&1
for i in small hello many; do
    echo "## $i"
    INPUT=$i ~/buster-fast-bench/exclusive.sh timeout -k 5 60 ./statin.sh '' fm fh6 2>&1 | grep -E '^==|instructions|branches|cycles'
done > stat-fh6.txt
echo done > chain6.status
