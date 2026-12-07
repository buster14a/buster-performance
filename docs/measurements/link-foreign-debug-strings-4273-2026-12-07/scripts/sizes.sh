#!/bin/bash
# sizes.sh LISTS_DIR: the size of each configuration's output for the -g inputs (one link each), and its .debug_str's.
D=$HOME/buster-fast-bench/4273-opencode
cd $D
for input in synthcpp_g synth_g buster_self sqlite_g raddbg; do
    mkdir -p /dev/shm/4273-opencode/$input
    while IFS= read -r line; do
        IFS=$'\t' read -r -a f <<< "$line"
        args=("${f[@]:3}")
        out=
        for ((i = 0; i < ${#args[@]}; i++)); do [ "${args[i]}" = -o ] && out=${args[i + 1]}; done
        (cd "${f[2]}" && "${args[@]}" > /dev/null 2>&1)
        printf '%s\t%s\t%s\t%s\n' $input ${f[0]} $(stat -c %s $out) $(readelf -SW $out 2>/dev/null | awk '$2 == ".debug_str" || $3 == ".debug_str" {for (i = 1; i <= NF; i++) if ($i == "PROGBITS") print strtonum("0x" $(i + 3))}')
        rm -f $out
    done < $1/$input.mt.list
    rm -rf /dev/shm/4273-opencode/$input
done
