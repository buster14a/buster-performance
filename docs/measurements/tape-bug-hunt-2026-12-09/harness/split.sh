#!/bin/bash
# split.sh batch.txt outdir : sections start with "//// name"
mkdir -p "$2"; awk -v d="$2" '/^\/\/\/\/ /{f=d"/"$2".c"; next} f{print > f}' "$1"
