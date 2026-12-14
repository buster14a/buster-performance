# Dominators: data-parallel Zen 5 solver (#2953)

Authoritative 9700X (`benchpress`) qualification for [buster14a/buster#2953](https://github.com/buster14a/buster/issues/2953): a single data-parallel / AVX-512 implementation in `src/buster/compiler/dominators.c` (no scalar twin or `--scalar` mode; #2924) measured against `main` (`9174a3cd62f0368ae7f7592efb5df5a40584e2fa`).

## Environment and build receipts

- **Host:** `benchpress` — AMD Ryzen 7 9700X (8 cores, Zen 5, 384 KiB L1d, 8 MiB L2, 32 MiB L3), Linux `6.18.50-2-lts`, `taskset -c 2`, every build/test/benchmark under `~/buster-fast-bench/exclusive.sh` with 1 lock hold per process (`0` `other processes busy` warnings across all 24 benchmark runs; see `logs/r*.log` for before/after `/proc/loadavg` and `ps`).
- **Toolchain:** CI-staged `clang version 23.1.4` (`efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378`), `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release`.
- **SHA-256 receipts (`checksums.sha256`):**
  - `compiler-base-znver5` (`9174a3cd`): `df401aa57693ae02713325269117f98346b280cd067692af1de5ef5ca331090c`
  - `compiler-cand-znver5`: `5e214efb70d4e3a7b2344be82451d9559443e2390aaa9e5832708632ebc56efc`
  - `src/buster/compiler/dominators.c`: `14d2b8f018895ecd19fe4b20783f9f6f6a9baa34ffd253d55b38141d9b221c71`
  - `sqlite.cfg` (5,204 CFGs exported from pinned `preprocessor-391e729af658/sqlite/sqlite3.c`): `6a367733eb341b5935467a63c573e8934bd133cf7441df271d5270034849970d`

## Correctness, corpus, call-graph, and mutation receipts

- **Bit-for-bit output identity across all 5,204 SQLite CFGs (`logs/digest-final.txt`):**
  - `tree`: `0x66404e829f62ae11`
  - `loops`: `0x18c3d4fda64b67c3`
  - `all`: `0x4a8e64049c099870`
- **`check-call-graph --config Release` (`logs/check-call-graph.log`):** 47 translation units, 53,271 functions, 348,182 calls, 0 illegal cycles (7 allowed), 0 split variables.
- **`test-dominators` across 4 seeds (`logs/test-dominators-seed-*.log`):**
  - `seed=174`: `46,597,119` checks, 0 failures (including all 36 frozen digests, guard-page CSR inputs, 4-byte arena rollback sweep, and 100,000-block explicit-stack chain)
  - `seed=1`: `46,589,238` checks, 0 failures
  - `seed=133`: `46,363,669` checks, 0 failures
  - `seed=789`: `46,541,857` checks, 0 failures
- **`test-ir-source --dominators` (`logs/test-ir-source-*.log`):**
  - `tests/ir-source/dominators.c`: 16 forms, `2,637` checks, 0 failures, 0 excluded
  - Pinned `sqlite3.c`: **5,204 forms, `22,618,506` checks, 0 failures, 0 excluded**
- **Mutation checks (`logs/mutations.log`, `logs/mut-*.log`):** 6/6 targeted mutations (`m1_eval_halving`, `m2_tree_sub`, `m3_frt_prop`, `m4_comp_rpo`, `m5_scc_bfs`, `m6_compact_merge`) caught and killed by `test-dominators --seed 174`.

## Headline 3-round alternating paired results (`znver5` Release, CPU 2)

Every single row across all four suites (**78 / 78 rows**) is faster by **13.2% to 54.1%** (zero regressions, zero `exclusive.sh` busy warnings). Full per-row tables are in [summary.md](summary.md) and raw per-round logs in `logs/r{1,2,3}-{base,cand}-*.log`.

| Suite | Rows faster | Aggregate / overall (Base -> Cand) | Best row | Worst row |
| --- | --- | --- | --- | --- |
| SQLite 5,204 CFGs — `tree` | **19 / 19** | `29.055 -> 17.768 ns/blk` (`0.611x`, **-38.86%**, 1.64x) | `blocks[32,64)` (`0.463x`, **-53.70%**) | `largest-1` (`0.694x`, **-30.64%**) |
| SQLite 5,204 CFGs — `loops` | **19 / 19** | `35.461 -> 22.202 ns/blk` (`0.626x`, **-37.40%**, 1.60x) | `blocks[32,64)` (`0.487x`, **-51.26%**) | `largest-1` (`0.864x`, **-13.57%**) |
| SQLite 5,204 CFGs — `all` | **19 / 19** | `43.150 -> 29.395 ns/blk` (`0.682x`, **-31.84%**, 1.47x) | `blocks[16,32)` (`0.594x`, **-40.60%**) | `largest-1` (`0.868x`, **-13.18%**) |
| Synthetic (`--phase analysis`) | **21 / 21** | all 7 shapes x 3 modes | `fan-in tree` (`0.459x`, **-54.10%**) | `irreducible all` (`0.812x`, **-18.78%**) |

## Adversarial deep-join scaling (`logs/deep.log`)

Two-chain deep-join fixture (`h = 8..16,384`, `2h + 1` blocks; stays O(log h) per query rather than quadratic):

| `h` | Blocks | Base ticks/block | Cand ticks/block | Ratio | Delta |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 8 | 17 | 56.59 | 42.56 | 0.752x | -24.8% |
| 64 | 129 | 61.21 | 48.64 | 0.795x | -20.5% |
| 256 | 513 | 60.29 | 45.75 | 0.759x | -24.1% |
| 1024 | 2049 | 69.24 | 51.12 | 0.738x | -26.2% |
| 4096 | 8193 | 74.97 | 52.80 | 0.704x | -29.6% |
| 8192 | 16385 | 88.71 | 57.04 | 0.643x | -35.7% |
| 16384 | 32769 | 105.39 | 66.87 | 0.634x | -36.6% |

## Reproduction

Scripts are stored in `scripts/`:
- `scripts/qualify.sh` and `scripts/qualify_part2.sh`: full build, `check-call-graph`, 4-seed `test-dominators`, `test-ir-source --dominators` on `tests/ir-source/dominators.c` and pinned `sqlite3.c`, 6 mutation checks, `deep` adversarial check, and 3 alternating paired rounds of `benchmark-dominators` (1 `exclusive.sh` lock hold per process).
- `scripts/summarize_qual.py`: parses `logs/r*.log` into `summary.md`.
- `scripts/dom_harness.c`: standalone digest, mutation, and adversarial `deep` runner.

---
Agent session: v1/default/jetski_remote_agents_3p_devbox/707a7d76-95c4-4ad4-aca3-9ddbfbd23729 (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity agent (the session does not expose the exact model identifier)
