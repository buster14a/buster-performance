#!/usr/bin/env bash
# Paired runtime A/B: radbin --rdi raddbg (one thread) with base- and head-compiled radbin, under the lock.
set -uo pipefail
W=$HOME/buster-fast-bench/5287-claude
R=$W/rt
out=$(realpath -m "$1")
mkdir -p "$out" /dev/shm/rt5287
"$W/lock.sh" timeout -k 5 900 env HOME=/dev/shm/rt5287 "$W/bin/head/wf_bench" --cpu 2 --reps "${2:-11}" --repeat 2 --sibling-max 2 -C /dev/shm/rt5287 --raw "$out/rt.raw" --pair -- \
    main "$R/radbin_base" --rdi "$R/raddbg_c0" --out:/dev/shm/rt5287/a.rdi --thread_count:1 ::: \
    head "$R/radbin_head" --rdi "$R/raddbg_c0" --out:/dev/shm/rt5287/b.rdi --thread_count:1 ::: \
    main-again "$R/radbin_base" --rdi "$R/raddbg_c0" --out:/dev/shm/rt5287/c.rdi --thread_count:1 > "$out/rt.txt" 2> "$out/rt.err"
echo "rc=$?"
tail -12 "$out/rt.txt"
