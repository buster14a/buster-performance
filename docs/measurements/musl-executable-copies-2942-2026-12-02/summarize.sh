#!/bin/bash
# Feed complete, validated phases to the original measurement's abstat reader.
set -euo pipefail
[[ $# == 5 ]]
reader=$(realpath "$1")
input=$(realpath "$2")
phase=$3
slots=$4
rounds=$5
[[ $(cat "$input/status") == 0 ]]
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
for ((slot = 0; slot < slots; ++slot)); do
    for ((round = 0; round < rounds; ++round)); do
        csv=$input/$phase-$round-$slot.csv
        [[ -s $csv ]]
        ln -s "$csv" "$scratch/$slot-$round.csv"
    done
done
cd "$scratch"
for ((a = 0; a < slots; ++a)); do
    for ((b = a + 1; b < slots; ++b)); do
        "$reader" . "$a" "$b"
    done
done
