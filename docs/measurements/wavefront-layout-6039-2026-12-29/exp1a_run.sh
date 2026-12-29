#!/usr/bin/env bash
set -euo pipefail
D="$HOME/buster-fast-bench/6039-agy"
I="$D/wavefront-inputs"
K="/dev/shm/agy-6039-$$"
mkdir -p "$K"
trap 'rm -rf "$K"' EXIT

OUT="$D/out/exp1a.tsv"
META="$D/out/exp1a.meta.txt"
mkdir -p "$D/out"

{
  echo "=== START $(date -u +%FT%TZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} > "$META"

ARMS=(4c4e_p0 ce0c_p0 ce0c_p528 ce0c_wfe_match ce0c_wfe_528 ce0c_hot_528_only ce0c_hot_528_fe4k ce0c_hotbe_528 ce0c_hotencfe_528)
N=${#ARMS[@]}

# Precompute file lists for lua33 and musl1336 (matching corpora.h)
mapfile -t LUA_SRCS < <(find "$I/lua/src" -maxdepth 1 -name '*.c' ! -name 'luac.c' | sort)
mapfile -t MUSL_SRCS < <(find "$I/corpus/libc/musl/src" -name '*.c' | sort)
echo "lua_units=${#LUA_SRCS[@]} musl_units=${#MUSL_SRCS[@]}" >> "$META"

# Build fixed-length copy paths & output dirs
for i in $(seq 0 $((N - 1))); do
  printf -v idx "%02d" "$i"
  mkdir -p "$K/d_${idx}"
done

E1="instructions:u,cycles:u,branches:u,branch-misses:u,task-clock"
E2="ic_cache_fill_l2:u,ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u,de_no_dispatch_per_slot.no_ops_from_frontend:u"

printf 'corpus\tround\tarm\tpass\tevent\tvalue\trunning_pct\n' > "$OUT"

run_one() {
  local corpus="$1" round="$2" i="$3" bin="$4" pass="$5" reps="$6" ev="$7"
  local idx
  printf -v idx "%02d" "$i"
  local outf="$K/o_${idx}.o"
  local outd="$K/d_${idx}"
  local st="$K/st.csv"
  local rc=0
  case "$corpus" in
    sqlite3)
      perf stat -x, -r "$reps" -e "$ev" -- taskset -c 2 "$bin" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$I/corpus/sqlite" "$I/corpus/sqlite/sqlite3.c" -o "$outf" > /dev/null 2> "$st" || rc=$?
      ;;
    shell)
      perf stat -x, -r "$reps" -e "$ev" -- taskset -c 2 "$bin" -w -c "-I$I/corpus/sqlite" "$I/corpus/sqlite/shell.c" -o "$outf" > /dev/null 2> "$st" || rc=$?
      ;;
    lua33)
      (cd "$outd" && perf stat -x, -r "$reps" -e "$ev" -- taskset -c 2 "$bin" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_SRCS[@]}" > /dev/null 2> "$st") || rc=$?
      ;;
    musl1336)
      (cd "$outd" && perf stat -x, -r "$reps" -e "$ev" -- taskset -c 2 "$bin" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
        "-I$I/corpus/libc/musl/arch/x86_64" "-I$I/corpus/libc/musl/arch/generic" \
        "-I$I/corpus/musl-generated/obj/src/internal" "-I$I/corpus/libc/musl/src/include" \
        "-I$I/corpus/libc/musl/src/internal" "-I$I/corpus/musl-generated/obj/include" \
        "-I$I/corpus/libc/musl/include" -c "${MUSL_SRCS[@]}" > /dev/null 2> "$st") || rc=$?
      ;;
  esac
  if [ "$rc" -ne 0 ]; then
    echo "FAILED corpus=$corpus round=$round arm=${ARMS[$i]} pass=$pass rc=$rc" >&2
    cat "$st" >&2
    exit 1
  fi
  awk -F, -v c="$corpus" -v r="$round" -v a="${ARMS[$i]}" -v p="$pass" '
    NF >= 5 && $1 != "" { printf "%s\t%s\t%s\t%s\t%s\t%s\t%s\n", c, r, a, p, $3, $1, $5 }
  ' "$st" >> "$OUT"
}

run_corpus() {
  local corpus="$1" rounds="$2" r1="$3" r2="$4"
  # Untimed warm-up of corpus inputs
  cp "$D/bin/exp1a/${ARMS[0]}" "$K/b_00"
  run_one "$corpus" 0 0 "$K/b_00" 0 1 "cycles:u"
  rm -f "$K/b_00"
  for round in $(seq 1 "$rounds"); do
    # Fresh copies each round, alternating order
    if (( round % 2 == 1 )); then
      order=($(seq 0 $((N - 1))))
    else
      order=($(seq $((N - 1)) -1 0))
    fi
    for i in "${order[@]}"; do
      printf -v idx "%02d" "$i"
      cp "$D/bin/exp1a/${ARMS[$i]}" "$K/b_${idx}"
      run_one "$corpus" "$round" "$i" "$K/b_${idx}" 1 "$r1" "$E1"
      run_one "$corpus" "$round" "$i" "$K/b_${idx}" 2 "$r2" "$E2"
      rm -f "$K/b_${idx}"
    done
  done
}

run_corpus sqlite3 12 6 4
run_corpus shell   10 6 4
run_corpus lua33   10 5 3
run_corpus musl1336 6 2 2

{
  echo "=== END $(date -u +%FT%TZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} >> "$META"
echo "EXP1A_DONE"
