#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
export LC_ALL=C TZ=UTC
unset CDPATH BASH_ENV ENV
here=$(cd -- "$(dirname -- "$0")" && pwd)
version=1

die() { printf 'build-scenarios: %s\n' "$*" >&2; exit 1; }
digest() { sha256sum < "$1" | cut -d ' ' -f 1; }

profile()
{
    case "$1" in
        author) printf '%s\n' clean-unity no-op leaf checker-private ;;
        nightly) printf '%s\n' clean-unity no-op leaf shared-header checker-private checker-shared generated-input build-option link-input ;;
        *) die "unknown profile: $1" ;;
    esac
}

prepare()
{
    [[ $# == 5 ]] || die 'prepare PROFILE SCENARIO NEW_DIRECTORY BASE_SHA CANDIDATE_SHA'
    local profile_name=$1 scenario=$2 work=$3 base=$4 candidate=$5 revision side
    profile "$profile_name" | grep -Fx "$scenario" >/dev/null || die "$scenario is outside the $profile_name profile"
    [[ $base =~ ^[0-9a-f]{40}$ && $candidate =~ ^[0-9a-f]{40}$ ]] || die 'use full commit SHAs'
    [[ $(git rev-parse --verify "$base^{commit}") == "$base" && $(git rev-parse --verify "$candidate^{commit}") == "$candidate" ]] ||
        die 'both commits must be present before preparing a block'
    mkdir -- "$work"
    printf '%s\t%s\t%s\n' "$version" "$profile_name" "$scenario" > "$work/scenario.tsv"
    sha256sum "$here/run.sh" "$here/observe.c" | cut -d ' ' -f 1 > "$work/harness.sha256"
    for side in base candidate; do
        revision=$base
        [[ $side == base ]] || revision=$candidate
        mkdir -- "$work/$side"
        printf '%s\t%s\n' "$revision" "$(git rev-parse "$revision^{tree}")" > "$work/$side.tsv"
        git archive --format=tar "$revision" | tar -xf - -C "$work/$side"
        ( cd -- "$work/$side" && find . -type f -print0 | sort -z | xargs -0 sha256sum ) > "$work/$side.sha256"
    done
    cc -std=c17 -O2 -Wall -Wextra -Werror "$here/observe.c" -o "$work/observe"
    touch -- "$work/prepared"
}

configure()
{
    cmake -S . -B "$tree" -G 'Ninja Multi-Config' \
        -DCMAKE_BUILD_TYPE= -DCMAKE_CONFIGURATION_TYPES=Release -DCMAKE_DEFAULT_BUILD_TYPE=Release \
        -DCMAKE_EXPORT_COMPILE_COMMANDS=ON "-DCMAKE_C_COMPILER=$clang" "-DCMAKE_MAKE_PROGRAM=$ninja" \
        "-DCMAKE_C_COMPILER_LAUNCHER=$launcher" "-DBUSTER_HOST_ARCH=$arch" \
        -DBUSTER_DEBUG_INFO=0 -DBUSTER_LINKER=lld "-DBUSTER_BAKE=$bake" \
        "-DBUSTER_PARALLEL_CODEGEN=$split"
}

build()
{
    local phase=$1
    local -a command=("$ninja" -C "$tree" -f build-Release.ninja -j "$jobs" -v compiler)
    if [[ $phase == measured ]]; then
        "$work/observe" run "$record/$phase.usage.tsv" -- "${command[@]}" > "$record/$phase.log" 2>&1
    else
        "${command[@]}" > "$record/$phase.log" 2>&1
    fi
    "$work/observe" inspect "$record/$phase.log" > "$record/$phase.work.tsv"
}

count()
{
    local name=$1
    awk -F '\t' -v key="$name" '$1 == key { print $2; found = 1 } END { if (!found) exit 1 }' "$record/$2.work.tsv"
}

no_op()
{
    build "$1"
    [[ $(count edges "$1") == 0 ]] || die "$side/$1 ran commands"
}

mutate()
{
    case "$scenario" in
        leaf) source_file=src/buster/compiler/tier1_model_measure.c ;;
        shared-header) source_file=src/buster/compiler/host_isa.h ;;
        checker-private) source_file=src/buster/compiler/c_checker_driver_test.c ;;
        checker-shared) source_file=src/buster/compiler/c_checker_test.c ;;
        generated-input) source_file=cmake/BusterStartOrder.txt ;;
        link-input)
            [[ -f $tree/start-order.ld ]] || die 'link-input requires the static lld start-order script'
            cp -- "$tree/start-order.ld" "$record/original.ld"
            printf '\nbuster_build_scenario_v1_link = 0x2040;\n' >> "$tree/start-order.ld"
            ;;
        build-option)
            bake=0
            configure >> "$record/configure.log" 2>&1
            ;;
        clean-unity|no-op) ;;
        *) die "unknown scenario: $scenario" ;;
    esac
    if [[ -n $source_file ]]; then
        cp -- "$source_file" "$record/original"
        case "$scenario" in
            generated-input) printf '\nmain.c buster_build_scenario_v1_generated\n' >> "$source_file" ;;
            *)
                printf '\n#ifndef BUSTER_BUILD_SCENARIO_V1_PROBE\n#define BUSTER_BUILD_SCENARIO_V1_PROBE\n__attribute__((used)) static const char buster_build_scenario_v1_probe[] = "%s";\n#endif\n' \
                    "$marker" >> "$source_file"
                ;;
        esac
    fi
}

