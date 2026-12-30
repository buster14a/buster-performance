#!/bin/bash
# audit-run.sh CC OPT OUTDIR
S=/tmp/claude-0/s/459211951832/scratchpad; E=/home/user/buster-performance/docs/measurements/wavefront-semantics-6202-5564-2026-12-26
TC=$(ls -d /root/.cache/buster/toolchain/*/llvm-*/bin | head -1); mkdir -p $3/build; cd $3
for name in place calls control declarations contexts records generic demand profile run values visibility forms; do $S/audit $E/$name.tsv $1 $2 $TC/clang gcc > $name.tsv 2>$name.err & done; wait
cat {place,calls,control,declarations,contexts,records,generic,demand,profile,run,values,visibility,forms}.tsv | $S/readout > summary.txt
diff $E/summary.tsv summary.txt; cat *.err | head
