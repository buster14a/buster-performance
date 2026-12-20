#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/5221-neon/scripts/common.sh"

mkdir -p "$ROOT/results/lex_only" "$ROOT/logs/lex_only"

run_corpus_4way() {
    local corpus="$1"
    local reps="$2"
    local out_tsv="$ROOT/results/lex_only/${corpus}.txt"
    local logf="$ROOT/logs/lex_only/${corpus}.log"
    : > "$out_tsv"
    : > "$logf"

    # Separate short lock hold per placement so no lock hold exceeds ~20-35 s
    for pad in 0 1040 2080; do
        run_locked "Wavefront #5221 9700X lex-only 4-way ${corpus} p${pad}" 120 "$logf" bash -c "
set -euo pipefail
source \"\$HOME/buster-fast-bench/5221-neon/scripts/common.sh\"
log_host_snap \"before_lexonly_${corpus}_p${pad}\" \"$logf\"
setup_corpus_vars \"$corpus\"
cd \"\$CORP_CWD\"
# Interleave stock -> guard16 -> drop2nd -> masked16 -> masked16 -> drop2nd -> guard16 -> stock (ABBA balanced!)
for pass in 1 2; do
    if [[ \$pass == 1 ]]; then
        order=(stock guard16 drop2nd masked16)
    else
        order=(masked16 drop2nd guard16 stock)
    fi
    for v in \"\${order[@]}\"; do
        line=\$(taskset -c 2 \"\$ROOT/bin/buster-wf-stq-\${v}-p${pad}\" --lex-only-perf \"$reps\" \"\${CORP_FILES[0]}\" \"\${CORP_FLAGS[@]}\")
        echo \"variant=\$v pad=$pad pass=\$pass \$line\" >> \"$out_tsv\"
    done
done
log_host_snap \"after_lexonly_${corpus}_p${pad}\" \"$logf\"
"
    done
}

# Run across all 5 real single/unity corpora + 2 synthetic dense fixtures
for spec in "sqlite3:20" "shell:30" "radbin:20" "lnk:20" "raddbg:10" "dense_punct:40" "mixed_density:40"; do
    c="${spec%%:*}"
    r="${spec##*:}"
    run_corpus_4way "$c" "$r"
done
echo "LEX_ONLY_4WAY_DONE"
