#!/bin/bash
# The formatter change's local checks: address, memory, then the vector Release build.
cd /home/user/work/next || exit 1
V=/home/user/work/dis/verify
tests() {
    for t in "test-x86-disassembler" "test-x86-intrinsics" "test-assembly-output" "test-assembler" "test-x86-encoder"; do
        n=$(echo "$t" | tr ' ' '_')
        ./build/compiler $t > $V/$1-$n.log 2>&1; echo "$1 $t: $?" >> $V/status
    done
}
BUSTER_SANITIZER=address ./build.sh > $V/build-address.log 2>&1; echo "address build: $?" >> $V/status
tests address
BUSTER_SANITIZER=memory ./build.sh > $V/build-memory.log 2>&1; echo "memory build: $?" >> $V/status
tests memory
BUSTER_HOST_ARCH=vector BUSTER_DEBUG_INFO=0 ./build.sh --config Release > $V/build-vector.log 2>&1; echo "vector release build: $?" >> $V/status
echo done >> $V/status
