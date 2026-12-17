#!/usr/bin/env bash
# Per-command exclusive.sh runner for c-testsuite (220/220) (#5288 census) on benchpress.
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/census-5288"
CL="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LOCK="$HOME/buster-fast-bench/exclusive.sh"
CTEST_DIR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/ctest/tests/single-exec"

export EXCLUSIVE_OWNER="antigravity-5288"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5288"

W="$ROOT/work/ctest"
R="$ROOT/raw/ctest"
rm -rf "$W" "$R"
mkdir -p "$W/obj_stock" "$W/obj_meta" "$W/obj_perfn" "$W/obj_exec" "$W/exe" "$R"

mapfile -t SRCS < <(find "$CTEST_DIR" -maxdepth 1 -name '[0-9]*.c' | sort)
echo "c-testsuite count: ${#SRCS[@]}"

run_locked() {
    local title="$1"; shift
    EXCLUSIVE_TITLE="5288 ctest: $title" "$LOCK" timeout -k 5 180 "$@"
}

# Batch compile all 220 tests with stock, meta, perfn, exec
run_locked "stock batch ctest 220" bash -c "cd '$W/obj_stock' && taskset -c 2 '$ROOT/bin/buster-wf-cc-stock' -w -c ${SRCS[*]}"
run_locked "meta batch ctest 220" bash -c "cd '$W/obj_meta' && WF_5288_WARM_REPS=5 WF_5288_GID_FILE='$W/meta.gid' WF_5288_META_OUT='$R/ctest_meta.tsv' WF_5288_UNIT_OUT='$R/ctest_unit.tsv' taskset -c 2 '$ROOT/bin/buster-wf-census-meta' --no-preamble-pool -w -c ${SRCS[*]}"
run_locked "meta-perfn batch ctest 220" bash -c "cd '$W/obj_perfn' && WF_5288_WARM_REPS=5 WF_5288_GID_FILE='$W/perfn.gid' WF_5288_META_OUT='$R/ctest_perfn.tsv' taskset -c 2 '$ROOT/bin/buster-wf-census-meta-perfn' --no-preamble-pool -w -c ${SRCS[*]}"
run_locked "exec batch ctest 220" bash -c "cd '$W/obj_exec' && WF_5288_GID_FILE='$W/exec.gid' WF_5288_EXEC_MAP_OUT='$R/ctest_exec_map.tsv' taskset -c 2 '$ROOT/bin/buster-wf-census-exec' --no-preamble-pool -w -c ${SRCS[*]}"

N_EQ=0
for o in "$W/obj_stock"/*.o; do
    b=$(basename "$o")
    cmp "$W/obj_stock/$b" "$W/obj_meta/$b"
    cmp "$W/obj_stock/$b" "$W/obj_perfn/$b"
    N_EQ=$((N_EQ + 1))
done
echo "CTEST_META_BYTE_IDENTICAL_OK ($N_EQ/${#SRCS[@]} objects)"

# Link & run all 220 tests in 4 small locked chunks (55 tests each) so no hold exceeds ~15s!
: > "$R/counts_ctest_all.tsv"
CHUNK=55
TOTAL=${#SRCS[@]}
for ((s=0; s<TOTAL; s+=CHUNK)); do
    e=$((s + CHUNK))
    if ((e > TOTAL)); then e=$TOTAL; fi
    run_locked "link+run ctest $s..$((e-1))" bash -c "
      set -euo pipefail
      mapfile -t ALL < <(find '$CTEST_DIR' -maxdepth 1 -name '[0-9]*.c' | sort)
      for ((i=$s; i<$e; i++)); do
        src=\"\${ALL[\$i]}\"
        base=\$(basename \"\$src\" .c)
        '$CL' -no-pie '$W/obj_exec/'\"\$base\".o '$ROOT/bin/wf_census_rt_wrap.o' -Wl,--wrap=_exit -lm -o '$W/exe/'\"\$base\"
        WF_5288_COUNTS_OUT='$W/exe/'\"\$base\".cnt taskset -c 2 '$W/exe/'\"\$base\" < /dev/null > '$W/exe/'\"\$base\".out
        if [ -f \"\$src.expected\" ]; then
          cmp '$W/exe/'\"\$base\".out \"\$src.expected\"
        fi
        cat '$W/exe/'\"\$base\".cnt >> '$R/counts_ctest_all.tsv'
      done
    "
done
echo "ALL_CTEST_220_CENSUS_DONE (non-zero exec fns=$(wc -l < "$R/counts_ctest_all.tsv"))"
