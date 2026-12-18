#!/bin/bash
# train.sh WORK: run the IR-instrumented v3 build (build-v3i) over a training corpus that shares no
# input with the benchmarks (SQLite, the clang relink), then merge one profile for every PGO arm.
#   - 30 LLVM/Clang/LLD C++ translation units (train-cmds.txt, taken from build-v3's ninja commands)
#   - Lua 5.4.7 at -O2 and at -O0 -g, linked with the instrumented ld.lld
#   - LLD relinking lld itself (in/lld-link.tar, from build-v3): --threads=1, --threads=4, --build-id=sha1
set -u
W=$1
I=$W/build-v3i/bin
P=$W/prof
rm -rf $P; mkdir -p $P /dev/shm/train
export LLVM_PROFILE_FILE=$P/%m-%p.profraw
fail=0
cd $W/build-v3
while read -r cmd; do
    cmd=${cmd/\/usr\/bin\/clang++-23 /$I\/clang++ }
    cmd=$(echo "$cmd" | sed -E -e 's/ -Xclang -include-pch -Xclang [^ ]+ / /' -e 's/ -MD / /' -e 's/ -MT [^ ]+ / /' -e 's/ -MF [^ ]+ / /' -e 's/ -o [^ ]+ / -o \/dev\/shm\/train\/t.o /')
    eval "$cmd" || fail=1
done < $W/train-cmds.txt
L=$W/in/lua-5.4.7/src
for opt in "-O2" "-O0 -g"; do
    rm -f /dev/shm/train/*.o
    for f in $L/*.c; do
        $I/clang --target=x86_64-linux-gnu -march=x86-64 $opt -DLUA_USE_LINUX -c $f -o /dev/shm/train/$(basename $f .c).o || fail=1
    done
    $I/clang -fuse-ld=$I/ld.lld -o /dev/shm/train/lua $(ls /dev/shm/train/*.o | grep -v '/luac.o') -lm || fail=1
done
cd $W/in/lld-train
$I/ld.lld @response.txt -o /dev/shm/train/lld.out --threads=1 --build-id=none || fail=1
$I/ld.lld @response.txt -o /dev/shm/train/lld.out --threads=4 --build-id=none || fail=1
$I/ld.lld @response.txt -o /dev/shm/train/lld.out --threads=1 --build-id=sha1 || fail=1
rm -rf /dev/shm/train
llvm-profdata-23 merge -o $W/llvm.profdata $P/*.profraw || fail=1
echo "train exit $fail"
