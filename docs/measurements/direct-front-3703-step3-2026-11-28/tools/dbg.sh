#!/bin/sh
# dbg.sh FILE [options...]: compile with head and base, print bail reasons, compare objects.
f=$1; shift
rm -f head.o base.o head.bail base.bail
BUSTER_TEST_DIRECT_BAILS=$PWD/head.bail /home/user/buster/build/compiler -c "$f" -o head.o "$@" > head.out 2>&1; hs=$?
BUSTER_TEST_DIRECT_BAILS=$PWD/base.bail /home/user/buster-base/build/compiler -c "$f" -o base.o "$@" > base.out 2>&1; bs=$?
echo "head exit $hs bail: $(cat head.bail 2>/dev/null | cut -f1)"
echo "base exit $bs bail: $(cat base.bail 2>/dev/null | cut -f1)"
cmp head.o base.o && echo "objects same"
cmp head.out base.out && echo "outputs same"
