# Reproducing the #3907 measurements

Use a new scratch directory on benchpress and take the shared lock for each build, check, measurement round and counter capture as described in the [benchpress guide](https://github.com/buster14a/buster/blob/main/docs/commands/benchpress.md). The scripts run from the scratch directory and keep intermediate binaries there. Place `scripts/*` and `assembly/*` from this record at the scratch directory's top level. Place `9700x/orders.txt` there as `orders.txt`.

From the [pinned #3895 record](https://github.com/buster14a/buster-performance/tree/35e98ef21/docs/measurements/tier1-unowned-sites-3895-2026-12-01), copy `assembly/base-s.tar.xz`, `assembly/ppnop.diff`, `assembly/rmxp.diff` and `scripts/cloud/pad.py`. Lua is 5.4.8 (MIT, copyright © 1994–2025 Lua.org, PUC-Rio). The `.s` files are Buster output for these Lua sources. The same Lua terms apply to the derived assembly diffs. The original source and harness provenance is in [#2553's record](https://github.com/buster14a/buster-performance/tree/d9c86b2f7/docs/measurements/tier1-saved-registers-close-2553-2026-11-30). `BUSTER_3907_INPUTS` overrides the path to the #3910 fixture tree and reference output.

```sh
source ./settings.sh
"$lock" timeout -k 5 320 ./bench-setup.sh >setup.log 2>&1
mkdir -p logs
"$lock" timeout -k 5 360 ./bench-check.sh >logs/check.log 2>&1
"$lock" timeout -k 5 210 ./bench-run.sh source 0 calls base ppnop entry9 body9 tail18 >logs/source-calls-r0.log 2>&1
./bench-rounds.sh
"$lock" timeout -k 5 180 ./bench-labels.sh >labels.tsv
"$lock" timeout -k 5 150 ./bench-ibs-round.sh >ibs-round.log 2>&1
```

The extra placement controls reuse the base objects and link order of each round. The timed commands compare stdout against the same Clang `-O0` reference. Set `bundle=precalls` with `calls` and `bundle=idiv` with `arithmetic`.

```sh
"$lock" timeout -k 5 150 ./bench-precalls.sh
"$lock" timeout -k 5 150 ./bench-idiv.sh
for r in 0 1 2; do
    "$lock" timeout -k 5 150 ./bench-run.sh precalls "$r" calls tail18 entry9 ppnop entrydead9 entrywide9 entrywhole9
    "$lock" timeout -k 5 150 ./bench-run.sh idiv "$r" arithmetic base rmxp idivsame idivfront idivmid idivrejoin idivsplit
done
```

The extra operation controls keep the handler's layout. `idivrename` retains the three stack operations and changes only the dividend register. `idivlea` uses position-preserving eight-byte LEAs in the same three spots without touching memory. `bench-operations.sh` gathers these counts and the `calls.lua` dispatch resource counters.

```sh
"$lock" timeout -k 5 150 ./bench-idiv.sh idivrename idivlea
for r in 0 1 2; do
    "$lock" timeout -k 5 150 ./bench-operations.sh "$r"
done
```

The division dependence round keeps the store in both controls. `idivstoreonly` replaces the reloads with eight-byte NOPs. `idivdeadreload` loads the same stack slot into the now-dead dividend register, keeping the load off the result stores' address dependency.

```sh
"$lock" timeout -k 5 150 ./bench-idiv.sh idivstoreonly idivdeadreload
"$lock" timeout -k 5 150 ./bench-run.sh idiv-dependence 0 arithmetic base idivsame idivrename idivstoreonly idivdeadreload
```

Run `./ibs-aggregate.sh` against the extracted IBS files and label manifest. It uses the decoded `PERF_RECORD_MMAP2` load bias and the verified label bounds to count misses inside the function or handler.

The compiler experiment uses Buster's `7d7620708c8d1553f5a73e8bb85c86c091609029`. Check it out at `current` in the scratch directory. Build the baseline Release compiler, then run `current-campaign.sh`. It preserves the baseline compiler, applies `entry-edge.patch` for a second Release build, emits the same two workload inputs with both compilers, checks the IR optimizer, and verifies output while collecting counters. The speedtest1 case uses the #3910 `mix1` configuration and verification hash.

```sh
(cd current && BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 "$lock" timeout -k 5 520 ./build.sh --config Release)
./current-campaign.sh
```

`analyze.c` reads the `perf stat` files in `runs` and rejects multiplexed counters. It reports per-order medians and a two-sided 95% t interval on paired log ratios. Add `--pairs` to emit the individual order medians.

```sh
"$lock" timeout -k 5 30 clang -O2 -Wall -Wextra -Werror analyze.c -lm -o analyze
./analyze source calls 33 3 base ppnop entry9 body9 tail18
./analyze source arithmetic 33 3 base rmxp idivsame
```
