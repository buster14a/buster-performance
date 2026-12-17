#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
source "$WORK/scripts/corpora.sh"

mkdir -p "$RAW/part_c/pair" "$RAW/locks"

OUT="/dev/shm/wf_5248_part_c1_$$"
rm -rf "$OUT"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT

# 0. Prepare separate 4K (uncollapsed) and 2M (MADV_COLLAPSE FilePmdMapped) inodes of buster-wf-cc-pgo-huge
rm -f "$BIN/buster-wf-cc-pgo-huge-4k" "$BIN/buster-wf-cc-pgo-huge-2m"
cp "$BIN/buster-wf-cc-pgo-huge" "$BIN/buster-wf-cc-pgo-huge-4k"
cp "$BIN/buster-wf-cc-pgo-huge" "$BIN/buster-wf-cc-pgo-huge-2m"
sync "$BIN/buster-wf-cc-pgo-huge-4k" "$BIN/buster-wf-cc-pgo-huge-2m"

RX_OFF=$(readelf -lW "$BIN/buster-wf-cc-pgo-huge-2m" | awk '$1=="LOAD" && $7=="R" && $8=="E" {print $2; exit}')
echo "pgo-huge RX PT_LOAD file offset: $RX_OFF"

run_locked "Part C MADV_COLLAPSE pgo-huge-2m" "$RAW/locks/part_c_collapse.log" bash -c '
    set -euo pipefail
    source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
    RX_OFF="$1"
    taskset -c 2 "$BIN/collapse_text" "$BIN/buster-wf-cc-pgo-huge-2m" "$RX_OFF" 0x200000 > "$RAW/part_c/collapse_verify.txt"
    cat "$RAW/part_c/collapse_verify.txt"
' _ "$RX_OFF"

# 1. Full 1,375/1,375 (.o) SHA-256 byte-identity parity across ALL 10 binaries!
printf "corpus\tunit_count\tstock_p0\tstock_p1040\tstock_p2096\tpgo_p0\tpgo_p1040\tpgo_p2096\tpgosplit_p0\tpgosplit_p1040\tpgosplit_p2096\tpgo_huge_2m\tstatus\n" > "$RAW/part_c/parity_all_variants.tsv"

