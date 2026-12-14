#!/bin/bash
# mk.sh NAME...: each tree-NAME's Release build, then shifts of main.c (64 448 1024 2560) and main_unit_executable.c
# (16 32 48), each step a hold of the lock; compilers kept as compiler-NAME and compiler-NAME{s,u}SHIFT.
cd ~/buster-fast-bench/4393-claude || exit 1
export EXCLUSIVE_OWNER=claude-opus-4393 EXCLUSIVE_TITLE='#4393 link-foreign header pass: prefetch section headers' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4512
for name in "$@"; do
    status=ok
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1800 ./build.sh --config Release) > mk-$name.log 2>&1 || status=fail-build
    [ $status = ok ] && cp tree-$name/build/compiler compiler-$name
    rm -rf shifts-$name shiftu-$name
    [ $status = ok ] && { (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1800 ./build.sh shifts --config Release ../shifts-$name main.c 64 448 1024 2560) >> mk-$name.log 2>&1 || status=fail-shifts; }
    [ $status = ok ] && { (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1800 ./build.sh shifts --config Release ../shiftu-$name main_unit_executable.c 16 32 48) >> mk-$name.log 2>&1 || status=fail-shiftu; }
    if [ $status = ok ]; then
        for s in 64 448 1024 2560; do cp shifts-$name/compiler-$s compiler-${name}s$s; done
        for s in 16 32 48; do cp shiftu-$name/compiler-$s compiler-${name}u$s; done
    fi
    echo $status > mk-$name.status
done
sha256sum compiler-* > compilers.sha256
echo done > mk.status
