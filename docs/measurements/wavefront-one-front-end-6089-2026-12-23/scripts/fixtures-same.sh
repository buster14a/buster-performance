#!/bin/bash
# fixtures-same.sh TREE OUT DRIVER REFERENCE [OPTION...]: every fixture of tests/wavefront with both drivers: same status, same object?
tree=$1; out=$2; a=$3; b=$4; shift 4; mkdir -p $out; export tree out a b LC_ALL=C
one() { f=$1; shift; n=$(echo ${f#$tree/tests/wavefront/} | tr / _); cd $(dirname $f); rm -f $out/$n.a.o $out/$n.b.o
  timeout 20 $a -O2 -w "$@" -c $f -o $out/$n.a.o > $out/$n.a.log 2>&1; ra=$?; timeout 20 $b -O2 -w "$@" -c $f -o $out/$n.b.o > $out/$n.b.log 2>&1; rb=$?
  if [ $ra != $rb ]; then echo "status $ra/$rb $n: $(head -c 200 $out/$n.a.log)"; elif [ $ra = 0 ] && ! cmp -s $out/$n.a.o $out/$n.b.o; then echo "object $n"; else echo "same $ra"; fi; }
export -f one
find $tree/tests/wavefront/values $tree/tests/wavefront/opt_exec -name '*.c' | sort | xargs -P 4 -I{} bash -c 'one "$@"' _ {} "$@" | sort | uniq -c | sort -rn
