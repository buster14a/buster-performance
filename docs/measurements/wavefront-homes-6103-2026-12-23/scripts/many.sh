#!/bin/bash
# many.sh FROM TO FNS BIN:LEVEL... 
G=${WORK:?a directory for the programs}/gen; from=$1; to=$2; fns=$3; shift 3; mkdir -p $G/w
seq $from $to | xargs -P 4 -I{} bash $G/one.sh {} $fns "$@"
