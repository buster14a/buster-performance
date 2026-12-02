#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-2942 EXCLUSIVE_TITLE='Musl executable-copy measurements (#2942)'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2942
for variant in base2 fin finoff; do
    (
        cd "$variant"
        if [[ $variant == base2 ]]; then
            export BUSTER_HOST_ARCH=native BUSTER_DEBUG_INFO=1
        else
            export BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0
        fi
        timeout -k 10 900 "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 300 \
            bash -c 'date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; ./build.sh --config Release; status=$?; date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; exit "$status"'
        sha256sum build/compiler
        readelf -lW build/compiler
    ) > "raw/build-$variant.txt" 2>&1 || exit "$?"
done
