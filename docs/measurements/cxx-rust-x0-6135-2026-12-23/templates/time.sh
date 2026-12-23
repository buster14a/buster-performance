#!/bin/bash
# Times the reader prototype on the 9700X, one code placement a hold. usage: time.sh PAD [moves]
# Run from the work directory: tape/, key/ and read8/ (build.sh's output for the pads). moves: loads and stores instead.
set -euo pipefail
export LC_ALL=C
pad=$1
what=${2:-time}
: "${R:=7}" "${CPU:=2}"
out=out/read-$what-$pad.txt
echo "# before $(cat /proc/loadavg)" > "$out"
if [ "$what" = moves ]; then
    R=3
    runs=("read cold M 129,229,429" "side cold M 129,229,429" "tape cold M 129,229,429")
else
    runs=()
    for method in read side tape; do
        for mode in cold image; do
            runs+=("$method $mode A c3,20000048f,10000188e" "$method $mode B 143,243,843")
        done
    done
    runs+=("read bind-eager A c3,20000048f,10000188e" "read bind-late A c3,20000048f,10000188e")
fi
# A process finds the memory that the one before it left: whether its tables get 2 MiB pages depends on that, and with it up
# to a fifth of its first pass. So every measured run comes right after the same uncounted one, the largest.
prime()
{
    X0_EVENTS=c3 taskset -c "$CPU" read8/read-tape-p$pad time tape/$1.tape key/$1.key key/$1.headers.key cold > /dev/null
}
for ((r = 0; r < R; r++)); do
    for unit in containers regex ranges llvm json; do
        # In another order every round.
        for i in $(seq 0 $((${#runs[@]} - 1)) | shuf --random-source=<(yes "$pad $unit $r")); do
            set -- ${runs[$i]}
            prime $unit
            echo "= $unit $1 $2 $3 $pad $r"
            X0_EVENTS=$4 taskset -c "$CPU" read8/read-$1-p$pad time tape/$unit.tape key/$unit.key key/$unit.headers.key $2
        done
    done
done >> "$out"
echo "# after $(cat /proc/loadavg)" >> "$out"
