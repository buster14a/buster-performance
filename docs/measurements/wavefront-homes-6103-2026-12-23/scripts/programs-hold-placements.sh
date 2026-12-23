#!/bin/bash
# hold4.sh ARMS PADS KIND:ROUNDS...: hold3.sh for several placements (a,b,c) in one hold
cd "$(dirname "$0")" || exit 1; a=$1; p=$2; shift 2; for n in ${p//,/ }; do bash ./hold3.sh "$a" $n "$@"; done
