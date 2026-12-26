#!/bin/bash
# cgall.sh DRIVER DIR [NAME=VALUE...]: the four programs from DRIVER, and their executed instructions, loads and stores, into DIR
set -u; S=/tmp/claude-0/s/038137940478/scratchpad; drv=$1; d=$2; shift 2; mkdir -p "$d"; cd "$S/step0"
env "$@" ./build.sh "$drv" "$d" || exit 1
printf '%s\n' link st rad lua.arithmetic lua.calls lua.closures lua.strings lua.tables | xargs -P 3 -I{} nice ./cg.sh "$d" {} 1
