#!/usr/bin/env bash
# Container side: flags.sh NAME=FLAGS...: the shipped driver of the scratch tree `best` with extra flags, into out/flags/NAME.
set -u
export O=/home/user/buster/build/ceiling/out/flags B=/tmp/claude-0/s/544133633855/scratchpad/best; mkdir -p $O
one() {
  n=${1%%=*}; f=${1#*=}; [ -s $O/$n ] && exit 0
  clang ${BASEOPT:--O3} -march=znver5 -fno-strict-aliasing -w -mllvm -enable-ipra $f -I$B/src -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start $B/tools/wavefront/wf_cc.c -o $O/$n 2> $O/$n.err || { echo "$n failed: $(grep -m1 -E 'error|Unknown|unknown' $O/$n.err)"; rm -f $O/$n; }
}
export -f one
printf '%s\0' "$@" | xargs -0 -P 4 -I{} bash -c 'one "$1"' _ {}
ls $O | grep -v err | tr '\n' ' '
