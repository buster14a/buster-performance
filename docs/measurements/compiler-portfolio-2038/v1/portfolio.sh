#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

set -euo pipefail
export LC_ALL=C TZ=UTC SOURCE_DATE_EPOCH=1792454400
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH COMPILER_PATH GCC_EXEC_PREFIX LIBRARY_PATH MAKEFLAGS MFLAGS GNUMAKEFLAGS
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
buster_source=a847fd0e625358fe201e364f709a91a5545fdc18
buster_file=tools/ci/nightly.c
procbench_source=$here/../../whole-build-672-2026-11-12/scripts/tools/procbench.c
usage='portfolio.sh list [nightly|targeted] | prepare BUSTER_REPO CORPUS NEW_WORK | check|run CASE PREPARED COMPILER CPUS NEW_RESULT'

die()
{
    printf 'portfolio: %s\n' "$*" >&2
    exit 1
}

safe_path()
{
    local path
    path=$(realpath -m -- "$1")
    [[ "$path" =~ ^/[a-zA-Z0-9_./+-]+$ ]] || die "path cannot be represented in a procbench list: $path"
    printf '%s\n' "$path"
}

hash()
{
    sha256sum "$1" | cut -d' ' -f1
}

verify()
{
    [[ $(hash "$2") == "$1" ]] || die "unexpected SHA-256: $2"
}

verify_corpus()
{
    local corpus=$1 name root manifest expected
    verify 391e729af6587355050881752558e790299cfe638c7dc7803bd028a8535ebcbd "$corpus/MANIFESTS.sha256"
    verify a39036d8215977b5a205f7fd3c4e7dfe6576b58eaa76a7bb0b0e214a164e8d33 "$corpus/provenance/gnu17-pinned-predefines.txt"
    while read -r name root expected; do
        manifest=$corpus/manifests/$name.sha256
        verify "$expected" "$manifest"
        (
            cd -- "$corpus/$root" &&
            sha256sum --strict --check --status "$manifest" &&
            [[ $(find . -type f -printf '.\n' | wc -l) -eq $(wc -l < "$manifest") ]] &&
            [[ -z $(find . ! -type d ! -type f -print -quit) ]]
        ) || die "unexpected files in corpus tree $root"
    done <<'HASHES'
headers-bundle headers e307b836448ef20e603a617a4b5023831c72ff5f307f614c50f4f8833088717c
sqlite sqlite 9179b7ad7db7366d12a214b562e478ac703e7ec0376f38f4516756bcf7ee0047
libc libc bf593a94954f3ed9431dd12e60233ec0229f7226a1fc270a701614a20f86baeb
musl-generated musl-generated 89dbe35f0324cf08d0cb9cf31ecf15092fc20783a9e470e80e5f41b1d48251d3
HASHES
}

