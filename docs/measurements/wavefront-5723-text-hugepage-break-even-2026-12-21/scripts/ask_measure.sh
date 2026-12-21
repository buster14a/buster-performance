#!/usr/bin/env bash
set -euo pipefail
W=$HOME/buster-fast-bench/5723-opencode-deepseek
. "$W/scripts/corpus.sh"
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
RES=$W/res/ask; rm -rf "$RES"; mkdir -p "$RES/raw" "$W/seq"
bash "$W/scripts/build_ask.sh" > "$RES/build.log" 2>&1
nm -n "$W/bin/askA_ask" > "$RES/askA_ask.nm"
nm -n "$W/bin/askA_nop" > "$RES/askA_nop.nm"
readelf -lW "$W/bin/askA_ask" > "$RES/askA_ask.phdr"
readelf -lW "$W/bin/askA_nop" > "$RES/askA_nop.phdr"
echo "=== nm hot check ask vs nop"
diff <(grep -E ' (wf_eval_expr|wf_lower_function_body_fast|wf_lex_tile_core|wf_encode_flush|wf_cc_start|wf_ask_entry)$' "$RES/askA_ask.nm") <(grep -E ' (wf_eval_expr|wf_lower_function_body_fast|wf_lex_tile_core|wf_encode_flush|wf_cc_start|wf_ask_entry)$' "$RES/askA_nop.nm") || true
diff "$RES/askA_ask.phdr" "$RES/askA_nop.phdr" || true
fsync1() { python3 -c 'import os,sys; fd=os.open(sys.argv[1],os.O_RDONLY); os.fsync(fd); os.close(fd)' "$1"; }

echo "=== prepare steady-state collapsed copies"
rm -rf "$W/askarms"; mkdir -p "$W/askarms"
for arm in ask nop; do
  src="$W/bin/askA_$arm"
  for c in c0 c1 c2 c3 c4 c5; do
    mkdir -p "$W/askarms/$arm/$c"
    cat "$src" > "$W/askarms/$arm/$c/wf-cc"
    chmod 755 "$W/askarms/$arm/$c/wf-cc"
  done
done
sync
for arm in ask nop; do for c in c0 c1 c2 c3 c4 c5; do fsync1 "$W/askarms/$arm/$c/wf-cc"; done; done
for arm in ask nop; do for c in c0 c1 c2 c3 c4 c5; do
  "$W/bin/thpfile" -t -q -a 1 -o 0 -n 0x200000 "$W/askarms/$arm/$c/wf-cc"
done; done
echo "collapsed copies prepare ok" > "$RES/collapse_verify.txt"

echo "=== steady-state ask overhead on collapsed copies (intx)"
OUT=/dev/shm/5723/ask; mkdir -p "$OUT"; args_for intx; cd "$RUNDIR"
for repeat in 1 2; do for copy in c0 c1 c2 c3 c4 c5; do for arm in ask nop; do
  "$W/askarms/$arm/$copy/wf-cc" "${ARGS[@]}" >/dev/null 2>&1
done; done; done
EV=cycles:u,cycles:k,instructions:u,instructions:k,page-faults
for round in 1 2 3 4; do
  for ci in 0 1 2 3 4 5; do
    copy="c$ci"
    for ai in 0 1; do
      if [ $(( (ci + round + ai) % 2 )) = 0 ]; then arm=ask; else arm=nop; fi
      perf stat -a -C 2 -x, -r 1 -e "$EV" -o "$RES/raw/intx_r${round}_${arm}_${copy}.csv" -- \
        taskset -c 2 "$W/bin/spawnn2" 2000 "$W/askarms/$arm/$copy/wf-cc" "${ARGS[@]}" >/dev/null 2>&1
    done
  done
done

echo "=== fresh-file self-ask transition, compile 1..3 (intx)"
# 8 fresh pairs, alternating which arm runs first.
for i in 0 1 2 3 4 5 6 7; do
  for arm in ask nop; do
    mkdir -p "$W/seq/$arm/c$i"
    cat "$W/bin/askA_$arm" > "$W/seq/$arm/c$i/wf-cc"
    chmod 755 "$W/seq/$arm/c$i/wf-cc"
  done
done
sync
for i in 0 1 2 3 4 5 6 7; do for arm in ask nop; do fsync1 "$W/seq/$arm/c$i/wf-cc"; done; done
for step in 1 2 3; do
  for i in 0 1 2 3 4 5 6 7; do
    for k in 0 1; do
      if [ $(( (i + step + k) % 2 )) = 0 ]; then arm=ask; else arm=nop; fi
      perf stat -a -C 2 -x, -r 1 -e "$EV" -o "$RES/raw/seq_s${step}_${arm}_c${i}.csv" -- \
        taskset -c 2 "$W/bin/spawnn2" 1 "$W/seq/$arm/c$i/wf-cc" -c "$W/small/intx.c" -o /dev/shm/5723/seq.o >/dev/null 2>&1
    done
  done
done
echo "=== FilePmdMapped after transition (ask vs nop)"
for i in 0 1; do
  echo -n "ask c$i: "; "$W/bin/thpfile" -t -a 0 "$W/seq/ask/c$i/wf-cc" || true
  echo -n "nop c$i: "; "$W/bin/thpfile" -t -a 0 "$W/seq/nop/c$i/wf-cc" || true
done

echo "=== install-step helper collapse whole process, balanced fresh copies"
printf 'idx\tmode\tuser\tkernel\tinstr_u\tinstr_k\tfaults\n' > "$RES/install_pairs.tsv"
mkdir -p "$W/probe/inst"
for idx in 1 2 3 4 5 6 7 8; do
  if [ $(( idx % 2 )) = 0 ]; then modes="0 1"; else modes="1 0"; fi
  for mode in $modes; do
    f="$W/probe/inst/i${idx}_m${mode}"
    echo "$idx $mode $f" >> "$RES/install_index.txt"
    cat "$W/bin/buster-wf-cc-thpA" > "$f"
    chmod 755 "$f"
  done
done
sync
for f in "$W"/probe/inst/i*; do fsync1 "$f"; done
: > "$RES/install_index.txt"
for idx in 1 2 3 4 5 6 7 8; do
  if [ $(( idx % 2 )) = 0 ]; then modes="0 1"; else modes="1 0"; fi
  for mode in $modes; do
    f="$W/probe/inst/i${idx}_m${mode}"
    perf stat -a -C 2 -x, -r 1 -e "$EV" -o "$RES/raw/inst_${idx}_${mode}.csv" -- \
      taskset -c 2 "$W/bin/thpfile" -t -q -a "$mode" "$f" >/dev/null 2>&1 || true
    awk -F, -v i="$idx" -v m="$mode" '
      $3=="cycles:u"{u=$1} $3=="cycles:k"{k=$1} $3=="instructions:u"{iu=$1}
      $3=="instructions:k"{ik=$1} $3=="page-faults"{f=$1}
      END{printf "%s\t%s\t%s\t%s\t%s\t%s\t%s\n", i,m,u,k,iu,ik,f}
    ' "$RES/raw/inst_${idx}_${mode}.csv" >> "$RES/install_pairs.tsv"
  done
done
cat "$RES/install_pairs.tsv"
echo DONE
