#!/bin/bash
# setup.sh: the host's receipts, the tree at COMMIT (fetched from GitHub) and its Release build under the lock.
set -uo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $R $T
{
    date -Is
    uname -a
    grep -m1 'model name' /proc/cpuinfo
    echo "online $(cat /sys/devices/system/cpu/online)"
    echo "cpu2 governor $(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor) epp $(cat /sys/devices/system/cpu/cpu2/cpufreq/energy_performance_preference)"
    echo "thp $(cat /sys/kernel/mm/transparent_hugepage/enabled)"
    echo "perf_event_max_sample_rate $(cat /proc/sys/kernel/perf_event_max_sample_rate)"
    perf --version
    /usr/bin/clang --version | head -1
    sha256sum $SQLITE/sqlite3.c $INPUTS/speedtest1-unity.c $INPUTS/lua-5.4.8.tar.gz $RUNLIST
} > $R/host.txt 2>&1
if [ ! -x $B ]; then
    rm -rf "${TREE:?}"
    git init -q $TREE
    git -C $TREE fetch -q --depth 1 https://github.com/buster14a/buster $COMMIT
    git -C $TREE checkout -q --detach FETCH_HEAD
    (cd $TREE && $LOCK timeout -k 15 1500 bash -c 'head -1 /var/lib/buster-9700x/owner; ./build.sh --config Release') > $R/build.log 2>&1
    echo "build exit $?" >> $R/build.log
fi
git -C $TREE rev-parse HEAD > $R/buster.commit
git -C $TREE status --short | head -5 >> $R/buster.commit
sha256sum $B >> $R/host.txt
ls -l $B >> $R/host.txt
$B --version >> $R/host.txt 2>&1
echo setup-done
