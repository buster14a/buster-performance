#!/bin/bash
# variants.sh BASE: the tape harness of src-BASE built with other optimization and inlining flags (each a build
# BASE-TAG). Run under the lock; stat.sh then measures them.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
base=$1
build() { tag=$1; shift; rm -f src-$base-$tag; ln -s src-$base src-$base-$tag; ./mk.sh $base-$tag "$@" | awk '{ print $5, $9 }'; size bin/tape-$base-$tag | tail -1 | awk '{ print "text", $1 }'; }
build o2 -O2
build os -Os
build it100 -mllvm -inline-threshold=100
build it50 -mllvm -inline-threshold=50
build noinl -fno-inline-functions
build it500 -mllvm -inline-threshold=500
