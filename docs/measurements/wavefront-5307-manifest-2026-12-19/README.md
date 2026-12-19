# Wavefront #5307 production manifest measurements (2026-12-19)

- **Head:** `buster14a/buster` branch `opencode/5307-manifest-batch`, commit `ad4361c78` (including the review-fix preflight that also checks the report and input paths); rebased onto `origin/main` `fff702767` as `0aca8bd13` with identical driver/manifest code (merge conflict only in `wf_gates.c`'s pass text and docs).
- **Base:** `4e277e0ed` (`origin/main` at measurement time), built with the same staged Clang 23.1.4 and flags.
- **Host:** benchpress Ryzen 7 9700X, CPU 2 pinned with `taskset -c 2`, every measurement under `~/buster-fast-bench/exclusive.sh`; work outputs and GNU Make trees on `/dev/shm` tmpfs, inputs in the page cache.
- **Arms:** `edge` = one fresh `buster-wf-cc` process per unit with `-MD -MF dep -MQ target -o obj`; `manual` = existing multi-input `buster-wf-cc` process with all source paths; `manifest` = one fresh process receiving a WFMAN001 manifest written in the timed region, explicit per-entry object/dep/target/request ID, `--manifest-report` written and parsed, `#5301` per-unit depfiles, and destination/input preflight; both drivers also passed identical objects/depfiles/report byte comparison in `tests/wavefront/driver/check.sh`.
- **Rounds:** five timed rounds after one warm-up per arm, rotated orders; medians below (ms).

## Direct manifest batch (9700X tmpfs)

| Workload | edge (1 proc/unit) | manual multi-input | manifest | manifest vs edge | manifest vs manual |
|---|---:|---:|---:|---:|---:|
| Lua 33 units | 28.755 | 8.661 | **8.754** | **3.28×** | +0.09 ms |
| musl 1,336 units | 412.200 | 34.204 | **36.379** | **11.33×** | +2.18 ms |
| Lua 1-file (`lapi.c`) | 1.022 | 1.015 | **1.038** | 0.98× | +23 µs |
| musl 1-file (`printf.c`) | 0.242 | 0.239 | **0.310** | 0.78× | +71 µs |

The manifest path clears the `>= 2×` clean small-unit gate by `1.6×–5.7×` over that gate (`3.28×` Lua, `11.33×` musl) while charging manifest creation, preflight, per-entry reporting and per-unit depfiles. The manifest adds `0.09–2.18 ms` over the manual multi-input batch on clean builds, and no artificial delay on one-file compiles (`+23 µs` Lua, `+71 µs` musl; the 1,336-unit manual corpus uses unique basenames so it is representable by the old flat-output batch, unlike real musl's 43 directories).

## GNU Make `$(file >>manifest)` replay (9700X tmpfs)

Real GNU Make 4.4.1 stamp graphs using `$(file >manifest,#buster-wf-manifest-v1)` at parse time, per-unit `$(file >>manifest,...)` recipes, zero shell forks, depfile targets `job/%.stamp` and a `.batch` recipe invoking `buster-wf-cc @batch.manifest --manifest-report report.bin` once:

| Workload | make clean | header edit (dependents) | one-file edit | no-op | compiler-invoked? |
|---|---:|---:|---:|---:|---|
| Lua 33 | **12.529 ms** | 7.643 ms (4 units) | 6.404 ms (1 unit) | 4.305 ms | no-op: no report |
| musl 1,336 | **189.571 ms** | 198.992 ms (1,317 units) | 125.758 ms (1 unit) | 124.402 ms | no-op: no report |

The musl Make numbers include GNU Make 4.4.1's own parse/stat cost for 1,336 depfiles and 13k+ header prerequisites (~124 ms no-op); the compiler's manifest batch is 36.4 ms clean. Incremental header edits rebuild only the dependent stamps, and one-file edits add one unit over the no-op baseline with no artificial wait.

## Default CLI path base vs head (9700X tmpfs, manual multi-input)

| Workload | base median | head median | delta |
|---|---:|---:|---:|
| Lua 33 | 8.610 ms | **8.619 ms** | +0.1% |
| musl 1,336 | 34.486 ms | **33.751 ms** | -2.1% |
| Lua 1-file | 1.082 ms | **1.086 ms** | +0.4% |
| musl 1-file | 0.2425 ms | **0.2400 ms** | -1.0% |

No default-path regression outside noise (one `lua-one` head outlier was 2.41 ms with median 1.086 ms).

## Cross-links

- Prior Sub-Gate 2C offline replay and window sweep: `wavefront-moonshot-a-gates-2026-12-17` (verdict GO: `10.55–12.03×` musl, `2.79–3.24×` Lua at `W=all`; `3.00–3.24×` real Make).
- #5249 remains for Ninja; #5228 optional `--archive-out` composes separately.

Raw logs are in `raw/`; harness sources in `scripts/`.
