#!/bin/bash
# runall.sh DIR [flags...] : run th.sh on every .c in DIR (4 at a time), print non-ok lines and a summary
dir=$1; shift
ls $dir/*.c | xargs -P 2 -I{} ../th.sh {} "$@" > $dir.results 2>&1
grep -c . $dir.results
grep -v -E " ok(\(says-same\))? +(run-same)? *(bail=.*)?$" $dir.results | sort
