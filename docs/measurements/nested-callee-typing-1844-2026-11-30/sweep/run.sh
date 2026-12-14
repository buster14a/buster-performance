#!/bin/bash
# run.sh COMPILER OUTDIR FILES... : one result file per (file, std): exit code, stdout, stderr.
compiler=$1; out=$2; shift 2
mkdir -p "$out"
for f in "$@"; do
  for std in gnu17 c23; do
    key=$(echo "$f" | tr / _)-$std
    timeout 60 "$compiler" -fsyntax-only -std=$std "$f" > "$out/$key.out" 2> "$out/$key.err"
    echo $? > "$out/$key.code"
  done
done