validate_scenario()
{
    local compiles links post_links bakes
    compiles=$(count compiles measured)
    links=$(count links measured)
    post_links=$(count post_links measured)
    bakes=$(count bakes measured)
    case "$scenario" in
        no-op) [[ $(count edges measured) == 0 ]] && [[ $measured == "$baseline" ]] ;;
        clean-unity) (( compiles > 0 && links == 1 && post_links == 1 && bakes == 1 )) ;;
        leaf|shared-header|checker-private|checker-shared)
            (( compiles > 0 && links == 1 && post_links == 1 && bakes == 1 )) &&
                [[ $measured != "$baseline" ]] && grep -aFq "$marker" "$binary"
            ;;
        generated-input)
            (( links == 1 && post_links == 1 && bakes == 1 )) &&
                grep -Fq -- '.text.buster_build_scenario_v1_generated' "$tree/start-order.ld"
            ;;
        build-option)
            (( compiles == 0 && links == 0 && post_links == 1 && bakes == 0 )) &&
                [[ $measured != "$baseline" ]] && cmp -s -- "$binary" "$binary.link"
            ;;
        link-input)
            (( compiles == 0 && links == 1 && post_links == 1 && bakes == 1 )) &&
                [[ $measured != "$baseline" ]] && nm "$binary" | grep -E ' [Aa] buster_build_scenario_v1_link$' >/dev/null
            ;;
    esac || die "$side/$scenario failed the dependency or output check"
}

