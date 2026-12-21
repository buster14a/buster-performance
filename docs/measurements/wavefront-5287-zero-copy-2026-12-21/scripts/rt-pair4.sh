#!/usr/bin/env bash
# Paired runtime A/B of radbin --rdi raddbg (one thread): main, variants $3.., main again, under the lock.
set -uo pipefail
W=$HOME/buster-fast-bench/5287-claude
R=$W/rt
out=$(realpath -m "$1"); reps=$2; shift 2
mkdir -p "$out" /dev/shm/rt5287
args=(main "$R/radbin_base" --rdi "$R/raddbg_c0" --out:/dev/shm/rt5287/o-main.rdi --thread_count:1)
for v in "$@"; do args+=(::: "$v" "$R/radbin_$v" --rdi "$R/raddbg_c0" "--out:/dev/shm/rt5287/o-$v.rdi" --thread_count:1); done
args+=(::: main-again "$R/radbin_base" --rdi "$R/raddbg_c0" --out:/dev/shm/rt5287/o-again.rdi --thread_count:1)
"$W/lock.sh" timeout -k 5 1500 env HOME=/dev/shm/rt5287 "$W/bin/head/wf_bench" --cpu 2 --reps "$reps" --repeat 2 --sibling-max 2 -C /dev/shm/rt5287 --raw "$out/rt.raw" --pair -- "${args[@]}" > "$out/rt.txt" 2> "$out/rt.err"
echo "rc=$?"
tail -8 "$out/rt.txt"
