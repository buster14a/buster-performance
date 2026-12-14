#!/bin/bash
cd ~/buster-fast-bench/4273-opencode
mkdir -p /dev/shm/4273-opencode/hello_pie
line=$(grep -P "^head_1t\t" lists/f2-own/hello_pie.1t.list)
IFS=$'\t' read -r -a f <<< "$line"
args=("${f[@]:3}")
cd "${f[2]}"
for opt in "" "--merge-debug-strings" "--no-merge-debug-strings" "" "--no-merge-debug-strings"; do
    a=("${args[@]}")
    [ -n "$opt" ] && a=("${a[@]:0:2}" "$opt" "${a[@]:2}")
    for i in 1 2 3; do taskset -c 2 "${a[@]}" > /dev/null 2>&1; done
    echo "== opt [$opt]"
    for i in 1 2 3; do taskset -c 2 "${a[@]}" --time 2>&1 | grep "link-foreign:\|resolve" | cut -c1-110; done
done
rm -rf /dev/shm/4273-opencode/hello_pie
