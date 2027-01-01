cpu=$1; shift; TIMEFORMAT=%U
for k in "$@"; do printf "%s" $k; for v in none mul div addr reuse hoist thread fuse select sched; do best=99; for r in 1 2 3; do t=$( { time K=$k taskset -c $cpu ./n_$v > o.$cpu; } 2>&1 ); best=$(echo "$t $best" | awk '{print ($1<$2)?$1:$2}'); done; printf " %s=%s" $v $best; done; echo; done