prepare()
{
    local repo=$1 corpus work
    corpus=$(safe_path "$2")
    work=$(safe_path "$3")
    verify_corpus "$corpus"
    verify 0b1b8bdb66bddf1d37aa1e1d0573a9ecc80c9f0edf31901930f99bb0b49267a9 "$procbench_source"
    mkdir -- "$work"
    mkdir -- "$work/fixture"
    ln -s -- "$corpus" "$work/corpus"
    cc -std=c17 -O2 -Wall -Wextra -Werror "$here/generate.c" -o "$work/generate"
    cc -std=c17 -O2 "$procbench_source" -o "$work/procbench"
    (
        cd -- "$work/fixture"
        "$work/generate"
        sha256sum --strict --check --status "$here/generated.sha256"
    )
    git -C "$repo" show "$buster_source:$buster_file" > "$work/fixture/nightly.c"
    verify 34699581f27822d02803b5038cb4faebf5fcbdccbff807bff5a1303f75cbcefd "$work/fixture/nightly.c"
    cp -- "$here/status42.c" "$work/fixture"
    (
        cd -- "$work"
        sha256sum fixture/* procbench corpus/MANIFESTS.sha256 corpus/provenance/gnu17-pinned-predefines.txt
    ) > "$work/prepared.sha256"
}

# Require one online CPU per physical package/core ID and preserve the caller's ordering.
select_cpus()
{
    local selection=$1 cpu socket core online range lo hi
    local -A topology=() seen=()
    local -a ordered permitted
    [[ "$selection" =~ ^(0|[1-9][0-9]*)(,(0|[1-9][0-9]*))*$ ]] || die "invalid CPU list"
    IFS=, read -r -a ordered <<< "$selection"
    allowed=$(taskset -pc "$$")
    allowed=${allowed##*: }
    IFS=, read -r -a permitted <<< "$allowed"
    while IFS=, read -r cpu core socket online; do
        if [[ "$cpu" != \#* && "$online" == Y ]]; then
            topology[$cpu]=$socket:$core
        fi
    done < <(lscpu -p=CPU,CORE,SOCKET,ONLINE)
    for cpu in "${ordered[@]}"; do
        local id=${topology[$cpu]-}
        [[ -n "$id" ]] || die "CPU $cpu is offline or has unknown topology"
        [[ -z "${seen[$id]-}" ]] || die "CPU $cpu shares a physical core with another selection"
        seen[$id]=1
        for range in "${permitted[@]}"; do
            lo=${range%-*}
            hi=${range#*-}
            if (( cpu >= lo && cpu <= hi )); then break; fi
        done
        (( cpu >= lo && cpu <= hi )) || die "CPU $cpu is outside this session's affinity"
    done
    lanes=${#ordered[@]}
    [[ ",$supported," == *",$lanes,"* ]] || die "case $case_id supports core counts $supported"
    first=${ordered[0]}
}

recipe()
{
    local fixture=$prepared/fixture musl=$corpus/libc/musl sqlite=$corpus/sqlite
    local -a frozen=(-std=gnu17 -nostdinc -isystem "$corpus/headers/usr/lib/clang/23/include"
        -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include")
    flags=(--target=x86_64-linux-gnu -march=znver5)
    sources=()
    libs=()
    pinned=false
    case "$case_id" in
        startup) ;;
        headers-*) sources=("$fixture/headers.c") ;;
        many-units) sources=("$fixture"/unit-??.c "$fixture/unit-main.c") ;;
        sqlite-object|sqlite-debug)
            flags+=("${frozen[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0
                -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite")
            sources=("$sqlite/sqlite3.c")
            pinned=true
            ;;
        sqlite-shell)
            flags+=("${frozen[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MATH_FUNCTIONS "-I$sqlite")
            sources=("$sqlite/shell.c" "$sqlite/sqlite3.c")
            libs=(-lm)
            pinned=true
            ;;
        musl-objects)
            flags+=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
                -I "$musl/arch/x86_64" -I "$musl/arch/generic"
                -I "$corpus/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal"
                -I "$corpus/musl-generated/obj/include" -I "$musl/include")
            while read -r source; do sources+=("$musl/$source"); done < "$here/musl-sources.txt"
            ;;
        buster-check) flags+=("${frozen[@]}"); sources=("$fixture/nightly.c"); pinned=true ;;
        skewed-units) sources=("$fixture/large.c" "$fixture"/unit-??.c) ;;
        tier1-object|cold-runtime) sources=("$fixture/status42.c") ;;
        *) die "missing recipe for $case_id" ;;
    esac
    if [[ "$mode" != version && "${#sources[@]}" != "$units" ]]; then
        die "recipe and work count disagree for $case_id"
    fi
    outputs=()
    driver=()
    case "$mode" in
        version) driver=(-dumpversion) ;;
        preprocess) outputs=(product.i); driver=(-E -P -o product.i) ;;
        syntax) driver=(-fsyntax-only) ;;
        object) outputs=(product.o); driver=(-c -o product.o) ;;
        debug-object) outputs=(product.o); driver=(-g -c -o product.o) ;;
        tier1-strict-object) outputs=(product.o); driver=(--tier1 --tier1-strict -c -o product.o) ;;
        objects)
            driver=(-c)
            for source in "${sources[@]}"; do
                outputs+=("$(basename -- "${source%.c}").o")
            done
            ;;
        link) outputs=(product); driver=(-o product) ;;
        *) die "missing command for $mode" ;;
    esac
}

arguments()
{
    local cpus=$1 count=$2
    args=("$compiler")
    if [[ "$mode" == version ]]; then
        args+=("${driver[@]}")
    else
        if [[ "$mode" != preprocess ]]; then args+=(--lanes "$count" --lane-cpus "$cpus"); fi
        args+=("${flags[@]}")
        if "$pinned"; then args+=(--predefines "$corpus/provenance/gnu17-pinned-predefines.txt"); fi
        args+=("${driver[@]}" "${sources[@]}" "${libs[@]}")
    fi
}

expect_42()
{
    local rc=0
    "$1" || rc=$?
    [[ "$rc" == 42 ]] || die "expected exit 42 from $1, got $rc"
}

symbols()
{
    # Clang and Buster may encode and lay out sections differently. Compare
    # externally defined names and require actual x86-64 relocatable objects.
    readelf -h "$1" | awk '/Type:.*REL /{r=1} /Machine:.*X86-64/{m=1} END{exit !(r && m)}'
    nm -P -g --defined-only "$1" | awk '{print $1}' | sort -u
}

check_outputs()
{
    local path=$1 output i
    (
        cd -- "$path"
        for output in "${outputs[@]}"; do test -s "$output"; done
        case "$oracle" in
            version-line) printf '0.0.0\n' | cmp - stdout ;;
            expected-preprocessed-tokens)
                "$clang" -fsyntax-only -x c product.i
                tr -d '[:space:]' < product.i > tokens
                tr -d '[:space:]' < "$prepared/fixture/headers.expected" | cmp - tokens
                ;;
            clang-syntax|clang-syntax-and-invalid-control)
                "$clang" --no-default-config "${flags[@]}" -fsyntax-only "${sources[@]}"
                test ! -s stdout
                if [[ "$oracle" == clang-syntax-and-invalid-control ]]; then
                    printf '#include "%s"\n_Static_assert(value_1023 == 0, "portfolio negative control");\n' "${sources[0]}" > invalid.c
                    local rc=0
                    "${args[@]}" invalid.c > invalid.out 2> invalid.err || rc=$?
                    [[ "$rc" == 1 ]] && grep -q 'portfolio negative control' invalid.err
                fi
                ;;
            exit-42)
                if [[ "$mode" == tier1-strict-object ]]; then
                    "$clang" product.o -o probe
                    expect_42 ./probe
                else
                    expect_42 ./product
                fi
                ;;
            sqlite-query|sqlite-query-and-dwarf)
                "$clang" -I "$corpus/sqlite" "$here/sqlite-query.c" product.o -lm -o probe
                ./probe
                if [[ "$oracle" == sqlite-query-and-dwarf ]]; then
                    "${LLVM_DWARFDUMP:-llvm-dwarfdump}" --verify product.o > dwarf.txt
                    readelf -SW product.o | awk '/ \.debug_info /{i=1} / \.debug_line /{l=1} END{exit !(i && l)}'
                fi
                ;;
            clang-elf-symbols)
                for i in "${!sources[@]}"; do
                    output=${outputs[i]}
                    "$clang" --no-default-config "${flags[@]}" -c "${sources[i]}" -o oracle.o
                    symbols oracle.o > oracle.symbols
                    symbols "$output" > "$output.symbols"
                    cmp oracle.symbols "$output.symbols"
                done
                ;;
            sqlite-shell-query)
                ./product -batch -noinit :memory: 'select 6*7, sqlite_version();' > query
                printf '42|3.53.2\n' | cmp - query
                ;;
            *) die "missing output oracle for $case_id" ;;
        esac
    )
}

qualify()
{
    local directory=$1 cpus=$2 count=$3 work=$out/sample
    mkdir -- "$work"
    arguments "$cpus" "$count"
    (
        cd -- "$work"
        mkdir cache
        export XDG_CACHE_HOME=$work/cache
        taskset -c "$cpus" "${args[@]}" > stdout 2> stderr
        check_outputs "$work"
        sha256sum stdout "${outputs[@]}" > output.sha256
    )
    mv -- "$work" "$directory"
}

capture()
{
    local list=$1 rounds=$2 destination=$3
    taskset -c "$first" "$prepared/procbench" --rounds "$rounds" --out "$destination" "$list" > "$destination/observations.tsv" ||
        die "procbench failed, see $destination"
    # procbench records a failing child's status even when the harness exits 0.
    awk -F '\t' -v expected="$rounds" -v need_pmu="${PORTFOLIO_PMU:-0}" -v cold="$cold" '
        NR > 1 {
            if ($6 != 0) failed=1
            if ($5 == 1) warmups++
            else count++
            if (need_pmu && ($21 !~ /^instructions=[1-9][0-9]*$/)) failed=1
        }
        END { exit (failed || count != expected || warmups != (cold ? 0 : expected)) }
    ' "$destination/observations.tsv" || die "incomplete or invalid procbench observations, see $destination"
}

confirm_sample()
{
    local capture_dir=$1 round=$2 sample_number=$3
    (
        cd -- "$out/sample"
        cp -- "$capture_dir/$round-$case_id-$sample_number.0.out" stdout
        sha256sum stdout "${outputs[@]}"
    ) > "$capture_dir/output.sha256"
    cmp "$out/reference/output.sha256" "$capture_dir/output.sha256"
}

summarize()
{
    awk -F '\t' -v work="$units" '$1 != "round" && $5 == 0 {
        printf "settle_ns\t%s\ntotal_cpu_us\t%.0f\nmaxrss_kib\t%s\nwork_units_per_second\t%.3f\n",
            $9, $10+$11+$17+$18, $16, work*1e9/$9
        if ($21 ~ /^instructions=[0-9]+$/) {
            split($21, counter, "=")
            printf "instructions\t%s\n", counter[2]
        }
    }' "$@" | sort -k1,1 -k2,2n | awk -F '\t' '
        function report() {
            if (n) printf "%s\t%d\t%s\t%.3f\t%s\n", metric, n, values[1],
                (values[int((n+1)/2)] + values[int((n+2)/2)])/2, values[n]
            n=0
        }
        BEGIN { print "metric\tsamples\tmin\tmedian\tmax" }
        $1 != metric { report(); metric=$1 }
        { values[++n]=$2 }
        END { report() }
    '
}

parallel_memory()
(
    # A separate observation also charges the harness and the cgroup's file
    # cache. A new leaf limits accounting to this process tree.
    local group
    group=$(mktemp -d -- "$PORTFOLIO_CGROUP/portfolio.XXXXXXXX")
    trap '
        if grep -qx "populated 1" "$group/cgroup.events"; then
            printf "1\n" > "$group/cgroup.kill"
        fi
        rmdir -- "$group"
    ' EXIT
    (
        printf '%s\n' "$BASHPID" > "$group/cgroup.procs"
        exec taskset -c "$first" "$prepared/procbench" \
            --rounds 1 --out "$out/memory" "$out/commands.list"
    ) > "$out/memory/observations.tsv"
    grep -qx 'populated 0' "$group/cgroup.events"
    awk -F '\t' 'NR > 1 && $6 != 0 { failed=1 } END { exit (failed || NR != 3) }' "$out/memory/observations.tsv"
    cat "$group/memory.peak" > "$out/memory/cgroup-peak-bytes"
)

run_case()
{
    local action=$1 selection=$5 row profile cpu governor start
    start=$(date +%s%N)
    case_id=$2
    [[ "$case_id" =~ ^[a-z0-9-]+$ ]] || die 'invalid case name'
    row=$(awk -F '\t' -v id="$case_id" '$1 == id' "$here/cases.tsv")
    [[ -n "$row" && "$row" != *$'\n'* ]] || die "unknown or ambiguous case $case_id"
    IFS=$'\t' read -r case_id profile state mode supported unit units oracle <<< "$row"
    prepared=$(safe_path "$3")
    compiler=$(safe_path "$4")
    out=$(safe_path "$6")
    corpus=$prepared/corpus
    clang=$(command -v "${CLANG:-clang}")
    [[ -x "$compiler" && -x "$prepared/procbench" ]] || die 'compiler or prepared procbench is missing'
    select_cpus "$selection"
    recipe
    if [[ "$action" == run ]]; then
        [[ ${PORTFOLIO_SOURCE:-} =~ ^[0-9a-f]{40}$ && ${PORTFOLIO_BUILD_CONFIG:-} =~ ^[0-9a-f]{64}$ ]] ||
            die 'run requires PORTFOLIO_SOURCE and PORTFOLIO_BUILD_CONFIG digests'
    fi
    mkdir -- "$out"
    (cd -- "$prepared" && sha256sum --strict --check --status prepared.sha256)
    {
        printf 'portfolio\tv1\ncase\t%s\nstate\t%s\nwork\t%s %s\n' "$case_id" "$state" "$units" "$unit"
        printf 'requested_cores\t%s\ncpus\t%s\nallowed_cpus\t%s\n' "$lanes" "$selection" "$allowed"
        printf 'compiler_sha256\t%s\nprepared_sha256\t%s\n' "$(hash "$compiler")" "$(hash "$prepared/prepared.sha256")"
        printf 'source\t%s\nbuild_config\t%s\n' "${PORTFOLIO_SOURCE:-unknown}" "${PORTFOLIO_BUILD_CONFIG:-unknown}"
        printf 'catalogue_sha256\t%s\nharness_sha256\t%s\n' "$(hash "$here/cases.tsv")" "$(hash "$here/portfolio.sh")"
        printf 'pmu\t%s\n' "${PORTFOLIO_PMU:-0}"
        printf 'source_date_epoch\t%s\nexit_helper\t%s\nhuge_pages\t%s\n' "$SOURCE_DATE_EPOCH" "${BUSTER_EXIT_HELPER:-default}" "${BUSTER_HUGE_PAGES:-default}"
        (cd -- "$here" && sha256sum generated.sha256 generate.c musl-sources.txt sqlite-query.c)
        printf 'oracle_tool_sha256\t%s\n' "$(hash "$clang")"
        "$clang" --version
        printf 'output_fs\t%s\n' "$(stat -f -c %T "$out")"
        lscpu
        lscpu -p=CPU,CORE,SOCKET,ONLINE
        printf 'smt_active\t%s\n' "$(cat /sys/devices/system/cpu/smt/active)"
        cat /sys/kernel/mm/transparent_hugepage/enabled
        for cpu in ${selection//,/ }; do
            governor=/sys/devices/system/cpu/cpu$cpu/cpufreq/scaling_governor
            if [[ -r "$governor" ]]; then printf 'cpu%s_governor\t%s\n' "$cpu" "$(cat "$governor")"; fi
        done
        uname -srv
    } > "$out/identity.txt"
    qualify "$out/reference" "$first" 1
    if [[ "$lanes" != 1 ]]; then
        qualify "$out/selected" "$selection" "$lanes"
        cmp "$out/reference/output.sha256" "$out/selected/output.sha256"
    fi
    printf '%s\n' "$(( $(date +%s%N) - start ))" > "$out/qualification-ns"
    if [[ "$action" == check ]]; then return; fi

    [[ $(stat -f -c %T "$out") == tmpfs ]] || die 'v1 timing uses tmpfs outputs'
    [[ ${PORTFOLIO_PMU:-0} == [01] ]] || die 'PORTFOLIO_PMU must be 0 or 1'
    arguments "$selection" "$lanes"
    cold=0
    local work=$out/sample cycles=9 options sample capture_dir
    local -a records=()
    mkdir -- "$work"
    export XDG_CACHE_HOME=$work/cache
    options="dir=$work,cpus=${selection//,/+},capture,runs=1,warmups=1"
    if [[ "$state" == cold-runtime-cache ]]; then
        cold=1
        options="dir=$work,cpus=${selection//,/+},capture,runs=1"
        cycles=5
    fi
    if [[ ${PORTFOLIO_PMU:-0} == 1 ]]; then options+=,events=instructions; fi
    {
        printf '%s|%s|' "$case_id" "$options"
        local IFS=' '
        printf '%s\n' "${args[*]}"
    } > "$out/commands.list"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu > "$out/busy-before"
    cat /proc/loadavg > "$out/load-before"
    if [[ "$cold" == 1 ]]; then
        for ((sample = 1; sample <= cycles; sample++)); do
            # Keep cold cache removal and output cleanup outside the timed process.
            rm -rf -- "$XDG_CACHE_HOME"
            rm -f -- "$work/product"
            # Keep one raw TSV and one capture directory per cold observation.
            capture_dir=$out/sample-$sample
            mkdir -- "$capture_dir"
            capture "$out/commands.list" 1 "$capture_dir"
            confirm_sample "$capture_dir" 1 0
            records+=("$capture_dir/observations.tsv")
        done
    else
        capture "$out/commands.list" "$cycles" "$out"
        confirm_sample "$out" "$cycles" 1
        records+=("$out/observations.tsv")
    fi
    summarize "${records[@]}" > "$out/summary.tsv"
    if [[ -n ${PORTFOLIO_CGROUP:-} ]]; then
        [[ "$cold" == 0 ]] || die 'aggregate memory collection uses the warm recipe'
        mkdir -- "$out/memory"
        parallel_memory
    fi
    cat /proc/loadavg > "$out/load-after"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu > "$out/busy-after"
    printf '%s\n' "$(( $(date +%s%N) - start ))" > "$out/block-ns"
    touch "$out/complete"
}

case "${1-}" in
    list)
        [[ $# -le 2 ]] || die "$usage"
        case "${2-}" in
            '') cat "$here/cases.tsv" ;;
            nightly|targeted) awk -F '\t' -v profile="$2" 'NR == 1 || $2 == profile' "$here/cases.tsv" ;;
            *) die "$usage" ;;
        esac
        ;;
    prepare) [[ $# == 4 ]] || die "$usage"; prepare "$2" "$3" "$4" ;;
    check|run)
        [[ $# == 6 ]] || die "$usage"
        # One process group for the whole block, including the compiler and
        # its children. Nested timeouts would create separate groups.
        exec timeout --kill-after=5s 180s bash "$here/portfolio.sh" _block "$@"
        ;;
    _block) shift; run_case "$@" ;;
    *) die "$usage" ;;
esac
