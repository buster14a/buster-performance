#!/bin/bash
# gaps.sh ARM SEEDS [NAME=VALUE...]: ARM's four programs from the prototype with these settings, once for each seed of gaps and dummy stores, into bench/gaps/ARM.PROGRAM.SEED
set -eu; cd "$(dirname "$0")"; arm=$1; seeds=$2; shift 2; mkdir -p bench/gaps
for s in $seeds; do
    d=$(mktemp -d /dev/shm/gaps.XXXX); env WF_PROTO_GAPS=$s WF_PROTO_STORES=$s "$@" LINK=0 ./build.sh $PWD/opt-count6 $d
    clang -no-pie $d/link.o blake/blake3*unix.o -o bench/gaps/$arm.link.$s -lpthread -lm -lrt -ldl; clang -no-pie $d/rad.o -o bench/gaps/$arm.rad.$s -lpthread -lm -lrt -ldl
    clang -no-pie $d/sqlite3.o $d/speedtest1.o -o bench/gaps/$arm.st.$s -lm; clang -no-pie $d/lua_*.o -o bench/gaps/$arm.lua.$s -lm -ldl; rm -rf $d
done