for c in "${ALL_CORPORA[@]}"; do
    run_locked "Part C SHA-256 parity ($c)" "$RAW/locks/part_c_parity_${c}.log" bash -c '
        set -euo pipefail
        source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
        source "$WORK/scripts/corpora.sh"
        c="$1"; OUT="$2"
        BINS=(
            buster-wf-cc-stock-p0 buster-wf-cc-stock-p1040 buster-wf-cc-stock-p2096
            buster-wf-cc-pgo-p0 buster-wf-cc-pgo-p1040 buster-wf-cc-pgo-p2096
            buster-wf-cc-pgosplit-p0 buster-wf-cc-pgosplit-p1040 buster-wf-cc-pgosplit-p2096
            buster-wf-cc-pgo-huge-2m
        )
        match="FAIL"
        nunits=0
        declare -a HASHES
        for attempt in 1 2 3; do
            HASHES=()
            all_eq=1
            ref=""
            for b in "${BINS[@]}"; do
                d="$OUT/par_${c}_${b}"
                rm -rf "$d"
                corpus_setup "$c" "$d"
                (cd "$d" && taskset -c 2 "$BIN/$b" "${C_ARGS[@]}")
                if [ -z "$ref" ]; then
                    nunits=$(ls -1 "$d"/*.o | wc -l)
                fi
                h=$(cd "$d" && sha256sum *.o | sort -k2 | sha256sum | awk "{print \$1}")
                HASHES+=("$h")
                if [ -z "$ref" ]; then ref="$h"; elif [ "$h" != "$ref" ]; then all_eq=0; fi
            done
            if [ "$all_eq" -eq 1 ]; then match="PASS"; break; fi
            sleep 0.2
        done
        {
            printf "%s\t%s" "$c" "$nunits"
            for h in "${HASHES[@]}"; do printf "\t%s" "$h"; done
            printf "\t%s\n" "$match"
        } >> "$RAW/part_c/parity_all_variants.tsv"
        if [ "$match" != "PASS" ]; then
            echo "PARITY MISMATCH on $c!" >&2
            exit 1
        fi
        echo "PARITY PASS $c ($nunits units)"
    ' _ "$c" "$OUT"
done

# 2a. Paired after-itself wf_bench --pair: stock vs pgo vs pgosplit at ALL 3 placements (p0, p1040, p2096)
for c in "${ALL_CORPORA[@]}"; do
    case "$c" in
        stdio_med) reps=31 ;;
        shell)     reps=21 ;;
        sqlite)    reps=17 ;;
        lua)       reps=17 ;;
        radbin)    reps=17 ;;
        lnk)       reps=15 ;;
        musl)      reps=11 ;;
        raddbg)    reps=11 ;;
    esac

    for pad in 0 1040 2096; do
        run_locked "Part C pair stock/pgo/pgosplit ($c p$pad x$reps)" "$RAW/locks/part_c_pair_${c}_p${pad}.log" bash -c '
            set -euo pipefail
            source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
            source "$WORK/scripts/corpora.sh"
            c="$1"; pad="$2"; reps="$3"; OUT="$4"
            d0="$OUT/pair_${c}_p${pad}_stock"
            d1="$OUT/pair_${c}_p${pad}_pgo"
            d2="$OUT/pair_${c}_p${pad}_pgosplit"
            rm -rf "$d0" "$d1" "$d2"
            corpus_setup "$c" "$d0"; A0=("${C_ARGS[@]}")
            corpus_setup "$c" "$d1"; A1=("${C_ARGS[@]}")
            corpus_setup "$c" "$d2"; A2=("${C_ARGS[@]}")
            if [ "$C_KIND" = "batch" ]; then
                d_b="$OUT/pair_${c}_p${pad}_batch"
                rm -rf "$d_b"; mkdir -p "$d_b"
                (cd "$d_b" && "$BIN/wf_bench" --cpu 2 --reps "$reps" --repeat 2 \
                    --raw "$RAW/part_c/pair/pgo_${c}_p${pad}.raw" \
                    --pair -- \
                    "stock_p${pad}" "$BIN/buster-wf-cc-stock-p${pad}" "${A0[@]}" ::: \
                    "pgo_p${pad}" "$BIN/buster-wf-cc-pgo-p${pad}" "${A1[@]}" ::: \
                    "pgosplit_p${pad}" "$BIN/buster-wf-cc-pgosplit-p${pad}" "${A2[@]}" \
                    > "$RAW/part_c/pair/pgo_${c}_p${pad}.txt")
            else
                "$BIN/wf_bench" --cpu 2 --reps "$reps" --repeat 2 \
                    --raw "$RAW/part_c/pair/pgo_${c}_p${pad}.raw" \
                    --pair -- \
                    "stock_p${pad}" "$BIN/buster-wf-cc-stock-p${pad}" "${A0[@]}" ::: \
                    "pgo_p${pad}" "$BIN/buster-wf-cc-pgo-p${pad}" "${A1[@]}" ::: \
                    "pgosplit_p${pad}" "$BIN/buster-wf-cc-pgosplit-p${pad}" "${A2[@]}" \
                    > "$RAW/part_c/pair/pgo_${c}_p${pad}.txt"
            fi
            rm -rf "$d0" "$d1" "$d2" "$OUT/pair_${c}_p${pad}_batch"
            echo "DONE pair $c p$pad"
        ' _ "$c" "$pad" "$reps" "$OUT"
    done
done

# 2b. Paired after-itself huge-text ceiling: pgo_p0 vs pgo_huge_4k (4K control) vs pgo_huge_2m (FilePmdMapped 2M)
for c in "${ALL_CORPORA[@]}"; do
    case "$c" in
        stdio_med) reps=31 ;;
        shell)     reps=21 ;;
        sqlite)    reps=17 ;;
        lua)       reps=17 ;;
        radbin)    reps=17 ;;
        lnk)       reps=15 ;;
        musl)      reps=11 ;;
        raddbg)    reps=11 ;;
    esac

    run_locked "Part C pair huge-text ($c x$reps)" "$RAW/locks/part_c_huge_${c}.log" bash -c '
        set -euo pipefail
        source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
        source "$WORK/scripts/corpora.sh"
        c="$1"; reps="$2"; OUT="$3"
        d0="$OUT/huge_${c}_pgo"
        d1="$OUT/huge_${c}_4k"
        d2="$OUT/huge_${c}_2m"
        rm -rf "$d0" "$d1" "$d2"
        corpus_setup "$c" "$d0"; A0=("${C_ARGS[@]}")
        corpus_setup "$c" "$d1"; A1=("${C_ARGS[@]}")
        corpus_setup "$c" "$d2"; A2=("${C_ARGS[@]}")
        if [ "$C_KIND" = "batch" ]; then
            d_b="$OUT/huge_${c}_batch"
            rm -rf "$d_b"; mkdir -p "$d_b"
            (cd "$d_b" && "$BIN/wf_bench" --cpu 2 --reps "$reps" --repeat 2 \
                --raw "$RAW/part_c/pair/huge_${c}.raw" \
                --pair -- \
                "pgo_p0" "$BIN/buster-wf-cc-pgo-p0" "${A0[@]}" ::: \
                "pgo_huge_4k" "$BIN/buster-wf-cc-pgo-huge-4k" "${A1[@]}" ::: \
                "pgo_huge_2m" "$BIN/buster-wf-cc-pgo-huge-2m" "${A2[@]}" \
                > "$RAW/part_c/pair/huge_${c}.txt")
        else
            "$BIN/wf_bench" --cpu 2 --reps "$reps" --repeat 2 \
                --raw "$RAW/part_c/pair/huge_${c}.raw" \
                --pair -- \
                "pgo_p0" "$BIN/buster-wf-cc-pgo-p0" "${A0[@]}" ::: \
                "pgo_huge_4k" "$BIN/buster-wf-cc-pgo-huge-4k" "${A1[@]}" ::: \
                "pgo_huge_2m" "$BIN/buster-wf-cc-pgo-huge-2m" "${A2[@]}" \
                > "$RAW/part_c/pair/huge_${c}.txt"
        fi
        rm -rf "$d0" "$d1" "$d2" "$OUT/huge_${c}_batch"
        echo "DONE huge $c"
    ' _ "$c" "$reps" "$OUT"
done
echo "=== PART C1 PAIR COMPLETE ==="
