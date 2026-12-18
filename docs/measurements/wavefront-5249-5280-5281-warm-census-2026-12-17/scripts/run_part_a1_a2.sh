#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/census-5249-warm-stack"
BIN="$BASE/bin"
MAN="$BASE/manifests"
OUT="$BASE/out/part_a1_a2"
SHM="/dev/shm/census_5249"
mkdir -p "$OUT"
rm -rf "$SHM"
for c in musl lua ctest sqlite3 shell raddbg radbin; do
  mkdir -p "$SHM/${c}_cold" "$SHM/${c}_batch1" "$SHM/${c}_batch8" "$SHM/${c}_warm" "$SHM/${c}_cli"
done

LOG="$OUT/part_a1_a2.log"
: > "$LOG"

run_case() {
  local tag="$1" cpus="$2" jobs="$3" thp="$4" reps="$5" perf_reps="$6" manfile="$7"
  local thp_flag=""
  if [ "$thp" = "off" ]; then thp_flag="--thp-off"; fi
  "$BASE/run_locked.sh" "a12_${tag}" 180 bash -c "
    set -euo pipefail
    '$BIN/jobrunner' --cmd-file '$manfile' -j '$jobs' --cpus '$cpus' --warmup 1 --reps '$reps' $thp_flag --label '${tag}'
    python3 '$BASE/perf_wrap.py' '$cpus' '${tag}_x${perf_reps}' '$OUT/perf_${tag}.json' \
      '$BIN/jobrunner' --cmd-file '$manfile' -j '$jobs' --cpus '$cpus' --warmup 0 --reps '$perf_reps' $thp_flag --label '${tag}_perf'
  " | tee -a "$LOG"
}

# === A.1 Cold 1-process-per-TU (1c CPU 2, THP=on & THP=off) ===
run_case "a1_musl_1c_thp_on"     "2"   1 on  5 1 "$MAN/musl_pertu_cold.tsv"
run_case "a1_musl_1c_thp_off"    "2"   1 off 5 1 "$MAN/musl_pertu_cold.tsv"
run_case "a1_lua_1c_thp_on"      "2"   1 on  9 3 "$MAN/lua_pertu_cold.tsv"
run_case "a1_lua_1c_thp_off"     "2"   1 off 9 3 "$MAN/lua_pertu_cold.tsv"
run_case "a1_ctest_1c_thp_on"    "2"   1 on  9 3 "$MAN/ctest_pertu_cold.tsv"
run_case "a1_ctest_1c_thp_off"   "2"   1 off 9 3 "$MAN/ctest_pertu_cold.tsv"
run_case "a1_sqlite3_1c_thp_on"  "2"   1 on  9 3 "$MAN/sqlite3_pertu_cold.tsv"
run_case "a1_sqlite3_1c_thp_off" "2"   1 off 9 3 "$MAN/sqlite3_pertu_cold.tsv"
run_case "a1_raddbg_1c_thp_on"   "2"   1 on  7 3 "$MAN/raddbg_pertu_cold.tsv"
run_case "a1_raddbg_1c_thp_off"  "2"   1 off 7 3 "$MAN/raddbg_pertu_cold.tsv"

# Record reference SHA-256 of ALL 1,591 stock cold .o outputs!
(
  cd "$SHM"
  for c in musl lua ctest sqlite3 raddbg; do
    (cd "${c}_cold" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${c}/|")
  done
) > "$OUT/ref_cold_sha256.txt"
echo "REF_SHA256_COUNT $(wc -l < "$OUT/ref_cold_sha256.txt")" | tee -a "$LOG"

# === A.1 Cold 1-process-per-TU (8c CPUs 0-7, THP=on & THP=off) ===
run_case "a1_musl_8c_thp_on"     "0-7" 8 on  7 3 "$MAN/musl_pertu_cold.tsv"
run_case "a1_musl_8c_thp_off"    "0-7" 8 off 7 3 "$MAN/musl_pertu_cold.tsv"
run_case "a1_lua_8c_thp_on"      "0-7" 8 on  9 5 "$MAN/lua_pertu_cold.tsv"
run_case "a1_lua_8c_thp_off"     "0-7" 8 off 9 5 "$MAN/lua_pertu_cold.tsv"
run_case "a1_ctest_8c_thp_on"    "0-7" 8 on  9 5 "$MAN/ctest_pertu_cold.tsv"
run_case "a1_ctest_8c_thp_off"   "0-7" 8 off 9 5 "$MAN/ctest_pertu_cold.tsv"

# === A.2 Cold batch (1c CPU 2, THP=on & THP=off) ===
run_case "a2_musl_b1_thp_on"     "2"   1 on  9 3 "$MAN/musl_batch1.tsv"
run_case "a2_musl_b1_thp_off"    "2"   1 off 9 3 "$MAN/musl_batch1.tsv"
run_case "a2_lua_b1_thp_on"      "2"   1 on  9 5 "$MAN/lua_batch1.tsv"
run_case "a2_lua_b1_thp_off"     "2"   1 off 9 5 "$MAN/lua_batch1.tsv"
run_case "a2_ctest_b1_thp_on"    "2"   1 on  9 5 "$MAN/ctest_batch1.tsv"
run_case "a2_ctest_b1_thp_off"   "2"   1 off 9 5 "$MAN/ctest_batch1.tsv"

# === A.2 Cold batch 8-way split (8c CPUs 0-7, THP=on & THP=off matching #5268) ===
run_case "a2_musl_b8_thp_on"     "0-7" 8 on  9 5 "$MAN/musl_batch8.tsv"
run_case "a2_musl_b8_thp_off"    "0-7" 8 off 9 5 "$MAN/musl_batch8.tsv"
run_case "a2_lua_b8_thp_on"      "0-7" 8 on  9 5 "$MAN/lua_batch8.tsv"
run_case "a2_lua_b8_thp_off"     "0-7" 8 off 9 5 "$MAN/lua_batch8.tsv"
run_case "a2_ctest_b8_thp_on"    "0-7" 8 on  9 5 "$MAN/ctest_batch8.tsv"
run_case "a2_ctest_b8_thp_off"   "0-7" 8 off 9 5 "$MAN/ctest_batch8.tsv"

# Verify 100% SHA-256 parity of batch1 and batch8 vs cold!
(
  cd "$SHM"
  for c in musl lua ctest; do
    (cd "${c}_batch1" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${c}/|")
  done
) > "$OUT/batch1_sha256.txt"
(
  cd "$SHM"
  for c in musl lua ctest; do
    (cd "${c}_batch8" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${c}/|")
  done
) > "$OUT/batch8_sha256.txt"
grep -E ' (musl|lua|ctest)/' "$OUT/ref_cold_sha256.txt" > "$OUT/ref_multi_sha256.txt"
diff -u "$OUT/ref_multi_sha256.txt" "$OUT/batch1_sha256.txt" && echo "PARITY_BATCH1_PASS $(wc -l < "$OUT/batch1_sha256.txt")" | tee -a "$LOG"
diff -u "$OUT/ref_multi_sha256.txt" "$OUT/batch8_sha256.txt" && echo "PARITY_BATCH8_PASS $(wc -l < "$OUT/batch8_sha256.txt")" | tee -a "$LOG"
