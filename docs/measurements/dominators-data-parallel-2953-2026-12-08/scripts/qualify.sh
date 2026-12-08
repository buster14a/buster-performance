#!/usr/bin/env bash
set -euo pipefail
dir="$HOME/buster-fast-bench/2953-agy"
repo="$dir/repo"
qdir="$dir/qual-v7"
lock="$HOME/buster-fast-bench/exclusive.sh"
cc=$(find "$HOME/.cache/buster/benchpress-clang" -path "*/bin/clang" | head -1)
corpus="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"

export EXCLUSIVE_OWNER="agy-2953"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/2953"
export BUSTER_HOST_ARCH="znver5"

mkdir -p "$qdir/logs" "$qdir/mut"
rm -f "$qdir/qual.done"

run_one_bench() {
    local label="$1"
    local logfile="$2"
    shift 2
    EXCLUSIVE_TITLE="Dominators #2953 qual $label" \
    "$lock" timeout -k 5 120 bash -c '
        set -euo pipefail
        echo "=== BEFORE loadavg ==="
        cat /proc/loadavg
        echo "=== BEFORE ps ==="
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 11
        echo "=== CMD ==="
        printf "%q " "$@"
        echo
        echo "=== OUTPUT ==="
        taskset -c 2 "$@"
        echo "=== AFTER loadavg ==="
        cat /proc/loadavg
        echo "=== AFTER ps ==="
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 11
    ' _ "$@" > "$logfile" 2>&1
}

echo "=== STEP 1: Build clean znver5 Release baseline compiler ==="
cd "$repo"
git checkout -- src/buster/compiler/dominators.c
git status --short
git rev-parse HEAD > "$qdir/base-commit.txt"
EXCLUSIVE_TITLE="Dominators #2953 build znver5 base" \
    "$lock" timeout -k 5 540 ./build.sh --config Release
cp --preserve=mode build/compiler "$qdir/compiler-base-znver5"
sha256sum "$qdir/compiler-base-znver5" > "$qdir/checksums.sha256"

echo "=== STEP 2: Build znver5 Release candidate compiler & check-call-graph ==="
cp "$dir/final-dominators.c" "$repo/src/buster/compiler/dominators.c"
git diff --stat > "$qdir/cand-diffstat.txt"
EXCLUSIVE_TITLE="Dominators #2953 build znver5 cand" \
    "$lock" timeout -k 5 540 ./build.sh --config Release
cp --preserve=mode build/compiler "$qdir/compiler-cand-znver5"
sha256sum "$qdir/compiler-cand-znver5" "$repo/src/buster/compiler/dominators.c" "$dir/sqlite.cfg" >> "$qdir/checksums.sha256"

EXCLUSIVE_TITLE="Dominators #2953 check-call-graph" \
    "$lock" timeout -k 5 180 ./build.sh check-call-graph --config Release | tee "$qdir/logs/check-call-graph.log"

echo "=== STEP 3: Correctness (test-dominators seeds 174, 1, 133, 789) ==="
for s in 174 1 133 789; do
    EXCLUSIVE_TITLE="Dominators #2953 test-dominators seed=$s" \
        "$lock" timeout -k 5 120 taskset -c 2 "$qdir/compiler-cand-znver5" test-dominators --seed "$s" \
        | tee "$qdir/logs/test-dominators-seed-$s.log"
done

echo "=== STEP 4: Corpus correctness (test-ir-source --dominators) ==="
EXCLUSIVE_TITLE="Dominators #2953 test-ir-source dominators.c" \
    "$lock" timeout -k 5 120 taskset -c 2 "$qdir/compiler-cand-znver5" test-ir-source --dominators "$repo/tests/ir-source/dominators.c" \
    | tee "$qdir/logs/test-ir-source-dominators.log"

EXCLUSIVE_TITLE="Dominators #2953 test-ir-source sqlite3.c" \
    "$lock" timeout -k 5 300 taskset -c 2 "$qdir/compiler-cand-znver5" test-ir-source --dominators \
        --predefines "$corpus/provenance/gnu17-pinned-predefines.txt" \
        --no-default-config --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc \
        -isystem "$corpus/headers/usr/lib/clang/23/include" \
        -isystem "$corpus/headers/usr/local/include" \
        -isystem "$corpus/headers/usr/include" \
        "$corpus/sqlite/sqlite3.c" \
    | tee "$qdir/logs/test-ir-source-sqlite3.log"

