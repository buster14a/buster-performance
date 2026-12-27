#!/usr/bin/env bash
set -euo pipefail
cd /workspace/c2-src
root=/workspace/c2-work/initial
record=/workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27
for id in "$@"; do
    read -r unit stage < <(awk -v id="$id" '$1 == id {print $3, $4}' "$record/seeds.tsv")
    folder=$root/$id
    mkdir "$folder"
    touch "$folder/c2.hits"
    printf '%s %s\n' "$(date -u +%T)" "$id"
    bwrap --die-with-parent --unshare-net --ro-bind / / --dev /dev --proc /proc --tmpfs /tmp --tmpfs /dev/shm --overlay-src /usr/lib --overlay-src /workspace/c2-work/sysroot/usr/lib --ro-overlay /usr/lib --overlay-src /usr/include --overlay-src /workspace/c2-work/sysroot/usr/include --ro-overlay /usr/include --bind /workspace/c2-work/initial /workspace/c2-work/initial --bind /workspace/c2-src/build /workspace/c2-src/build --tmpfs /workspace/c2-inputs/raddebugger/build  --ro-bind "$root/freeze/$id.c" "/workspace/c2-src/src/buster/compiler/c_wavefront_$stage.c" --bind "$folder/c2.hits" "/workspace/c2-src/c2.hits" -- bash "/workspace/c2-work/one.bash" "$root" "$id" "$unit" "/workspace/c2-src/build" /workspace/c2-inputs
done
