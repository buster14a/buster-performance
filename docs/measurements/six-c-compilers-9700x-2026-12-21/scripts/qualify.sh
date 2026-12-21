#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Run every cell's compile commands once, with bounded waits for the hobby compilers, and record per-TU
# compile success and the first failure message of each cell.
#   qualify.sh ROOT OUTBASE [PLAN]
set -euo pipefail
root=${1:?usage: qualify.sh ROOT OUTBASE [PLAN]}
outbase=${2:?usage: qualify.sh ROOT OUTBASE [PLAN]}
plan=${3:-$outbase/plan.tsv}
test -f "$plan"
mkdir -p "$outbase/ok" "$outbase/failures"
status_out=$outbase/qual-status.tsv
if [ ! -s "$status_out" ]; then
    printf 'group\trow\tcompiler\tmode\ttu_total\ttu_run\ttu_ok\tstatus\tok_list\n' > "$status_out"
fi

source_ids()
{
    local row=$1
    cat "$root/work/manifests/$row.list"
}

run_bounded()
{
    local compiler=$1
    shift
    if [ "$compiler" = cuik ] || [ "$compiler" = lance ]; then
        timeout -k 1s 10s "$@"
    else
        "$@"
    fi
}

capture_failure()
{
    local log=$1 compiler=$2
    shift 2
    if [ -s "$log" ]; then
        return 0
    fi
    {
        printf 'command:'
        printf ' %q' "$@"
        printf '\n'
        run_bounded "$compiler" "$@" 2>&1 | head -c 3000 || true
        printf '\n'
    } > "$log" 2>&1 || true
}

while IFS=$'\t' read -r group row compiler mode tu_total tu_run bytes_total bytes_run workdir cmds outputs; do
    [ -n "${group:-}" ] || continue
    if [ "$group" = group ]; then
        continue
    fi
    ok_list=$outbase/ok/$group.$row.$compiler.$mode.list
    : > "$ok_list"
    tu_ok=0
    status=0
    failure_log=$outbase/failures/$row.$compiler.$mode.txt
    : > "$failure_log"
    failure_captured=0
    if [ "$mode" = batch ]; then
        IFS=$'\t' read -r -a argv < "$cmds"
        set +e
        ( cd "$workdir" && run_bounded "$compiler" "${argv[@]}" ) > /dev/null 2>&1
        rc=$?
        set -e
        if [ "$rc" -eq 0 ]; then
            local_ok=1
            while IFS= read -r object; do
                if [ ! -s "$object" ]; then
                    local_ok=0
                fi
            done < "$outputs"
            if [ "$local_ok" -eq 1 ]; then
                tu_ok=$tu_run
                source_ids "$row" > "$ok_list"
            else
                status=3
                capture_failure "$failure_log" "$compiler" "${argv[@]}"
            fi
        else
            status=$rc
            capture_failure "$failure_log" "$compiler" "${argv[@]}"
        fi
    else
        mapfile -t sources < <(source_ids "$row")
        index=0
        while IFS= read -r command_line; do
            [ -n "$command_line" ] || continue
            IFS=$'\t' read -r -a argv <<< "$command_line"
            set +e
            ( cd "$workdir" && run_bounded "$compiler" "${argv[@]}" ) > /dev/null 2>&1
            rc=$?
            set -e
            out=${argv[${#argv[@]}-1]}
            if [ "$rc" -eq 0 ] && [ -s "$out" ]; then
                tu_ok=$((tu_ok + 1))
                if [ "$index" -lt "${#sources[@]}" ]; then
                    printf '%s\n' "${sources[$index]}" >> "$ok_list"
                fi
            elif [ "$rc" -ne 0 ]; then
                status=$rc
                if [ "$failure_captured" -eq 0 ]; then
                    failure_captured=1
                    capture_failure "$failure_log" "$compiler" "${argv[@]}"
                fi
            else
                status=3
                printf 'empty or missing output: %s\n' "$out" >> "$failure_log"
            fi
            index=$((index + 1))
        done < "$cmds"
    fi
    cell_status=partial
    if [ "$tu_ok" -eq 0 ]; then
        cell_status=failed
        if [ "$mode" = batch ] && [ "$status" -eq 0 ]; then
            cell_status=failed
        fi
    elif [ "$tu_ok" -eq "$tu_total" ] || { [ "$mode" = batch ] && [ "$tu_ok" -eq "$tu_run" ]; }; then
        cell_status=complete
    fi
    printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' \
        "$group" "$row" "$compiler" "$mode" "$tu_total" "$tu_run" "$tu_ok" "$cell_status" "$ok_list" >> "$status_out"
    printf '%-8s %-14s %-13s %-5s %s/%s %s\n' "$group" "$row" "$compiler" "$mode" "$tu_ok" "$tu_run" "$cell_status"
done < "$plan"
