#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")" && pwd)
cd "$root"
export EXCLUSIVE_OWNER=codex-3909
export EXCLUSIVE_TITLE="Tier 1 dispatch alignment (#3909)"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3909
lock="$HOME/buster-fast-bench/exclusive.sh"
scripts=(calls tables strings arithmetic closures)
sqlite=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
expected_hash='Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739'
files=(lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate
       lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib
       loadlib loslib lstrlib ltablib lutf8lib linit lua)
variants=(base aligned)
if [[ ${2:-} == st ]]; then
    variants+=(entry)
fi

busy() {
    {
        printf '%s %s\n' "$(date -u +%FT%TZ)" "$*"
        cat /proc/loadavg
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8 || true
    } >> results/busy.txt
}

make_layouts() {
    local program=$1 variant=$2 file order index pad
    mkdir -p exe pad
    if [[ $program == st ]]; then
        for index in {0..31}; do
            pad=$((528 * index))
            printf '\t.text\n\t.skip %d, 0xcc\n' "$pad" | cc -c -x assembler -o "pad/$index.o" -
            cc -o "exe/st-$variant-$index" "./pad/$index.o" "./$variant/speedtest1.o" -lm
        done
    else
        local objects=()
        while read -r index order; do
            objects=()
            for file in $order; do
                if [[ $file == lvm ]]; then
                    objects+=("./$variant/lvm.o")
                else
                    objects+=("./original/$file.o")
                fi
            done
            cc -o "exe/lua-$variant-$index" "${objects[@]}" -lm -ldl
        done < results/orders.txt
    fi
}

facts() {
    local program=$1 variant=$2 binary function
    if [[ $program == st ]]; then
        function=sqlite3VdbeExec
    else
        function=luaV_execute
    fi
    for binary in exe/"$program-$variant-"*; do
        nm -nS --defined-only "$binary" |
            gawk -v path="$binary" -v symbol="$function" -v build="$variant" '
                $NF == symbol { origin = strtonum("0x" $1); size = strtonum("0x" $2) }
                $NF ~ /^buster3909_begin_/ { key = substr($NF, 18); start[key] = strtonum("0x" $1) }
                $NF ~ /^buster3909_end_/ { key = substr($NF, 16); stop[key] = strtonum("0x" $1) }
                END {
                    if (!origin || !size || length(start) == 0 || length(start) != length(stop)) exit 2
                    for (key in start) {
                        fits = int(start[key] / 64) == int((stop[key] - 1) / 64)
                        printf "%s\t%s\t%x\t%d\t%x\t%d\t%d\n", path, key, origin, size, start[key], stop[key] - start[key], fits
                        if (start[key] < origin || stop[key] > origin + size || stop[key] <= start[key] ||
                            !fits && build != "base" || (build == "aligned" && origin % 64 != 0) || origin % 16 != 0) failed = 1
                    }
                    exit failed
                }' | sort -t $'\t' -k2,2n
    done
}

