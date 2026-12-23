#!/bin/bash
# X0.5's timings on the 9700X, one hold of the lock a call. usage: time.sh pause PAD | split PAD | fresh PAD | pages
# Run from the work directory of X0.1 and X0.2 with budget8/ (build.sh's output for the pads) beside bin8/ and read8/.
#   pause PAD   bodies and instances apart and nested, by both methods
#   split PAD   where the dispatch slots go (front end, back end, retired), for the text stages and the reader's passes;
#               and the reader with and without fetching ahead
#   fresh PAD   the reader with tables whose memory comes on demand, and with memory that is there already
#   pages       what fresh memory costs
set -euo pipefail
export LC_ALL=C
: "${R:=7}" "${CPU:=2}"
pad=${2:-0}
[ "$pad" = 0 ] && p= || p=-p$pad
out=out/budget-$1-$pad.txt
echo "# before $(cat /proc/loadavg)" > "$out"
# Every measured run of the reader comes right after the same uncounted one (templates/time.sh says why).
prime()
{
    X0_EVENTS=c3 taskset -c "$CPU" read8/read-tape-p$pad time tape/$1.tape key/$1.key key/$1.headers.key cold > /dev/null
}
case $1 in
pause)
    for ((r = 0; r < R; r++)); do
        for unit in containers regex ranges llvm json; do
            for what in classes functions; do
                for method in read tape; do
                    for order in apart nested; do
                        echo "= $unit $what $method $order $pad $r"
                        prime $unit
                        X0_EVENTS=c3,20000048f,10000188e taskset -c "$CPU" budget8/pause-$method$p pause tape/$unit.tape key/$unit.key $what $order
                    done
                done
            done
            for order in apart nested; do
                echo "= $unit copies tape $order $pad $r"
                prime $unit
                X0_EVENTS=c3,20000048f,10000188e taskset -c "$CPU" budget8/pause-tape$p pause tape/$unit.tape key/$unit.key copies $order
            done
            echo "= $unit classes tape batch4 $pad $r"
            prime $unit
            X0_BATCH=4 X0_EVENTS=c3,20000048f,10000188e taskset -c "$CPU" budget8/pause-tape$p pause tape/$unit.tape key/$unit.key classes nested
            for level in O2 Os; do
                for what in classes functions; do
                    for order in apart nested; do
                        echo "= $unit $what read-$level $order $pad $r"
                        prime $unit
                        X0_EVENTS=c3,20000048f,10000188e taskset -c "$CPU" budget8/pause-read-$level$p pause tape/$unit.tape key/$unit.key $what $order
                    done
                done
            done
        done
    done >> "$out"
    ;;
split)
    # C: slots without ops from the front end, slots stopped by the back end, retired ops. D: cycles in which nothing
    # retired because of the oldest op, of these the ones that waited for a load, and lines of code that missed L2.
    for ((r = 0; r < R; r++)); do
        for set in C:1000001a0,100001ea0,c1 D:2d6,a2d6,164; do
            while IFS=$'\t' read -r label lang std args; do
                echo "= text $label $pad ${set%%:*} $r"
                X0_COUNT=1 X0_EVENTS=${set#*:} X0_STD=$std taskset -c "$CPU" bin8/x0-$lang$p $args
            done < runs.tsv
            # The text's processes leave the kernel without free 2 MiB pages: two uncounted runs give them back.
            prime llvm
            prime llvm
            for unit in containers regex ranges llvm json; do
                for method in read tape; do
                    echo "= $method $unit $pad ${set%%:*} $r"
                    prime $unit
                    X0_EVENTS=${set#*:} taskset -c "$CPU" read8/read-$method-p$pad time tape/$unit.tape key/$unit.key key/$unit.headers.key cold
                done
            done
        done
        for set in A:c3,20000048f,10000188e B:143,243,843; do
            for unit in containers regex ranges llvm json; do
                for arm in plain ahead; do
                    echo "= $arm $unit $pad ${set%%:*} $r"
                    prime $unit
                    X0_EVENTS=${set#*:} taskset -c "$CPU" budget8/$arm-read$p time tape/$unit.tape key/$unit.key key/$unit.headers.key cold
                done
            done
        done
    done >> "$out"
    ;;
fresh)
    for ((r = 0; r < R; r++)); do
        for unit in containers regex ranges llvm json; do
            for method in read tape; do
                for memory in ready fresh; do
                    echo "= $memory-$method $unit $pad K $r"
                    prime $unit
                    X0_EVENTS=76,243,843 taskset -c "$CPU" budget8/$memory-$method$p time tape/$unit.tape key/$unit.key key/$unit.headers.key cold
                done
            done
        done
    done >> "$out"
    ;;
pages)
    taskset -c "$CPU" budget8/pages >> "$out"
    ;;
esac
echo "# after $(cat /proc/loadavg)" >> "$out"
