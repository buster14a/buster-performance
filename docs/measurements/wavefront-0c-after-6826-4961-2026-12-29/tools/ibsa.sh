#!/bin/bash
# ibsa.sh OUTDIR BIN SECONDS PERIOD CORPUS...: sampled loads and stores with their data addresses, as tools/ibsa writes them
D=/dev/shm/claude-wf0c-next; o=$D/$1; b=$2; n=$3; P=$4; shift 4; mkdir -p $o; cd $D/out; export COLD_NO_COUNTERS=1; T=$D/prof/ibsa.data; [ -x $D/tools/ibsa ] || gcc -O2 $D/tools/ibsa.c -o $D/tools/ibsa
for c in "$@"; do f=${c//:/_}
 perf record -q -e ibs_op/cnt_ctl=1,swfilt=1/u -c $P --raw-samples -o $T -- $D/tools/cold $D/args $n 100000 2 $c B=$D/bin/$b > $o/$f.runs 2> $o/$f.err; $D/tools/ibsa $T > $o/$f.bin 2>> $o/x.log; rm -f $T
done
cat $o/x.log; cat $o/*.err | head -5; ls -la $o; cat /proc/sys/kernel/perf_event_max_sample_rate
