#!/bin/bash
# Times X0.1's front ends on the 9700X. usage: time.sh prepare | stages PAD | whole PAD | clang UNIT
# Run from the work directory, which holds corpus/, bin8/ (build.sh's output), gen/ and scripts/ (this record's text/
# and corpus/flags.sh). Each call is one hold of the machine's lock (exclusive.sh time.sh ...), except prepare.
#   stages PAD    R rounds of every unit, each a fresh process that counts its own stages, at one code placement
#   whole PAD     perf stat of whole processes that don't count their stages: user and kernel cycles, page faults, time
#   clang UNIT    clang -O0 -c and -fsyntax-only on the same files, 3 fresh processes each
set -euo pipefail
export LC_ALL=C
here=$(pwd)
export X0=$here/corpus GEN=$here/gen
. scripts/flags.sh
: "${R:=11}" "${CPU:=2}"
rad=$here/rad
resource=$(clang -print-resource-dir)/include
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite

# One line a run: label, binary's language, standard, then the arguments.
runs()
{
    local u std
    for std in 17 20 23; do
        printf 'empty%s\tcxx\tc++%s\t-nostdinc -include %s/delta-c++%s.h -c %s/empty.cpp -o /dev/null\n' $std $std "$GEN" $std "$here"
    done
    for u in $(x0_units); do
        std=$(x0_row "$u" | cut -f2)
        printf '%s\tcxx\t%s\t-nostdinc %s -include %s/delta-%s.h -c %s -o /dev/null\n' "$u" "$std" \
            "$(x0_flags "$u" | sed 's/-std=[^ ]*//; s/-nostdinc++//; s/-nostdinc//')" "$GEN" "$std" "$(x0_src "$u")"
    done
    printf 'sqlite3.c\tc\t-\t-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I%s %s/sqlite3.c -o /dev/null\n' "$sq" "$sq"
    for u in raddbg/raddbg_main.c radbin/radbin_main.c; do
        printf '%s\tc\t-\t-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH="5b0d5f6" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I%s/src -I%s/local %s -isystem %s -isystem /usr/include %s/src/%s -o /dev/null\n' \
            "$(basename $u)" "$rad" "$rad" "$(pkg-config --cflags freetype2)" "$resource" "$rad" "$u"
    done
}

busy() { echo "# $1 load $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,5p | sed 's/^/# /'; }

case $1 in
prepare)
    : > empty.cpp
    mkdir -p out
    runs > runs.tsv
    wc -l runs.tsv
    ;;
stages)
    pad=$2
    [ "$pad" = 0 ] && p= || p=-p$pad
    out=out/stages-$pad.txt
    busy before > "$out"
    for ((r = 0; r < R; r++)); do
        # A: mispredicts, op-cache misses, L1I misses. B: demand fills from L2, L3 and memory.
        for set in A:c3,20000048f,10000188e B:143,243,843; do
            while IFS=$'\t' read -r label lang std args; do
                echo "= $label $pad ${set%%:*} $r"
                X0_COUNT=1 X0_EVENTS=${set#*:} X0_STD=$std taskset -c "$CPU" bin8/x0-$lang$p $args
            done < runs.tsv >> "$out"
        done
    done
    busy after >> "$out"
    ;;
whole)
    pad=$2
    [ "$pad" = 0 ] && p= || p=-p$pad
    out=out/whole-$pad.txt
    busy before > "$out"
    while IFS=$'\t' read -r label lang std args; do
        echo "= $label"
        X0_STD=$std taskset -c "$CPU" perf stat -x, -r "$R" -e cycles:u,cycles:k,instructions:u,instructions:k,page-faults,duration_time bin8/x0-$lang$p $args 2>&1 > /dev/null
    done < runs.tsv >> "$out"
    busy after >> "$out"
    ;;
clang)
    u=$2
    out=out/clang-$u.txt
    busy before > "$out"
    for mode in "-O0 -c -o /dev/shm/x0-$$.o" -fsyntax-only; do
        echo "= $u ${mode%% *}"
        taskset -c "$CPU" perf stat -x, -r 3 -e cycles:u,cycles:k,instructions:u,page-faults,duration_time clang++ $(x0_flags "$u") -w $mode "$(x0_src "$u")" 2>&1 > /dev/null
    done >> "$out"
    rm -f /dev/shm/x0-$$.o
    busy after >> "$out"
    ;;
esac
