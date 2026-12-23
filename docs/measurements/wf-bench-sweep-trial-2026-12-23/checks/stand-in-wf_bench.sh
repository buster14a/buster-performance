#!/bin/bash
# Stands in for wf_bench: --corpora writes samples at once, everything else is the real one under this name.
if [ "$1" != --corpora ]; then exec -a "$0" "$REAL" "$@"; fi
echo "$BENCH_WAVEFRONT_ONLY copies=$BENCH_WAVEFRONT_COPIES reps=$BENCH_WAVEFRONT_REPS flag=$BENCH_WAVEFRONT_FLAGS base=${BENCH_BASE_BINARY#$PWD/} cpu=$(taskset -pc $$ | sed 's/.*: //')" >> "$CALLS"
[ "$MODE" = fail ] && exit 7
awk -v c=$BENCH_WAVEFRONT_COPIES -v r=$((BENCH_WAVEFRONT_REPS - ${SHORT:-0})) -v slow="$([[ $BENCH_BASE_BINARY == *p2112/* && $BENCH_WAVEFRONT_ONLY == shell ]] && echo ${SLOW:-0} || echo 0)" 'BEGIN{split("main head head-again main-again",a," ");for(i=1;i<=r;i++)for(k=0;k<c;k++)for(m=1;m<=4;m++)for(s=0;s<2;s++)printf "sample round=%d slot=%d label=%s prev=x state=%s wall_ns=%d faults=0 rss_kb=0 copy=%d prev_copy=0\n",i,(k*4+m-1)*2+s,a[m],s?"self":"other",100000+((m==2||m==3)?slow:0)+k,k}' > "$BENCH_WAVEFRONT_RAW/$BENCH_WAVEFRONT_ONLY.raw"
