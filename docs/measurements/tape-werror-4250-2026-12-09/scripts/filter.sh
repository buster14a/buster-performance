#!/bin/bash
# The lines of list $2 whose compile by $1 exits 0, their numbers on stdout.
n=0
while IFS= read -r line; do
  n=$((n+1))
  IFS=$'\t' read -r -a f <<< "$line"
  (cd "${f[0]}" && "$1" "${f[@]:1}" > /dev/null 2>&1) && echo $n
done < "$2"
