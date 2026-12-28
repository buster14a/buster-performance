#!/usr/bin/env bash
# cnt.sh BIN TAG [CORPUS...]: exact instructions, modelled mispredicts and L1I misses, a batch each; `CORPUS/N` instead takes N of its units, a process each. Profiles go to cnt/TAG.CORPUS.
S=/tmp/claude-0/s/744440734721/scratchpad; export WF_SCRATCH=$S
B=$1; T=$2; shift 2
one() {
  local c=$1 o=$S/cnt/$T.${1/\//-}
  rm -f $o
  if [ "$c" = musl1336 ]; then
    local W=/dev/shm/cntw.$T; rm -rf $W; mkdir -p $W; cp -r /dev/shm/ma/* $W/
    mapfile -d '' -t FL < $S/args_rel/mF.flags; mapfile -d '' -t U < $S/args_rel/mF.units
    (cd $W && $S/sde/kit/pinkit/pin -t $S/pmu/obj-intel64/pmu.so -model 1 -o $o -- $B "${FL[@]}" "${U[@]}" > /dev/null 2>&1); rm -rf $W
  elif [[ "$c" == */* ]]; then
    python3 -I $S/tools/spmu.py run $B ${c%/*} $o each:${c#*/}
  else
    python3 -I $S/tools/spmu.py run $B $c $o batch
  fi
}
export -f one; export S B T
printf '%s\n' "$@" | xargs -P 2 -I{} bash -c 'one {}'
