#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
export LC_ALL=C
root=$(cd -- "$(dirname -- "$0")" && pwd)
phase=${1:?}
readonly head=7d7620708c8d1553f5a73e8bb85c86c091609029
readonly base=c1932f9c2ffdd36867ceb2d494fd2e1f6c6f379f
readonly repository=buster14a/buster
readonly run=46948113621
readonly artifact_name=zen5-bundle-46948113621-1

if [[ "$phase" == lock ]]; then
    phase=${2:?}
    case "$phase" in baseline|candidate|qualify) ;; *) exit 2 ;; esac
    log="$root/$phase"
    mkdir -- "$log"
    date -u +%s.%N > "$log/lock-requested"
    status=0
    EXCLUSIVE_OWNER=codex-2035 EXCLUSIVE_TITLE='Zen 5 bundle qualification' \
        EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2035 \
        "$HOME/buster-fast-bench/exclusive.sh" timeout -k 8 "${3:?}" bash "$0" "$phase" > "$log/command.log" 2>&1 || status=$?
    date -u +%s.%N > "$log/lock-returned"
    printf '%s\n' "$status" > "$log/exit-status"
    exit "$status"
fi

[[ ${BUSTER_9700X_HELD:-} == 1 ]]
log="$root/$phase"
date -u +%s.%N > "$log/lock-entered"
cat /var/lib/buster-9700x/owner > "$log/lock-owner"
environment()
{
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n '1,10p'
    cat /proc/loadavg
}
finish()
{
    local status=$?
    environment > "$log/host-end.txt" || true
    date -u +%s.%N > "$log/lock-exiting"
    exit "$status"
}
trap finish EXIT
environment > "$log/host-start.txt"
mkdir -p "$root/temp"
export RUNNER_TEMP="$root/temp" GITHUB_REPOSITORY_ID=1421805693 GITHUB_RUN_ID="$run" GITHUB_SHA="$head"
export GITHUB_EVENT_NAME=workflow_dispatch BUSTER_BUNDLE_BASE="$base" BUSTER_BUNDLE_ATTEMPT=1
export BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 AB_CHECKER=true AB_TIER1=false AB_BASE_SHA="$base" PAIRED_BASE="$base"
export GITHUB_ENV="$log/environment" GITHUB_OUTPUT="$log/outputs" GITHUB_PATH="$log/path"
: > "$GITHUB_ENV"
: > "$GITHUB_OUTPUT"
: > "$GITHUB_PATH"
cd "$root"
elapsed_step()
{
    local name=$1 start=$EPOCHREALTIME
    shift
    "$@"
    printf '%s\t%s\t%s\n' "$name" "$start" "$EPOCHREALTIME" >> "$log/phases.tsv"
}
activate()
{
    local path
    while IFS= read -r path; do PATH="$path:$PATH"; done < "$root/baseline/path"
    export PATH
    set -a
    source "$root/baseline/toolchain-env"
    source "$root/baseline/build-env"
    set +a
}
checkout()
{
    git init --quiet source
    git -C source remote add origin "https://github.com/$repository.git"
    git -C source fetch --quiet --no-tags --depth=2 origin "$head"
    git -C source checkout --quiet --detach "$head"
    test "$(git -C source rev-parse HEAD^1)" = "$base"
}
measure()
{
    local side offset key executable corpus=$1
    shift
    local -a options=(-c --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$corpus/sqlite" "$corpus/sqlite/sqlite3.c")
    for side in base head; do
        for offset in 0 16 32 48; do
            key="$side-$offset"
            if [[ "$phase" == baseline ]]; then
                executable="$BUSTER_BENCHMARK_BUILDS/$side/compiler-$offset"
                if [[ "$side" == base ]]; then executable="$BUSTER_BENCHMARK_BUILDS/main/compiler-$offset"; fi
            else
                executable="$root/prepared/$side/build/placements/compiler-$offset"
            fi
            taskset -c 2 "$executable" "${options[@]}" -o "$log/$key.o"
            taskset -c 2 perf stat -x $'\t' --no-big-num -r 3 -e cycles:u,instructions:u -o "$log/$key.perf.tsv" -- \
                "$executable" "${options[@]}" -o "$log/$key.o"
            printf '%s\t%s\n' "$key" "$(sha256sum < "$log/$key.o" | cut -d' ' -f1)" >> "$log/objects.tsv"
            rm -- "$log/$key.o"
        done
    done
}
fetch_bundle()
{
    local id digest quoted_digest
    gh api "repos/$repository/actions/runs/$run/artifacts" > "$log/artifacts.json"
    read -r id digest < <(jq -er --arg name "$artifact_name" '
        [.artifacts[] | select(.name == $name and .expired == false)] |
        if length == 1 then .[0] | [.id, .digest] | @tsv else error("missing unique artifact") end
    ' "$log/artifacts.json")
    [[ "$id" =~ ^[0-9]+$ && "$digest" =~ ^sha256:[0-9a-f]{64}$ ]]
    # Capture only the action's pinned identity and ZIP digest, never redirect URLs.
    printf '%s\t%s\t%s\n' "$artifact_name" "$id" "$digest" > "$log/transport.tsv"
    if ! gh api "repos/$repository/actions/artifacts/$id/zip" > "$root/bundle.zip" 2> "$root/artifact-fetch.error"; then
        printf '%s\n' 'GitHub artifact download failed' >&2
        return 1
    fi
    rm -f -- "$root/artifact-fetch.error"
    quoted_digest=${digest#sha256:}
    printf '%s  %s\n' "$quoted_digest" "$root/bundle.zip" | sha256sum --check --status
    cmp <(printf '%s\n' bundle.tar.zst identity.tsv) <(unzip -Z -1 "$root/bundle.zip" | sort)
    mkdir -- "$root/download"
    unzip -p "$root/bundle.zip" bundle.tar.zst > "$root/download/bundle.tar.zst"
    unzip -p "$root/bundle.zip" identity.tsv > "$root/download/identity.tsv"
    rm -- "$root/bundle.zip"
}
install_bundle()
{
    cd "$root/source"
    bash tools/ci/zen5-bundle.sh install "$root/download" \
        "$(sha256sum < "$root/download/bundle.tar.zst" | cut -d' ' -f1)" \
        "$(sha256sum < "$root/download/identity.tsv" | cut -d' ' -f1)" \
        "$root/installed"
}
bake()
{
    local side variant binary
    cc -std=c17 -O2 -Wall -Wextra -Werror -march=x86-64 -mtune=generic \
        "$root/source/tools/ci/zen5-capabilities.c" -o "$root/temp/capabilities"
    "$root/temp/capabilities" > "$log/capabilities.tsv"
    mkdir -- "$root/prepared"
    for side in head base; do
        cp -R -- "$root/installed/$side" "$root/prepared/$side"
        for variant in ordinary 0 16 32 48; do
            binary="$root/prepared/$side/build/compiler"
            if [[ "$variant" != ordinary ]]; then binary="$root/prepared/$side/build/placements/compiler-$variant"; fi
            timeout -k 5 30 "$binary" bake-tables "$binary.baked"
            chmod 0755 "$binary.baked"
            mv -- "$binary.baked" "$binary"
        done
    done
}

case "$phase" in
    baseline)
        elapsed_step checkout checkout
        cd source
        elapsed_step toolchain bash tools/ci/setup-benchpress.sh
        cp "$GITHUB_ENV" "$log/toolchain-env"
        : > "$GITHUB_ENV"
        : > "$log/build-env"
        activate
        elapsed_step build bash tools/ci/build-benchmarks.sh
        cp "$GITHUB_ENV" "$log/build-env"
        activate
        elapsed_step corpus bash tools/ci/fetch-corpus.sh "$root/corpus"
        elapsed_step sqlite measure "$root/corpus"
        ;;
    candidate)
        elapsed_step download fetch_bundle
        elapsed_step install install_bundle
        elapsed_step bake bake
        elapsed_step sqlite measure "$root/installed/corpus"
        ;;
    qualify)
        activate
        export BUSTER_REFERENCE_PREPARATION_SECONDS
        BUSTER_REFERENCE_PREPARATION_SECONDS=$(sed -n 's/^preparation_seconds=//p' "$root/baseline/outputs")
        cd source
        elapsed_step capture bash tools/ci/zen5-qualify-next.sh capture "$root/installed" "$root/capture"
        ;;
    *) exit 2 ;;
esac
