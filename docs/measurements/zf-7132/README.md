# Branch on the zero flag of the adjacent result

[PR #7216](https://github.com/buster14a/buster/pull/7216) covers the zero and nonzero branches of [#7132](https://github.com/buster14a/buster/issues/7132). I compared the head `e93c1818d72d962875b7aa48611120075242838c` with its merge base `f52284f6477a5f5e152c898d10e7bf29f80410f1`. I built the drivers and workloads with Clang 23.1.4 in the cloud. All timings used the project lock on the Ryzen 7 9700X.

## Results

The compiler and runtime comparisons passed. Head/base compile time averaged 1.0050 for SQLite and 1.0049 for shell. The slowest final ratios were 1.0084 and 1.0089. SQLite at p2112 measured 1.0120 first and 1.0071 on the required retest with twice as many copies. The controls and copy spreads are in the report. The timing differences are small enough that the sweep alone cannot establish their cause.

The runtime trial recorded 1,200 rows with a full schedule for the counters. All matched Clang's answers. The largest cycles ratio at any placement was 1.0048 for the 1% group and 1.0148 for the Lua scripts with their 2% limit. The `mix1` programs have 224 fewer bytes of linked text at every placement and `radbin` has 48 fewer. Lua changed at the same text size.

The runs used the pinned Wavefront inputs from `build/fetch-pinned wavefront /workspace/scratch/wf-inputs` and the staged RAD system headers. The runtime logs omit the lock wait messages and strip trailing whitespace. The samples are unchanged.

## Compiler

The change touches only the optimizing backend. The default `buster-opt` profile covers SQLite and shell. `opt/report.md` includes the controls, the slowest placement and the gate verdict. The manifest and revision file identify both builds. `opt/placements.txt` records all eight offsets and `opt/raw` holds the samples.

```sh
clang -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm
sw=build/sweep-7132-e93c1818d
BUSTER_SWEEP_DRIVER=buster-opt build/wf_bench --sweep build "$sw" /workspace/scratch/wf-inputs
build/wf_bench --sweep send "$sw" codex-7132 "Max 5 · #7132 · Remove redundant x86 tests" https://github.com/buster14a/buster/pull/7216
build/wf_bench --sweep report "$sw"
```

The local build printed two warnings that it could not start a helper to remove temporary files on interruption. It finished normally. The remote sweep used the standard lock and the project's `wf_bench` binary. The SSH transport used the Cloud Tailscale proxy.

## Generated programs

I used the [runtime kit](https://github.com/buster14a/buster-performance/tree/56660d12bb/docs/measurements/wavefront-o1-types-2026-12-30/runtime) at `56660d12bb31a9cc834368b7c3b4ec56000f3532` unchanged. The command below uses `kit` for that directory, `repo` for the PR checkout, `sw` for the absolute path of the sweep and `inputs` for the directory prepared by `fetch-pinned wavefront`. Run in an empty working directory. The hash of SQLite's external speedtest1.c is in `runtime/hashes.txt`.

```sh
mkdir -p common lua suite kit results
ln -s "$inputs" inputs
cp "$kit/lua.order" kit/
cp "$kit"/{make.sh,trial.c,table.py} .
cp "$repo"/src/samples/compiler/lua/{arithmetic,calls,closures,strings,tables}.lua lua/
curl -fsSL https://raw.githubusercontent.com/sqlite/sqlite/version-3.53.2/test/speedtest1.c -o speedtest1.c
clang -std=gnu17 -O2 -Wall -Wextra -Werror -I"$repo/src" trial.c -lm -o trial
for p in 0 1040 2096; do clang -DWF_PAD_BYTES=$p -c "$repo/src/buster/tools/dev/pad.c" -o common/pad$p.o; done
clang -g -O0 -no-pie -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION inputs/corpus/sqlite/{sqlite3,shell}.c -o common/debug -lm -ldl
bash make.sh c23x clang -O2
for arm in base head; do bash make.sh "$arm" "$sw/$arm/p0/buster-cc" -O2 --opt-strict --opt-verify; done
```

I verified the hashes of `trial`, `suite`, `common/debug` and the scripts on the 9700X. Each placement took the lock separately. With the three `EXCLUSIVE_*` variables set for the PR, run this once per placement (`p` from 0 to 2) in the private benchmark directory.

```sh
temp=$(mktemp -d /dev/shm/codex-7132-XXXXXX)
~/buster-fast-bench/exclusive.sh timeout 115 taskset -c 2 ./trial base head "$p" 25 "$temp" mix1 main rad arithmetic calls closures strings tables >"results/runs.$p.tsv" 2>"results/log.$p.txt"
```

Each placement checks the answers of both compilers against Clang before measuring 25 interleaved pairs per workload. `runtime/table.md` is the kit's `python3 table.py` output over the three sets of samples in `runtime/results`. It shows each placement in cycles and the median across placements for cycles, time and instructions. The additional SQLite main workload targets x86-64-v3.
