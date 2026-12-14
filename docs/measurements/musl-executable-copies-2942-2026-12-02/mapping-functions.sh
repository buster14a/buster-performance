# Shared by the diagnostic and page-size lanes. The caller supplies out, scratch and musl options.
capture_maps()
{
    local label=$1 compiler=$2 child syscall tracer captured=0 start end offset
    taskset -c 2 strace -qq -e trace=exit,exit_group -e inject=exit,exit_group:delay_enter=2s \
        -o "$out/$label.strace" "$compiler" "${options[@]}" -c "$musl/src/aio/aio.c" -o "$scratch/unit.o" &
    tracer=$!
    for ((attempt = 0; attempt < 150; ++attempt)); do
        kill -0 "$tracer" 2>/dev/null || break
        child=$(pgrep -P "$tracer" | head -1 || true)
        if [[ -n $child && $(readlink "/proc/$child/exe" 2>/dev/null) == "$compiler" ]]; then
            syscall=
            # This shell is the tracee's ancestor for Yama's attach check.
            { read -r syscall _ < "/proc/$child/syscall"; } 2>/dev/null || true
            if [[ $syscall == 60 || $syscall == 231 ]]; then
                cat "/proc/$child/maps" > "$out/$label.maps"
                cat "/proc/$child/smaps" > "$out/$label.smaps"
                printf 'start\tend\tfile_offset\tmapping\n' > "$out/$label.pmds.tsv"
                while read -r start end offset; do
                    ./page-pmds "$child" "$start" "$end" "$offset" >> "$out/$label.pmds.tsv"
                done < <(awk -v path="$compiler" '$2 ~ /x/ && $6 == path { split($1, bounds, "-"); print bounds[1], bounds[2], $3 }' "$out/$label.maps")
                [[ $(wc -l < "$out/$label.pmds.tsv") -gt 1 ]]
                captured=1
                break
            fi
        fi
        sleep 0.02
    done
    wait "$tracer"
    if [[ $captured != 1 ]]; then
        printf 'Could not capture %s at the exit syscall\n' "$label" >&2
        return 1
    fi
    sha256sum "$scratch/unit.o" > "$out/$label.sha256"
}

collapse_ranges()
{
    local compiler=$1 segments=$2 offset bytes start end at count=0
    local huge=$((2 * 1024 * 1024))
    while read -r offset bytes; do
        start=$(((offset + huge - 1) / huge * huge))
        end=$(((offset + bytes) / huge * huge))
        for ((at = start; at < end; at += huge)); do
            ./collapse "$compiler" collapse "$at" "$((at + huge))"
            ./collapse "$compiler" check "$at" "$((at + huge))"
            ((count += 1))
        done
    done < <(awk '$1 == "LOAD" && $7 == "R" && $8 == "E" { print $2, $5 }' "$segments")
    [[ $count -gt 0 ]]
}
