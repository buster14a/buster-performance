#!/bin/bash
# Links each configuration of the given lists once (inside the caller's hold), keeping its messages, then runs the
# output's check command. One TSV line per configuration in results/check/LIST.tsv:
# config, link status, link seconds, output bytes, run status, sha256 of the run's standard output.
# Then it times each list of the group (scripts/time-one.sh), with the list's rounds, pauses and time cap, so that a
# group's check and timing take one hold of at most a few minutes.
D=$HOME/buster-fast-bench/linkers-claude
cd $D
mkdir -p results/check
printf '#define A 1\nint x = A;\n' > results/check/tiny.c
for list in "$@"; do
    input=${list%.*}
    mkdir -p /dev/shm/linkers-claude/$input results/check/$list
    : > results/check/$list.tsv
    while IFS= read -r line; do
        [ -z "$line" ] && continue
        IFS=$'\t' read -r -a f <<< "$line"
        name=${f[0]}
        args=("${f[@]:3}")
        args=("${args[@]//\{AB\}/a}")
        start=$(date +%s.%N)
        if [ "${f[1]}" = all ]; then
            "${args[@]}" > results/check/$list/$name.link.txt 2>&1
        else
            taskset -c "${f[1]}" "${args[@]}" > results/check/$list/$name.link.txt 2>&1
        fi
        status=$?
        end=$(date +%s.%N)
        out=$(printf '%s\n' "${args[@]}" | grep -m1 -E '^/dev/shm/linkers-claude/.*\.(out|exe)$|^/OUT:' | sed 's|^/OUT:||')
        size=$(stat -c %s "$out" 2>/dev/null || echo -)
        run=-
        sha=-
        if [ $status = 0 ] && [ -f "$out" ]; then
            case $input in
                hello_*) timeout 20 "$out" > results/check/$list/$name.run.txt 2>&1; run=$? ;;
                sqlite_*) echo 'select 6*7, sqlite_version();' | timeout 20 "$out" > results/check/$list/$name.run.txt 2>&1; run=$? ;;
                synth_o|synth_g|synth_static|edit_synth_g|synthcpp_*|edit_synthcpp_g) timeout 20 "$out" > results/check/$list/$name.run.txt 2>&1; run=$? ;;
                buster_self) timeout 20 "$out" -E results/check/tiny.c > results/check/$list/$name.run.txt 2>&1; run=$? ;;
                *) : > results/check/$list/$name.run.txt ;;
            esac
            sha=$(sha256sum < results/check/$list/$name.run.txt | cut -c1-16)
        fi
        [ -f "${out%.*}.pdb" ] && stat -c %s "${out%.*}.pdb" > results/check/$list/$name.pdb_bytes
        rm -rf "$out" "${out%.*}.pdb" "${out%.*}.rdi" "$out".bald-cache.d /dev/shm/linkers-claude/$input/*.bald-cache.d
        printf '%s\t%s\t%.3f\t%s\t%s\t%s\n' "$name" "$status" "$(awk "BEGIN{print $end - $start}")" "$size" "$run" "$sha" >> results/check/$list.tsv
    done < scripts/lists/$list.list
done
params() {
    case $1 in
        synthcpp_g.one*) echo "1 8 500 100" ;;
        edit_synthcpp_g.one*) echo "2 8 500 100" ;;
        hello_*) echo "3 41 20 40" ;;
        sqlite_*) echo "2 21 50 50" ;;
        synth_o.*|synth_static.*|synth_g.*) echo "1 11 200 95" ;;
        edit_synth_g.*) echo "2 12 200 80" ;;
        synthcpp_o.*) echo "1 11 200 180" ;;
        synthcpp_g.mt) echo "1 7 500 360" ;;
        synthcpp_g.1t) echo "1 5 500 300" ;;
        edit_synthcpp_g.*) echo "2 8 500 180" ;;
        buster_self.*|raddbg.*) echo "1 9 300 95" ;;
        synth_pe_*) echo "1 11 200 95" ;;
    esac
}
for list in "$@"; do
    ./scripts/time-one.sh $list $(params $list)
done
