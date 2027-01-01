#!/bin/bash
# differ.sh PROGRAM N CAUSE...: N statements that differ for each cause, as compare.sh names it, from two micro-ops before the first difference
cd "$(dirname "$0")"; p=$1; n=$2; shift 2
for o in "$@"; do ENGINE=$PWD ONLY="$o" timeout 90 ./pipe4 $p 6144 $n 2>/dev/null | grep -a -A2 "LEFT" | cut -c1-${W:-360}; done