run_one() {
    local program=$1 variant=$2 layout=$3 script=$4 round=$5 temp=$6
    local binary="$root/exe/$program-$variant-$layout"
    local counters="$temp/perf.txt" out="$temp/out.txt" stat="0"
    local cmd=(taskset -c 2)
    if [[ $round != 0 ]]; then
        cmd+=(perf stat -x, -e cycles:u,instructions:u -o "$counters" --)
    fi
    if [[ $program == st ]]; then
        local db
        db=$(mktemp -d /dev/shm/st3909.XXXXXX)
        mkdir "$db/db" "$db/tmp"
        if [[ $round == 0 ]]; then
            (cd "$db/db" && SQLITE_TMPDIR="$db/tmp" "${cmd[@]}" "$binary" "${sqlite[@]}" --verify speedtest1.db) > "$out" 2>&1 || stat=$?
            grep -Fxq "$expected_hash" "$out" || stat=99
        else
            (cd "$db/db" && SQLITE_TMPDIR="$db/tmp" "${cmd[@]}" "$binary" "${sqlite[@]}" speedtest1.db) > "$out" 2>&1 || stat=$?
        fi
        rm -rf "$db"
    else
        (cd "$root/inputs/lua" && "${cmd[@]}" "$binary" "$script.lua") > "$out" 2>&1 || stat=$?
        cmp -s "$out" "$root/inputs/ref/$script-clang0.out" || stat=99
    fi
    if [[ $stat != 0 ]]; then
        cat "$out" >&2
        printf '%s %s %s %s %s failed (%s)\n' "$program" "$layout" "$round" "$variant" "$script" "$stat" >&2
        return 1
    fi
    if [[ $round == 0 ]]; then
        printf '%s\t%s\t%s\t%s\n' "$program" "$layout" "$variant" "$script" >> results/checks.tsv
    else
        awk -F, -v label="$program"$'\t'"$layout"$'\t'"$round"$'\t'"$variant"$'\t'"$script" '
            $3 == "cycles:u" && $1 ~ /^[0-9]+$/ && $5 + 0 == 100 { cycles = $1 }
            $3 == "instructions:u" && $1 ~ /^[0-9]+$/ && $5 + 0 == 100 { instructions = $1 }
            END {
                if (!cycles || !instructions) exit 2
                printf "%s\t%s\t%s\n", label, cycles, instructions
            }' "$counters" >> results/runs.tsv || { cat "$counters" >&2; return 1; }
    fi
}

round() (
    local program=$1 number=$2 layout script index first rotation position variant temp
    local count=32 workloads=(st)
    if [[ $program == lua ]]; then
        count=33
        workloads=("${scripts[@]}")
    fi
    temp=$(mktemp -d)
    trap 'rm -rf "$temp"' EXIT
    busy "$program $number start"
    for ((layout = 0; layout < count; layout++)); do
        index=0
        for script in "${workloads[@]}"; do
            rotation=$((number + layout + index))
            first=$((rotation % ${#variants[@]}))
            for ((position = 0; position < ${#variants[@]}; position++)); do
                variant=$(((first + position) % ${#variants[@]}))
                if ((rotation / ${#variants[@]} % 2)); then
                    variant=$(((first + ${#variants[@]} - position) % ${#variants[@]}))
                fi
                run_one "$program" "${variants[variant]}" "$layout" "$script" "$number" "$temp"
            done
            index=$((index + 1))
        done
    done
    busy "$program $number end"
    printf '%s %s %s complete\n' "$(date -u +%FT%TZ)" "$program" "$number"
)

case "${1:-}" in
    prepare)
        mkdir -p results
        printf '0 %s\n' "${files[*]}" > results/orders.txt
        for index in {1..32}; do
            order=$(printf '%s\n' "${files[@]}" | shuf --random-source=<(yes "$index") | paste -sd ' ')
            printf '%s %s\n' "$index" "$order" >> results/orders.txt
        done
        printf 'program\tlayout\tround\tvariant\tscript\tcycles\tinstructions\n' > results/runs.tsv
        printf 'program\tlayout\tvariant\tscript\n' > results/checks.tsv
        printf 'binary\tspan\tentry\tfunction_bytes\tstart\tspan_bytes\tone_line\n' > results/layout.tsv
        ;;
    link)
        busy "$2 links start"
        for variant in "${variants[@]}"; do
            make_layouts "$2" "$variant"
            facts "$2" "$variant" >> results/layout.tsv
        done
        busy "$2 links end"
        ;;
    round) round "$2" "$3" ;;
    run)
        program=$2
        "$lock" timeout -k 5 240 "$0" link "$program"
        for ((number = 0; number <= $3; number++)); do
            "$lock" timeout -k 5 240 "$0" round "$program" "$number"
        done
        ;;
    *) exit 2 ;;
esac
