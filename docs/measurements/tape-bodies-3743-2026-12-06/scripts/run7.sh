#!/bin/bash
# run7.sh BASE STUDY TAG: the bodies study's measurements of sqlite3.c and the RAD Debugger's five units by the tape
# path with the instrument whose merge walks its records in step (study3), in seven rounds. A round is one short
# hold of the 9700X's lock: a few seconds of short processes, each its own measurement (the lock had some twenty
# waiters and a hold came every ten minutes or so, so the series is grouped to wait seven times, not seventy). A
# round writes the busiest processes and the load before and after itself, inside its hold; only one round waits
# for the lock at a time. The first round bakes STUDY.link into STUDY.
#   traces   BUSTER_STUDY's event traces on one thread (CPU 3), 5 or 7 of each mode
#   timing   whole processes on CPU 3 under perf stat -r 10: BASE, STUDY with the study off, STUDY's modes
#   pairs    two compiles at once on one core's two threads (CPUs 3 and 11) and on two cores (3 and 4), BASE's
#            --tape-pipe on the same CPUs, and marks' traces beside a compile on the core's other thread
#   groups   two, four and eight walkers at once (own:K:N), a core each, and four on two cores' four threads
set -u
BASE=$1; STUDY=$2; tag=$3
D=/dev/shm/3743-claude-bodies
L=$HOME/buster-fast-bench/3743-claude-bodies/logs
SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
KIT=$D/radkit/raddebugger-tape-5b0d5f6
O=$D/o/$tag; T=$L/traces-$tag; mkdir -p $O $T
cat > $O/lib.sh <<'EOF'
busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
row() { awk -v l="$1" -v s="$2" -v st="$3" '/cycles:u/{cu=$1} /cycles:k/{ck=$1} /instructions:u/{iu=$1} /branch-misses/{bm=$1} /task-clock/{tc=$1} /page-faults/{pf=$1} /context-switches/{cs=$1} /elapsed/{el=$1; pm=$3} END{printf "%-46s wall %8.3f ms (+-%s) task %7.2f ms  user %s  kernel %s  instr %s  miss %s  faults %s  cs %s  status %s obj %s\n", l, el*1000, pm, tc, cu, ck, iu, bm, pf, cs, st, s}'; }
EV=cycles:u,cycles:k,instructions:u,branch-misses:u,task-clock,page-faults,context-switches
stat1() { # stat1 LABEL CPUS MODE COMPILER RUNS ARGS...
    local label=$1 cpus=$2 mode=$3 C=$4 runs=$5 st=0 sha=none; shift 5
    rm -f $O/a.o
    for i in 1 2 3; do BUSTER_STUDY=$mode taskset -c $cpus $C "$@" -o $O/a.o; st=$?; done
    [ -f $O/a.o ] && sha=$(sha256sum < $O/a.o | cut -c1-12)
    BUSTER_STUDY=$mode taskset -c $cpus perf stat -e $EV -r $runs $C "$@" -o $O/a.o 2>&1 | row "$label" "$sha" "$st"
}
traces() { # traces NAME MODE REPS ARGS...
    local name=$1 mode=$2 reps=$3; shift 3
    for i in 1 2 3; do BUSTER_STUDY=$mode taskset -c 3 $STUDY "$@" -o $O/a.o; done
    for i in $(seq $reps); do BUSTER_STUDY=$mode BUSTER_STUDY_EVENT=cycles BUSTER_STUDY_OUT=$T/$name.${mode//:/-}.cycles.$i.bin taskset -c 3 $STUDY "$@" -o $O/a.o; done
    echo "trace $name $mode x$reps: $(ls $T/$name.${mode//:/-}.cycles.*.bin | wc -l) files, status $?"
}
group() { # group LABEL N CPU...: STUDY's own:K:N for K in 0..N-1 at once, the K-th on the K-th CPU
    local label=$1 n=$2; shift 2
    local cpus=("${@:1:$n}"); shift $n
    for k in $(seq 0 $((n - 1))); do BUSTER_STUDY=own:$k:$n taskset -c ${cpus[$k]} $STUDY "$@" -o $O/g$k.o; done
    for k in $(seq 0 $((n - 1))); do
        ( BUSTER_STUDY=own:$k:$n taskset -c ${cpus[$k]} perf stat -e $EV -r 10 $STUDY "$@" -o $O/g$k.o 2>&1 | row "$label: own:$k:$n on ${cpus[$k]}" - - ) &
    done
    wait
}
pair2() { # pair2 LABEL CPUA CPUB MODEA MODEB RUNS ARGS...: STUDY twice at once, a compile a CPU
    local label=$1 a=$2 b=$3 ma=$4 mb=$5 runs=$6; shift 6
    for i in 1 2 3; do BUSTER_STUDY=$ma taskset -c $a $STUDY "$@" -o $O/a.o; BUSTER_STUDY=$mb taskset -c $b $STUDY "$@" -o $O/b.o; done
    ( BUSTER_STUDY=$ma taskset -c $a perf stat -e $EV -r $runs $STUDY "$@" -o $O/a.o 2>&1 | row "$label: $ma on $a" - - ) &
    ( BUSTER_STUDY=$mb taskset -c $b perf stat -e $EV -r $runs $STUDY "$@" -o $O/b.o 2>&1 | row "$label: $mb on $b" - - ) &
    wait
}
beside() { # beside NAME CPUB REPS ARGS...: marks' traces on CPU 3 while the same compile loops on CPUB
    local name=$1 b=$2 reps=$3; shift 3
    for i in 1 2 3; do BUSTER_STUDY=marks taskset -c 3 $STUDY "$@" -o $O/a.o; done
    ( for i in $(seq $((reps * 3))); do BUSTER_STUDY=marks taskset -c $b $STUDY "$@" -o $O/b.o; done ) &
    for i in $(seq $reps); do BUSTER_STUDY=marks BUSTER_STUDY_EVENT=cycles BUSTER_STUDY_OUT=$T/$name.marks-beside$b.cycles.$i.bin taskset -c 3 $STUDY "$@" -o $O/a.o; done
    wait
    echo "trace $name marks beside $b x$reps"
}
sq=(--tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c)
source $KIT/options.sh
RAD=$KIT/raddebugger/build
EOF
export BASE STUDY O T SQ KIT
round() { # round NAME SCRIPT: SCRIPT under the lock, with the library, the holder's surroundings written
    local name=$1 script=$2
    echo "== $(date -u +%FT%TZ) round $name waits"
    EXCLUSIVE_OWNER=claude-bodies-3743 EXCLUSIVE_TITLE='tape path: function bodies on more than one thread (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 \
        ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c 'source $O/lib.sh; start=$(date +%s.%N); echo "== $(date -u +%FT%TZ) round '"$name"' holds"; echo "   busy before: $(busy)"; '"$script"'; echo "   busy after:  $(busy)"; echo "   held $(echo "$(date +%s.%N) - $start" | awk "{print \$1 - \$3}") s"'
}
echo "== $(date -u +%FT%TZ) base $BASE study $STUDY"; cat /proc/loadavg; uname -r
cat /sys/devices/system/cpu/smt/active /sys/devices/system/cpu/cpu3/topology/thread_siblings_list
sha256sum $BASE $STUDY* | cut -c1-16

timing=(off marks skip skipscalar defer:1 defer:0 deferkeyed:1 deferkeyed:0 deferkeyed:0:x:1 own:0:2 own:1:2 own:0:4)
sqt() { # the words of one sqlite3 timing pass, its modes turned by $1
    local turn=$1
    local rotated=("${timing[@]:$turn}" "${timing[@]:0:$turn}")
    echo 'cd $SQ; stat1 "sqlite3 base" 3 off $BASE 10 "${sq[@]}"; for m in '"${rotated[*]}"'; do stat1 "sqlite3 study $m" 3 $m $STUDY 10 "${sq[@]}"; done; stat1 "sqlite3 base (end)" 3 off $BASE 10 "${sq[@]}"'
}
pairs='cd $SQ; stat1 "sqlite3 base piped (3,11)" 3,11 off $BASE 10 "${sq[@]}" --tape-pipe; stat1 "sqlite3 base piped (3,4)" 3,4 off $BASE 10 "${sq[@]}" --tape-pipe; stat1 "sqlite3 base one thread (3)" 3 off $BASE 10 "${sq[@]}"; pair2 "sqlite3 two at once (3,11)" 3 11 off off 10 "${sq[@]}"; pair2 "sqlite3 two at once (3,4)" 3 4 off off 10 "${sq[@]}"; pair2 "sqlite3 halves (3,11)" 3 11 own:0:2 own:1:2 10 "${sq[@]}"; pair2 "sqlite3 walkers (3,11)" 3 11 skip skip 10 "${sq[@]}"; beside sqlite3 11 7 "${sq[@]}"'
groups='cd $SQ; group "sqlite3 two walkers, two cores" 2 3 4 "${sq[@]}"; group "sqlite3 four walkers, four cores" 4 3 4 5 6 "${sq[@]}"; group "sqlite3 four walkers, two cores" 4 3 11 4 12 "${sq[@]}"; group "sqlite3 eight walkers, eight cores" 8 0 1 2 3 4 5 6 7 "${sq[@]}"'
gui='cd $RAD; a=("${rad_flags[@]}" ../src/raddbg/raddbg_main.c); stat1 "raddbg_main base" 3 off $BASE 10 "${a[@]}"; for m in off skip defer:0 deferkeyed:0 deferkeyed:0:x:1 own:0:2 own:0:4; do stat1 "raddbg_main study $m" 3 $m $STUDY 10 "${a[@]}"; done; stat1 "raddbg_main base piped (3,11)" 3,11 off $BASE 10 "${a[@]}" --tape-pipe; stat1 "raddbg_main base piped (3,4)" 3,4 off $BASE 10 "${a[@]}" --tape-pipe; pair2 "raddbg_main two at once (3,11)" 3 11 off off 10 "${a[@]}"'

round "bake and sqlite3 traces" 'cd $(dirname $STUDY); if [ -f $STUDY.link ]; then $STUDY.link bake-tables $STUDY.partial --stage-pie; echo "bake status $?"; if [ -f $STUDY.partial ]; then mv $STUDY.partial $STUDY; else cp $STUDY.link $STUDY; fi; chmod +x $STUDY; rm -f $STUDY.link; fi; sha256sum $BASE $STUDY | cut -c1-16; cd $SQ; traces sqlite3 marks 7 "${sq[@]}"; traces sqlite3 skip 5 "${sq[@]}"; traces sqlite3 defer:1 5 "${sq[@]}"; traces sqlite3 defer:0 5 "${sq[@]}"; traces sqlite3 deferkeyed:1 5 "${sq[@]}"; traces sqlite3 deferkeyed:0 7 "${sq[@]}"; traces sqlite3 deferkeyed:0:x:1 7 "${sq[@]}"; traces sqlite3 deferkeyed:64:x:1 5 "${sq[@]}"'

round "RAD traces" 'cd $RAD; for u in "${rad_units[@]}"; do n=$(basename $u); traces $n marks 7 "${rad_flags[@]}" ../src/$u.c; traces $n skip 5 "${rad_flags[@]}" ../src/$u.c; traces $n deferkeyed:0 5 "${rad_flags[@]}" ../src/$u.c; traces $n deferkeyed:0:x:1 5 "${rad_flags[@]}" ../src/$u.c; done'

round "sqlite3 timing and pairs 1" "$(sqt 0); $pairs"
round "sqlite3 timing, pairs and groups 2" "$(sqt 4); $pairs; $groups"
round "raddbg_main 1" "$gui; "'group "raddbg_main two walkers, two cores" 2 3 4 "${a[@]}"; group "raddbg_main four walkers, four cores" 4 3 4 5 6 "${a[@]}"'
round "RAD four, sqlite3 timing and groups 3" 'cd $RAD; for u in metagen/metagen_main raddbg_server/raddbg_server_main radbin/radbin_main linker/lnk; do n=$(basename $u); a=("${rad_flags[@]}" ../src/$u.c); stat1 "$n base" 3 off $BASE 10 "${a[@]}"; for m in skip deferkeyed:0:x:1; do stat1 "$n study $m" 3 $m $STUDY 10 "${a[@]}"; done; stat1 "$n base piped (3,11)" 3,11 off $BASE 10 "${a[@]}" --tape-pipe; stat1 "$n base piped (3,4)" 3,4 off $BASE 10 "${a[@]}" --tape-pipe; done; '"$(sqt 8); $groups"
round "raddbg_main 2" "$gui"

rm -rf $O
echo "== $(date -u +%FT%TZ) done"; cat /proc/loadavg
