#!/bin/bash
# count6.sh ORDER...: whole clean Release builds, counted. One hold for each call.
T=/home/david/buster-fast-bench/claude-6269-times-cfc035b7e266e692
export BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=znver5
for x in "$@"; do
    cd $T/src-$x || exit 1
    [ -s /dev/shm/6269-drivers-$x ] || cp build/drivers.ninja /dev/shm/6269-drivers-$x || exit 1
    rm -rf build; mkdir -p build; cp /dev/shm/6269-drivers-$x build/drivers.ninja; sync
    perf stat -x, -o /dev/shm/6269-p -e instructions:u,instructions:k,cycles:u,cycles:k,task-clock -- sh -c 'ninja -f build/drivers.ninja > build/drivers.log 2>&1 & p=$!; ./build.sh --config Release > build/build.log 2>&1; s=$?; wait $p && exit $s' || echo "FAILED $x"
    echo "$x $(grep '^[0-9]' /dev/shm/6269-p | cut -d, -f1 | tr '\n' ' ')"
    find build/cmake -name .ninja_log -exec cp {} /dev/shm/6269-log-$x-$(date +%s) \;
done
