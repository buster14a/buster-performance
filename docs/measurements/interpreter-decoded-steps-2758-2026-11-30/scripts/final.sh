#!/bin/bash
# The final measurements: each form's CPU of 00040.c (forms.sh) for base and head6 of each build, then measure.sh.
S=${SCRATCH:?set SCRATCH to a work directory}
mkdir -p $S/measure
for san in release msan asan tsan; do
  for v in base head6; do
    $S/forms.sh $S/bin/$v-$san final-$v-$san $S/c-testsuite/tests/single-exec/00040.c >> $S/measure/forms.txt
  done
done
ROUNDS_SOLO=3 ROUNDS_CMD=3 $S/measure.sh release msan asan
ROUNDS_SOLO=2 ROUNDS_CMD=2 $S/measure.sh tsan
echo done > $S/measure/final.done
