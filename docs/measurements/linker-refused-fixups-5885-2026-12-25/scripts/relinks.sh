#!/bin/bash
# relinks.sh OUT SECONDS SEED INPUT:EDIT...
set -eu
here=$HOME/buster-fast-bench; me=$here/claude-5885-hpc; out=$1; shift; s=$1; seed=$2; shift 2
$me/relinks $here/claude-5885-linker-d243f0d1b117408e $here/linker-inputs/f5cf1c344517031c "$s" "$seed" "$@" > $me/$out.txt
