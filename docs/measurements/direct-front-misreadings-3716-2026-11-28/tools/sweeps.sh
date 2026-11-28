#!/bin/bash
# sweeps.sh OUT: every sweep text (sweep_tail_span.py, sweep_boundaries.py, sweep_contexts.py) through clangcmp.sh with
# the head and the base front's tokdump (TOK=tokdump-head, tokdump-base); OUT/head.txt and OUT/base.txt, a line a text.
T=$(cd "$(dirname "$0")" && pwd)
out=$(realpath -m "$1"); mkdir -p "$out/texts"
python3 -I "$T/sweep_tail_span.py" "$out/texts" > /dev/null
python3 -I "$T/sweep_boundaries.py" "$out/texts"
python3 -I "$T/sweep_contexts.py" "$out/texts"
cd "$out/texts"
for tok in head base; do
  ls *.c | xargs -P 4 -I{} sh -c "echo \"{}: \$(TOK=tokdump-$tok timeout 60 $T/clangcmp.sh {} | cut -c1-240)\"" | sort > "$out/$tok.txt"
done
rm -rf "$out/texts"
for tok in head base; do echo "== $tok"; sed -E 's/^([a-z0-9]+-?[a-zA-Z0-9]*)[-+]?[0-9]*(\.c)?: ([A-Z]+).*/\1 \3/' "$out/$tok.txt" | sort | uniq -c; done
