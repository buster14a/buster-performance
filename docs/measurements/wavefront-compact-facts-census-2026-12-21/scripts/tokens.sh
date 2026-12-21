#!/usr/bin/env bash
# tokens.sh: builds buster-wf (census driver) and sums each corpus's token counts. Run under exclusive.sh.
set -euo pipefail
source "$(dirname "$0")/corpus.sh"
if [ ! -x "$BIN/buster-wf" ]; then
  "$CLANG" -O3 -gline-tables-only -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -no-pie -I"$WORK/src/src" "$WORK/src/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf" -lm
fi
mkdir -p "$WORK/raw/tokens"
for corpus in sqlite3 raddbg lua33 musl1336; do
  TMP="/dev/shm/facts_tok_${corpus}_$$"; mkdir -p "$TMP"
  set_corpus "$corpus"
  out="$WORK/raw/tokens/$corpus.txt"; : > "$out"
  # Split ARGS into options and units (.c files after the last option).
  opts=(); units=()
  skip=0
  for a in "${ARGS[@]}"; do
    if [ "$skip" = 1 ]; then skip=0; continue; fi
    case "$a" in
      -o) skip=1 ;;
      -c|-w|-O0|-mcx16|-ffreestanding|-std=*) ;;
      -isystem) opts+=("-I"); ;;
      *.c) units+=("$a") ;;
      *) opts+=("$a") ;;
    esac
  done
  for u in "${units[@]}"; do
    (cd "$RUNDIR" && "$BIN/buster-wf" --census --no-write "${opts[@]}" -c "$u" 2>&1 | grep -E '^summary:|^7\. file_scope|^8\. locals|^4\. members|^3\. calls|^2\. records|^   by_ty' >> "$out") || echo "FAIL $u" >> "$out"
  done
  awk -v c="$corpus" '/^summary:/ { for (i = 1; i <= NF; i++) { split($i, kv, "="); if (kv[1] == "expanded_toks") e += kv[2]; if (kv[1] == "func_body_toks") f += kv[2]; if (kv[1] == "funcs") n += kv[2]; if (kv[1] == "src_bytes") b += kv[2]; } u += 1 } /^FAIL/ { bad += 1 } END { printf "%s units=%d src_bytes=%d expanded_toks=%d func_body_toks=%d funcs=%d fail=%d\n", c, u, b, e, f, n, bad }' "$out"
  rm -rf "$TMP"
done
