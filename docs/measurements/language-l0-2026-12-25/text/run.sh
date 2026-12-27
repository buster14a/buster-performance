#!/bin/bash
# One interleaved comparison per hold, with a new process for each sample.
set -euo pipefail
rounds=$1
shift
variants=("$@")
pads=(0 1056 2112 3168)
modes=(fresh steady light)
sources=(inputs/all/*.bbb)
test "${#sources[@]}" -eq 94
printf 'variant\tpad\tstate\tround\tunits\tns\tcycles\tinstructions\tbranches\tmisses\tenabled\trunning\n'
for ((r=0;r<rounds;r++)); do
    for ((a=0;a<4;a++)); do
        pad=${pads[(r+a)%4]}
        for ((m=0;m<3;m++)); do
            mode=${modes[(r+a+m)%3]}
            for ((i=0;i<${#variants[@]};i++)); do
                v=${variants[(i+r+a+m)%${#variants[@]}]}
                taskset -c 2 "bin/$v$pad" "$v" "$pad" "$mode" "$r" "${sources[@]}"
            done
        done
    done
done
