#!/bin/bash
# hashbench.sh COMPILER: a case's time outside its command, campaign.c's input checks, before and after #2029's threads.
# 27 inputs as a full campaign's: gcc, ld, perf, tcc, clang-23, ten copies of a Release compiler, and twelve small files,
# each by its resolved path (the tool opens inputs with O_NOFOLLOW). Old and new tools alternate in one hold; every
# case runs `true`.
set -u
dir=~/buster-fast-bench/2029-claude
cd "$dir" || exit 1
compiler=$(readlink -f "$1")
export EXCLUSIVE_OWNER=claude-2029 EXCLUSIVE_TITLE='campaign input-check overhead (nightly snapshot)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2029
rm -rf hb && mkdir -p hb/old hb/new hb/inputs
git -C tree fetch -q origin main && git -C tree archive FETCH_HEAD tools/ci tools/performance | tar -x -C hb/old
git -C tree archive FETCH_HEAD tools/ci tools/performance | tar -x -C hb/new
cp campaign-new.c hb/new/tools/ci/campaign.c
~/buster-fast-bench/exclusive.sh timeout -k 5 300 bash -c '
    set -u
    compiler=$1
    cd hb
    for v in old new; do cc -std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -pthread $v/tools/ci/campaign.c -lm -o $v/campaign || exit 1; done
    for i in 0 1 2 3 4 5 6 7 8 9; do cp "$compiler" inputs/compiler-$i; printf "%s\n" "$i" >> inputs/compiler-$i; done
    for i in 0 1 2 3 4 5 6 7 8 9 10 11; do printf "small input %s\n" "$i" > inputs/small-$i; done
    clang=$(ls ~/.cache/buster/benchpress-clang/*/bin/clang-23 | head -1)
    files=()
    for f in /usr/bin/gcc /usr/bin/ld /usr/bin/perf /usr/bin/tcc "$clang" "$PWD"/inputs/*; do [ -e "$f" ] && files+=("$(readlink -f "$f")"); done
    total=$(stat -c %s "${files[@]}" | awk "{s+=\$1} END {print s}")
    echo "inputs ${#files[@]} bytes $total"
    sync
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
    for v in old new old new; do
        rm -rf state-$v
        mkdir -p state-$v
        {
            printf "{\"version\":1,\"request\":\"%064x\",\"source\":\"%040x\",\"base\":\"%040x\",\"harness\":\"%064x\",\"corpus\":\"%064x\",\"config\":\"%064x\",\"campaign_seconds\":3000,\"inputs\":[" 1 2 3 4 5 6
            sep=""
            for f in "${files[@]}"; do printf "%s{\"path\":\"%s\",\"sha256\":\"%s\"}" "$sep" "$f" "$(sha256sum < "$f" | cut -d" " -f1)"; sep=","; done
            printf "],\"blocks\":[{\"id\":\"all\",\"seconds\":600,\"cases\":[\"c001\",\"c002\",\"c003\",\"c004\",\"c005\"]}]}\n"
        } > contract-$v.json
        $v/campaign init contract-$v.json state-$v > /dev/null || exit 1
        $v/campaign begin contract-$v.json state-$v all a1 > /dev/null || exit 1
        for c in c001 c002 c003 c004 c005; do $v/campaign step contract-$v.json state-$v all a1 $c -- true > /dev/null || exit 1; done
        for c in c001 c002 c003 c004 c005; do
            jq -r --arg v $v ".record | \"\(\$v) \(.case) outside_ms=\(((.finished_boottime_ns - .started_boottime_ns - .process_elapsed_ns)/1e6)|floor)\"" state-$v/blocks/all/attempts/a1/$c.result.json
        done
    done
    cat /proc/loadavg' hashbench "$compiler" >> hashbench.txt 2>&1
echo "finishedhb $?" >> hashbench.txt
rm -rf hb/inputs
