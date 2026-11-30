#!/bin/bash
# fdiff.sh A.o B.o : functions whose size differs, and functions present in only one
join -a1 -a2 -e MISSING -o 0,1.2,2.2 <(nm -S --size-sort -t d "$1" | awk '$3 ~ /[Tt]/ {print $4, $2+0}' | sort) <(nm -S --size-sort -t d "$2" | awk '$3 ~ /[Tt]/ {print $4, $2+0}' | sort) | awk '$2 != $3'
