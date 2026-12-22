#!/bin/bash
cd /tmp/claude-0/s/373547657006/scratchpad
i=0; while IFS= read -r l; do i=$((i+1)); for c in "$@"; do printf '%s\0%s\0%s\0' $c $i "$l"; done; done < cases.txt | xargs -0 -n3 -P4 bash one.sh
i=0; while IFS= read -r l; do i=$((i+1)); r=(); for c in "$@"; do r+=("$(cat m/$(basename $c).$i.r)"); done; f=' '; [[ ${r[0]} != "${r[-1]}" ]] && f='!'; printf '%s%3d' "$f" $i; printf ' | %-8s' "${r[@]}"; echo " | ${l:0:130}"; done < cases.txt
