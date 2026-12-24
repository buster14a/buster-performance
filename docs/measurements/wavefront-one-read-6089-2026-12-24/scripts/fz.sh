#!/bin/bash
# fz.sh SECONDS SEED NAME: mutfuzz.py with B2's present binaries (copied) against base2's, then fzt.py on its findings. FUZZ_NEW or FUZZ_REAL as there.
S=/tmp/claude-0/s/895168080754/scratchpad; B=$S/bin/fz-$3; D=$S/fz/$3; T=${TREE:-B2}; rm -rf $B $D; mkdir -p $B $D
cp $S/bin/$T/wf-cc $S/bin/$T/wf-opt $B/; cp $S/bin/${BASE:-base2}/wf-opt $B/main-opt
python3 $S/tools/mutfuzz.py $B/wf-cc $B/wf-opt $1 $2 $D $B/main-opt > $D.out 2>&1; head -1 $D.out
python3 $S/tools/fzt.py $D $B/wf-cc $B/main-opt $B/wf-opt > $D.verdict 2>&1; head -${LINES_MAX:-14} $D.verdict | cut -c1-420