side_run()
(
    side=$1
    record=$out/$side
    tree=$work/$side/_build
    binary=$tree/Release/compiler
    marker="buster-build-scenarios-v1:$scenario"
    bake=1
    split=auto
    source_file=
    baseline=
    launcher=
    cd -- "$work/$side"
    mkdir -- "$record"
    cp -- "$work/$side.tsv" "$record/source.tsv"
    sha256sum -c --quiet "$work/$side.sha256"
    if [[ $cache == warm-ccache ]]; then
        launcher=$(command -v ccache)
        export CCACHE_DIR=$work/$side-cache CCACHE_CONFIGPATH=$work/ccache.conf
        mkdir -- "$CCACHE_DIR"
    fi
    configure > "$record/configure.log" 2>&1
    if [[ $scenario != clean-unity ]]; then
        build baseline
        no_op baseline-no-op
        baseline=$(digest "$binary")
    fi
    mutate
    if [[ -n $launcher ]]; then
        # Prime the same source/build paths with the exact input to be measured. Clean clears outputs, not
        # the private cache. The semantic oracle later disables the launcher and does a fresh build.
        build prime
        "$launcher" --print-stats > "$record/cache-before.tsv"
        mv -- "$tree" "$work/$side-prime"
        configure >> "$record/configure.log" 2>&1
    fi
    "$ninja" -C "$tree" -f build-Release.ninja -n -v -d explain compiler > "$record/plan.log" 2>&1
    "$work/observe" inspect "$record/plan.log" > "$record/plan.work.tsv"
    if [[ -f $tree/.ninja_log ]]; then
        cp -- "$tree/.ninja_log" "$record/ninja-before.log"
    else
        : > "$record/ninja-before.log"
    fi
    build measured
    if [[ -n $launcher ]]; then
        "$launcher" --print-stats > "$record/cache-after.tsv"
        awk '$1 == "direct_cache_hit" || $1 == "preprocessed_cache_hit" { hits += FNR == NR ? -$2 : $2 }
            END { exit hits <= 0 }' "$record/cache-before.tsv" "$record/cache-after.tsv" ||
            die "$side did not observe a compiler cache hit"
    fi
    cp -- "$tree/.ninja_log" "$record/ninja-after.log"
    comm -13 <(sort -u "$record/ninja-before.log") <(sort -u "$record/ninja-after.log") |
        awk -F '\t' 'NF == 5 && $4 ~ /\.o$/ { print $4 }' | sort -u > "$record/rebuilt-objects.txt"
    measured=$(digest "$binary")
    validate_scenario
    no_op edited-no-op
    "$binary" test-baked-tables > "$record/product-test.log" 2>&1

    # Reconfigure and rebuild at the same absolute path. This verifies the incrementally rebuilt
    # executable against a clean build of the same edit, even when a generator hashes build paths.
    if [[ $scenario != no-op && ( $scenario != clean-unity || $cache != disabled ) ]]; then
        mv -- "$tree" "$work/$side-incremental"
        previous_launcher=$launcher
        launcher=
        configure >> "$record/configure.log" 2>&1
        if [[ $scenario == link-input ]]; then
            printf '\nbuster_build_scenario_v1_link = 0x2040;\n' >> "$tree/start-order.ld"
        fi
        build clean-reference
        [[ $(digest "$binary") == "$measured" ]] || die "$side/$scenario disagrees with its cache-disabled clean build"
        mv -- "$tree" "$work/$side-reference"
        mv -- "$work/$side-incremental" "$tree"
        launcher=$previous_launcher
    fi
    if [[ -n $source_file ]]; then
        cp -- "$record/original" "$source_file"
    fi
    if [[ $scenario == link-input ]]; then
        cp -- "$record/original.ld" "$tree/start-order.ld"
    fi
    if [[ $scenario == build-option ]]; then
        bake=1
        configure >> "$record/configure.log" 2>&1
    fi
    if [[ -n $baseline ]]; then
        build restored
        [[ $(digest "$binary") == "$baseline" ]] || die "$side/$scenario restoration changed the baseline executable"
    fi
    no_op restored-no-op
    sha256sum -c --quiet "$work/$side.sha256"
    printf 'baseline\t%s\nmeasured\t%s\nrestored\t%s\n' "$baseline" "$measured" "$(digest "$binary")" > "$record/product.tsv"
    touch -- "$record/complete"
)

