#!/usr/bin/bash
# gate-lua.sh cc|opt: main and this change on Lua's 33 files in one command, at five placements, 25 repetitions, in one hold.
umask 077
cd "$(dirname "$0")"
export d=$1 D=$PWD O=/dev/shm/6113-lua EXCLUSIVE_OWNER=claude-6113 EXCLUSIVE_TITLE='Wavefront: initializer walk (#6113), Lua' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6233
"$HOME/buster-fast-bench/exclusive.sh" timeout -k 3 150 /usr/bin/bash -c '
    x=; [ "$d" = opt ] && x=-O2
    L=$(ls "$D"/lua/src/*.c | grep -v /luac.c | tr "\n" " "); [ "$(wc -w <<<"$L")" = 33 ] || exit 2
    a="$x -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -w -c $L"
    mkdir -p "$O"; cd "$O"; cat /proc/loadavg
    for n in 0 16 32 48 1040; do
        echo "== lua p$n"
        "$D/$d/wf_bench" --cpu 2 --reps $([ "$d" = opt ] && echo 13 || echo 25) --copies 4 --copy-dir /dev/shm --raw /dev/null --pair -- main "$D/$d/main-$n" $a ::: head "$D/$d/head-$n" $a ::: main-again "$D/$d/main-$n" $a || exit 1
        [ $n = 0 ] || { echo "objects identical"; continue; }
        for b in main head; do rm -rf "$b.d"; mkdir "$b.d"; (cd "$b.d"; "$D/$d/$b-0" $a); done
        diff -r main.d head.d && echo "objects identical"
    done
    for b in main head; do echo "== lua $b counters"; taskset -c 2 perf stat -r 10 -x, -e instructions:u,branch-misses:u "$D/$d/$b-0" $a 2>&1; done
    rm -rf "$O"' > "$d/gate-lua.log" 2>&1
echo "lua $d exit $?" >> lua.txt
