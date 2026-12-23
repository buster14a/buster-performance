#!/bin/bash
# check5842.sh INPUT...: inside one hold, links every configuration of each input's first list once with no output
# there, runs the output, and records in results/check.INPUT.tsv: configuration, link status, output bytes,
# run status, SHA-256 (16 digits) of the run's output, SHA-256 (16 digits) of the linked file, and how many starts
# failed first with status 126 ("Text file busy": #5055), each tried again 20 ms later.
D=$HOME/buster-fast-bench/5842b-claude
cd $D || exit 2
printf '#define A 1\nint x = A;\n' > inputs/tiny.c
for input in "$@"; do
    mkdir -p /dev/shm/5842b-claude/$input results/check/$input
    : > results/check/$input.tsv
    while IFS=$'\t' read -r -a f; do
        name=${f[0]}; args=("${f[@]:3}"); pin=()
        [ "${f[1]}" = all ] || pin=(taskset -c "${f[1]}")
        for ((i = 0; i < ${#args[@]}; i++)); do [ "${args[i]}" = -o ] && out=${args[i + 1]}; done
        rm -f "$out"
        "${pin[@]}" "${args[@]}" > results/check/$input/$name.link.txt 2>&1; status=$?
        busy=0
        while :; do
        case $input in
            hello_*|synth*) timeout 20 "$out" ;;
            sqlite_*) timeout 20 "$out" ;;
            buster_self) timeout 20 "$out" -E inputs/tiny.c ;;
            raddbg) timeout -k 2 20 $RAD_ENV "$out" $RAD_ARGS ;;
        esac > results/check/$input/$name.run.txt 2>&1 < <(echo 'select 6*7, sqlite_version();')
        run=$?
        [ $run = 126 ] && [ $busy -lt 100 ] || break
        busy=$((busy + 1)); sleep 0.02
        done
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$name" $status "$(stat -c %s "$out")" $run "$(sha256sum < results/check/$input/$name.run.txt | cut -c1-16)" "$(sha256sum < "$out" | cut -c1-16)" $busy >> results/check/$input.tsv
        rm -f "$out"
    done < lists/$input.h1.list
    rm -rf /dev/shm/5842b-claude/$input
done
