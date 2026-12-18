#!/bin/bash
# ship.sh STAGE: copy the staging tree to the 9700X at idle I/O priority (copies files, runs nothing timed).
set -eu
tar -C $1 -cf - . | zstd -T4 -6 -q | tailscale ssh david@benchpress \
    'mkdir -p ~/llvm-host-isa-kt && cd ~/llvm-host-isa-kt && ionice -c3 nice -n19 zstd -dc | ionice -c3 nice -n19 tar -xf - && sha256sum -c --quiet SHA256SUMS && echo staged'
