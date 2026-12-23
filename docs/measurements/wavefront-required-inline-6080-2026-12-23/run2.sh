#!/bin/bash
# run.sh OUT REPS "ARM..." "PAD..." "CORPUS...": paired compiles of each corpus by bin/ARM-pPAD at each placement, and exact
# counts of the first placement. Runs under exclusive.sh. LEVEL is the optimization level (-O2), COPIES the fresh files of each build (1).
set -u
D=$(cd "$(dirname "$0")" && pwd)
out=$D/$1; reps=$2; arms=$3; pads=$4; corpora=$5; level=${LEVEL:--O2}
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
W=/dev/shm/6090-claude
mkdir -p "$out" "$W/lua"
rad=(-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"'
     -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../system/freetype2 -I../../system/libpng16
     -isystem ../../clang -isystem ../../system/x86_64-linux-gnu -isystem ../../system)
uname -r > "$out/host.txt"; cat /proc/loadavg >> "$out/host.txt"; (cd "$D" && sha256sum bin/* wf_bench run.sh) >> "$out/host.txt"
for c in $corpora; do
    dir=$D/inputs/raddebugger/build; single=1
    case $c in
        sqlite3) dir=$D; args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$sqlite" "$sqlite/sqlite3.c");;
        lua) dir=$W/lua; single=0; args=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls "$D"/inputs/lua/*.c | grep -v '/luac\.c$'));;
        raddbg) args=("${rad[@]}" ../src/raddbg/raddbg_main.c);;
        radbin) args=("${rad[@]}" ../src/radbin/radbin_main.c);;
        lnk) args=("${rad[@]}" ../src/linker/lnk.c);;
        *) echo "unknown corpus $c"; exit 2;;
    esac
    cd "$dir" || exit 1
    first=1
    for p in $pads; do
        cmd=()
        for a in $arms; do
            bin=$D/bin/${a%%=*}-p$p
            o=(); [ $single = 1 ] && o=(-o "$W/$a.o")
            [ ${#cmd[@]} = 0 ] || cmd+=(:::)
            cmd+=("$a" "$bin" "$level" "${args[@]}" "${o[@]}")
            if [ $first = 1 ]; then
                "$bin" "$level" "${args[@]}" "${o[@]}" || { echo "$c: $bin failed"; exit 1; }
                taskset -c 2 perf stat -x, -r 5 -e instructions:u,cycles:u,instructions:k,cycles:k -o "$out/$c-$a.count" -- "$bin" "$level" "${args[@]}" "${o[@]}" || exit 1
            fi
        done
        first=0
        "$D/wf_bench" --cpu 2 --reps "$reps" --copies "${COPIES:-1}" --copy-dir "$W" --raw "$out/$c-p$p.raw" --pair -- "${cmd[@]}" > "$out/$c-p$p.txt" 2>&1 ||
            { echo "$c p$p failed"; tail -3 "$out/$c-p$p.txt"; exit 1; }
    done
    echo "$c done"
done
rm -rf "$W"
