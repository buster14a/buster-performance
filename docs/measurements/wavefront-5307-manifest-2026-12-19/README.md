# Wavefront #5307 production manifest measurements (2026-12-19)

- **Head:** `buster14a/buster` branch `opencode/5307-manifest-batch`, commit `ab89c7c8` (same production code as the unified cache commit; parent `4e277e0e`).
- **Base:** `4e277e0ed` (`origin/main` at measurement time), built with the same staged Clang 23.1.4 and flags.
- **Host:** benchpress Ryzen 7 9700X, CPU 2 pinned with `taskset -c 2`, every measurement under `~/buster-fast-bench/exclusive.sh`; work outputs and GNU Make trees on `/dev/shm` tmpfs, inputs in the page cache.
- **Arms:** `edge` = one fresh `buster-wf-cc` process per unit with `-MD -MF dep -MQ target -o obj`; `manual` = existing multi-input `buster-wf-cc` process with all source paths; `manifest` = one fresh process receiving a WFMAN001 manifest written in the timed region, explicit per-entry object/dep/target/request ID, `--manifest-report` written and parsed, `#5301` per-unit depfiles; both drivers also passed identical objects/depfiles/report byte comparison in `tests/wavefront/driver/check.sh`.
- **Rounds:** five timed rounds after one warm-up per arm, rotated orders; medians below (ms).

## Direct manifest batch (9700X tmpfs)

| Workload | edge (1 proc/unit) | manual multi-input | manifest | manifest vs edge | manifest vs manual |
|---|---:|---:|---:|---:|---:|
| Lua 33 units | 28.789 | 8.739 | **8.664** | **3.32×** | 0.99× |
| musl 1,336 units | 411.804 | 33.976 | **35.357** | **11.65×** | 1.04× |
| Lua 1-file (`lapi.c`) | 1.011 | 1.018 | **1.032** | 0.98× | +13.8 µs |
| musl 1-file (`printf.c`) | 0.236 | 0.235 | **0.307** | 0.77× | +71.8 µs |

The manifest path clears the `>= 2×` clean small-unit gate by `1.6×–5.8×` over that gate (`3.32×` Lua, `11.65×` musl) while charging manifest creation, validation, per-entry reporting and per-unit depfiles. The manifest adds `0.04–1.38 ms` over the manual multi-input batch on clean builds, and no artificial delay on one-file compiles (`+14 µs` Lua, `+72 µs` musl; the 1,336-unit manual corpus uses unique basenames so it is representable by the old flat-output batch, unlike real musl's 43 directories).

## GNU Make `$(file >>manifest)` replay (9700X tmpfs)

Real GNU Make 4.4.1 stamp graphs using `$(file >manifest,#buster-wf-manifest-v1)` at parse time, per-unit `$(file >>manifest,...)` recipes, zero shell forks, depfile targets `job/%.stamp` and a `.batch` recipe invoking `buster-wf-cc @batch.manifest --manifest-report report.bin` once:

| Workload | make clean | header edit (dependents) | one-file edit | no-op | compiler-invoked? |
|---|---:|---:|---:|---:|---|
| Lua 33 | **12.479 ms** | 7.781 ms (4 units) | 6.429 ms (1 unit) | 4.306 ms | no-op: no report |
| musl 1,336 | **190.099 ms** | 199.860 ms (1,317 units) | 125.867 ms (1 unit) | 122.693 ms | no-op: no report |

The musl Make numbers include GNU Make 4.4.1's own parse/stat cost for 1,336 depfiles and 13k+ header prerequisites (~123 ms no-op); the compiler's manifest batch is 35.4 ms clean. Incremental header edits rebuild only the dependent stamps, and one-file edits add one unit over the no-op baseline with no artificial wait.

## Default CLI path base vs head (9700X tmpfs, manual multi-input)

| Workload | base median | head median | delta |
|---|---:|---:|---:|
| Lua 33 | 8.626 ms | **8.533 ms** | -1.1% |
| musl 1,336 | 33.867 ms | **33.569 ms** | -0.9% |
| Lua 1-file | 1.085 ms | **1.068 ms** | -1.5% |
| musl 1-file | 0.243 ms | **0.243 ms** | 0.0% |

No default-path regression (deltas within run-to-run noise; one `musl-one` head outlier was 1.18 ms with median unchanged 0.243 ms).

## Cross-links

- Prior Sub-Gate 2C offline replay and window sweep: `wavefront-moonshot-a-gates-2026-12-17` (verdict GO: `10.55–12.03×` musl, `2.79–3.24×` Lua at `W=all`; `3.00–3.24×` real Make).
- #5249 remains for Ninja; #5228 optional `--archive-out` composes separately.

Raw logs are in `raw/`; harness sources in `scripts/`.