echo "=== STEP 5: Mutation checks (verify tests catch broken new paths) ==="
EXCLUSIVE_TITLE="Dominators #2953 mutation checks" \
"$lock" timeout -k 5 120 bash -c '
set -euo pipefail
cc="$1"; dir="$2"; qdir="$3"
flags=(-O3 -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector)
python3 - "$dir/final-dominators.c" "$qdir/mut" << "PY"
import sys, os
src = open(sys.argv[1]).read()
out = sys.argv[2]
muts = {
    "m1_eval_halving": ("links[x].least = a_least < x_least ? a_least : x_least;", "links[x].least = x_least;"),
    "m2_tree_sub": ("subtree_end[b] += pre;", "subtree_end[b] += pre + 1;"),
    "m3_frt_prop": ("if (changed != 0)", "if (changed == UINT32_MAX)"),
    "m4_comp_rpo": ("if (rpo_index[target] <= b_rpo)", "if (rpo_index[target] < b_rpo)"),
    "m5_scc_early": ("unvisited -= 1;\n                        if (unvisited == 0)", "unvisited -= 1;\n                        if (unvisited <= 1)"),
    "m6_compact_merge": ("_mm512_store_si512(body, _mm512_or_si512(_mm512_load_si512(inner_body), h_vec));", "_mm512_store_si512(body, h_vec);"),
}
for name, (old, new) in muts.items():
    assert old in src, f"pattern not found for {name}"
    d = os.path.join(out, name, "buster", "compiler")
    os.makedirs(d, exist_ok=True)
    open(os.path.join(d, "dominators.c"), "w").write(src.replace(old, new, 1))
PY
for name in m1_eval_halving m2_tree_sub m3_frt_prop m4_comp_rpo m5_scc_early m6_compact_merge; do
    "$cc" "${flags[@]}" -I"$qdir/mut/$name" -I"$dir/repo/src" "$dir/dom_harness.c" -o "$qdir/mut/$name-bin" -lm
    if taskset -c 2 "$qdir/mut/$name-bin" test --seed 174 > "$qdir/logs/mut-$name.log" 2>&1; then
        echo "MUTATION SURVIVED: $name" >&2
        exit 1
    else
        echo "MUTATION KILLED: $name"
    fi
done
' _ "$cc" "$dir" "$qdir" | tee "$qdir/logs/mutations.log"

echo "=== STEP 6: Deep adversarial paired check (base vs final) ==="
EXCLUSIVE_TITLE="Dominators #2953 deep adversarial" \
"$lock" timeout -k 5 90 bash -c '
set -euo pipefail
cc="$1"; dir="$2"; qdir="$3"
mkdir -p "$qdir/final-inc/buster/compiler"
cp "$dir/final-dominators.c" "$qdir/final-inc/buster/compiler/dominators.c"
"$cc" -O3 -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror -fno-stack-protector \
    -I"$qdir/final-inc" -I"$dir/repo/src" "$dir/dom_harness.c" -o "$qdir/harness-final" -lm
echo "=== DIGEST ==="
taskset -c 2 "$qdir/harness-final" digest "$dir/sqlite.cfg" | tee "$qdir/logs/digest-final.txt"
diff -u "$dir/digest-base.txt" "$qdir/logs/digest-final.txt"
echo "=== DEEP BASE ==="
taskset -c 2 "$dir/harness-base" deep
echo "=== DEEP FINAL ==="
taskset -c 2 "$qdir/harness-final" deep
' _ "$cc" "$dir" "$qdir" | tee "$qdir/logs/deep.log"

echo "=== STEP 7: 3-round alternating paired znver5 Release benchmarks (1 lock hold per process) ==="
for round in 1 2 3; do
    if (( round % 2 == 1 )); then
        order=("base" "cand")
    else
        order=("cand" "base")
    fi
    for who in "${order[@]}"; do
        bin="$qdir/compiler-${who}-znver5"
        run_one_bench "r${round}-${who}-sqlite-tree"  "$qdir/logs/r${round}-${who}-sqlite-tree.log"  "$bin" benchmark-dominators --cfg "$dir/sqlite.cfg" --outputs tree
        run_one_bench "r${round}-${who}-sqlite-loops" "$qdir/logs/r${round}-${who}-sqlite-loops.log" "$bin" benchmark-dominators --cfg "$dir/sqlite.cfg" --outputs loops
        run_one_bench "r${round}-${who}-sqlite-all"   "$qdir/logs/r${round}-${who}-sqlite-all.log"   "$bin" benchmark-dominators --cfg "$dir/sqlite.cfg" --outputs all
        run_one_bench "r${round}-${who}-synth"        "$qdir/logs/r${round}-${who}-synth.log"        "$bin" benchmark-dominators --phase analysis
    done
done

echo "=== HOST INFO ==="
{
    uname -a
    lscpu | grep -E "Model name|Architecture|CPU\(s\)|Thread|Core|L1|L2|L3" || true
    "$cc" --version
} > "$qdir/host-info.txt"

git -C "$repo" checkout -- src/buster/compiler/dominators.c
echo "=== QUALIFICATION DONE ==="
touch "$qdir/qual.done"