seal()
{
    local outcome=$1 result=$2 side file
    local -a resources=()
    for side in base candidate; do
        for file in "$out/$side/"*; do
            [[ -f $file && ${file##*/} != original* ]] && resources+=("$file")
        done
    done
    for file in "$out/"*.tsv "$out/"*.txt "$out/"*.log; do
        [[ ! -f $file ]] || resources+=("$file")
    done
    for file in "${resources[@]}"; do
        printf '%s\t%s\t%s\n' "${file#"$out"/}" "$(digest "$file")" "$(stat -c %s -- "$file")"
    done | jq -Rn '[inputs | split("\t") | {id: (.[0] | gsub("[/.]"; "-")), format: "build-scenarios-v1", path: .[0], sha256: .[1], bytes: .[2]}]' > "$out/resources.json"
    jq -n --arg id "$(basename "$out")" --arg date "$(date -u +%FT%TZ)" \
        --arg revision "$(cut -f1 "$work/candidate.tsv")" --arg base "$(cut -f1 "$work/base.tsv")" \
        --arg case "$scenario" --arg profile "$profile_name" --arg cpus "$cpus" --arg order "$order" \
        --arg cache "$cache" --arg status "$outcome" --arg verdict "$result" --argjson jobs "$jobs" \
        --argjson budget "$budget" --slurpfile resources "$out/resources.json" \
        '{format:"buster-benchmark",version:1,id:$id,kind:"measured",status:$status,recorded_at:$date,
          producer:{name:"build-scenarios",version:"1",revision:$revision},resources:$resources[0],
          limitations:["One base/candidate block. Build timing thresholds and A/A calibration are pending.",
            "Memory is maximum individual-process RSS. Kernel page-cache state is uncontrolled."],
          extensions:{build_work:{scenario:$case,profile:$profile,base:$base,candidate:$revision,cpus:$cpus,
            jobs:$jobs,budget_s:$budget,order:$order,cache:$cache,verdict:$verdict}}}' > "$out/manifest.tmp"
    mv -- "$out/manifest.tmp" "$out/manifest.bmf.json"
}

snapshot()
{
    local phase=$1
    {
        date -u +%FT%TZ
        cat /proc/loadavg
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n '1,9p'
    } > "$out/host-$phase.txt"
}

worker()
{
    local first=base second=candidate
    [[ $order == base-first ]] || { first=candidate; second=base; }
    export NINJA_STATUS='buster-edge %f/%t '
    side_run "$first"
    side_run "$second"
}

compare()
{
    local side
    printf 'side\texit\twall_s\tuser_s\tsystem_s\tmax_process_rss_kib\tedges\tcompiles\tlinks\tpost_links\tbakes\tplan_dirty_reasons\n'
    for side in base candidate; do
        record=$out/$side
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$side" \
            "$(sed -n '2p' "$record/measured.usage.tsv")" "$(count edges measured)" "$(count compiles measured)" \
            "$(count links measured)" "$(count post_links measured)" "$(count bakes measured)" "$(count dirty_reasons plan)"
    done
}

block()
{
    [[ $# == 7 ]] || die 'block PREPARED_DIRECTORY NEW_OUTPUT CPU_LIST JOBS SECONDS ORDER disabled|warm-ccache'
    work=$(realpath -e -- "$1")
    out=$(realpath -m -- "$2")
    cpus=$3 jobs=$4 budget=$5 order=$6 cache=$7
    local recorded_version status=0
    [[ -f $work/prepared && -x $work/observe ]] || die 'prepare the sources first'
    IFS=$'\t' read -r recorded_version profile_name scenario < "$work/scenario.tsv"
    [[ $recorded_version == "$version" ]] || die 'incompatible scenario version'
    profile "$profile_name" | grep -Fx "$scenario" >/dev/null || die 'malformed prepared scenario'
    [[ $cpus =~ ^[0-9]+(,[0-9]+)*$ && $jobs =~ ^[1-9][0-9]?$ && $budget =~ ^[1-9][0-9]?[0-9]?$ && $budget -le 540 ]] ||
        die 'use an explicit CPU list, positive job count and a budget of at most 540 seconds'
    [[ $order == base-first || $order == candidate-first ]] || die 'use base-first or candidate-first'
    [[ $cache == disabled || ( $cache == warm-ccache && $scenario == clean-unity ) ]] || die 'warm-ccache applies only to clean-unity'
    [[ -s /var/lib/buster-9700x/owner ]] || die 'run the block under the Benchpress lock'
    grep -Eq 'model name[[:space:]]*:.*AMD Ryzen 7 9700X' /proc/cpuinfo || die 'Benchpress Ryzen 7 9700X is required'
    [[ -n ${EXCLUSIVE_OWNER:-} ]] && awk -v owner="$EXCLUSIVE_OWNER" 'NR == 1 { exit ($2 != owner ":") }' /var/lib/buster-9700x/owner ||
        die 'the lock owner does not match EXCLUSIVE_OWNER'
    local -a allowed=()
    local cpu core
    local -A cores=()
    IFS=, read -ra allowed <<< "$cpus"
    for cpu in "${allowed[@]}"; do
        core=$(cat "/sys/devices/system/cpu/cpu$cpu/topology/thread_siblings_list")
        [[ -z ${cores[$core]+set} ]] || die 'allocate at most one thread per physical core'
        cores[$core]=1
    done
    [[ ${#allowed[@]} == "$jobs" ]] || die 'allocate exactly one CPU per Ninja job'
    [[ $out != "$work" && $out != "$work/"* ]] || die 'keep evidence outside the prepared directory'
    [[ ${out##*/} =~ ^[[:alnum:]][[:alnum:]._:-]{0,159}$ ]] || die 'use a portable evidence directory name'
    mkdir -- "$out"
    mkdir -- "$work/started" || die 'a prepared directory can run one block only'
    mkdir -- "$work/home" "$work/tmp"
    : > "$work/ccache.conf"
    cp -- "$work/scenario.tsv" "$out/"
    cp -- /var/lib/buster-9700x/owner "$out/lock-owner.txt"
    cmp -s -- "$work/harness.sha256" <(sha256sum "$here/run.sh" "$here/observe.c" | cut -d ' ' -f 1) ||
        die 'the prepared harness differs from this version'
    ( cd -- "$here" && sha256sum run.sh observe.c ) > "$out/harness.txt"
    ( cd -- "$work" && sha256sum observe base.sha256 candidate.sha256 ) >> "$out/harness.txt"
    clang=$(command -v clang) ninja=$(command -v ninja)
    local path runtime tool
    {
        printf 'architecture\tznver5\nconfiguration\tRelease\nlinker\tlld\ncache\t%s\nPATH\t%s\n' "$cache" "$PATH"
        clang --version
        cmake --version
        ninja --version
        ld.lld --version
        for tool in clang clang++ cmake ninja ld.lld llvm-config llvm-split llvm-nm llvm-objcopy nm; do
            if command -v "$tool" >/dev/null; then
                sha256sum -- "$(command -v "$tool")"
            fi
        done
        for runtime in libc.a libm.a crt1.o crti.o crtn.o libgcc.a; do
            path=$(clang -print-file-name="$runtime")
            [[ ! -f $path ]] || sha256sum -- "$path"
        done
        [[ $cache == disabled ]] || { ccache --version; sha256sum -- "$(command -v ccache)"; }
        uname -a
    } > "$out/toolchain.txt"
    snapshot before
    seal partial invalid_incomplete
    "$work/observe" run "$out/locked-block.usage.tsv" -- \
        timeout --kill-after=5s "${budget}s" taskset -c "$cpus" env -i PATH="$PATH" HOME="$work/home" TMPDIR="$work/tmp" \
        LC_ALL=C TZ=UTC SOURCE_DATE_EPOCH=1792454400 \
        work="$work" out="$out" jobs="$jobs" scenario="$scenario" order="$order" cache="$cache" \
        clang="$clang" ninja="$ninja" arch=znver5 bash "$here/run.sh" _worker > "$out/block.log" 2>&1 || status=$?
    snapshot after
    if [[ $status == 0 && -f $out/base/complete && -f $out/candidate/complete ]]; then
        compare > "$out/comparison.tsv"
        seal complete inconclusive
    else
        seal partial invalid_incomplete
        die "incomplete block (exit $status), see $out"
    fi
}

case "${1:-}" in
    profile) [[ $# == 2 ]] || die 'profile author|nightly'; profile "$2" ;;
    prepare) shift; prepare "$@" ;;
    block) shift; block "$@" ;;
    _worker) worker ;;
    *) die 'usage: run.sh profile|prepare|block ...' ;;
esac
