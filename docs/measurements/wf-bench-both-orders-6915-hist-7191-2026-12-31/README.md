# Isolated historical `#6915` remeasurement attempt with `#7191` `wf_bench --pair --both-orders`

**Status: FOUR FAILED ALL-PLAIN CONTROLS (`0/4` passed `between-rounds` covering `1.000000`, `4/4` passed `between-files`) + TWO UNQUALIFIED `-g1` DIAGNOSTICS (`g1-existing` and `g1-new`, one hold each as subsequently authorized by the owner).**

> **Qualification warning:** Both `-g1` results below are **unqualified diagnostics only**, regardless of whether
> their 95% upper bounds lie below `1.10` (`existing`) or `1.11` (`new`), because all four all-plain controls failed
> on `between-rounds`. A number within the upper bound does **not** qualify when controls fail. No cause is inferred
> here for any numerical difference between states or against prior runs.

> **Scope and limitations:** This is an isolated historical diagnostic requested at the end of
> [buster14a/buster#7191](https://github.com/buster14a/buster/issues/7191) (merged as
> [PR #7208](https://github.com/buster14a/buster/pull/7208)) on the frozen source of
> [PR #6915](https://github.com/buster14a/buster/pull/6915) (`744e18583d4b9c126f068af53d27be0e6a6d588c`).
> It is **never** PR-speed evidence or final qualification of `#6915` or current `main`. `#6915`'s review
> remains **INCOMPLETE** for integration and the owner keeps its merge hold. No `buster` source was modified,
> no main-vs-head sweep was run, and `#7195` was untouched.

## Summary of findings

All four all-plain control attempts on frozen `#6915` (`buster-cc-6915` in all four canonical arms `A1 B1 B2 A2`,
cold pinned `sqlite3.c`, `--cpu 2 --reps 25 --repeat 2 --copies 8 --core-cycles --equalize-stack --pair --both-orders`)
were completed cleanly on the Ryzen 7 9700X (`benchpress`, `HOLD_EXIT=0`, `wf_bench_exit=0`, `no SMT sibling online`,
exact live-vs-local-`--read-raw` match, exact counts `1` header / `32` `first` / `128` `warmup` / `3200` `sample`
[`1600` `self` + `1600` `other`] / `1` footer):

- **`between-files` (`n=8` sets, `df=7`):** **4/4 attempts PASS** — every attempt holds `1.000000` with half-widths
  `0.00197–0.00401 <= 0.005` on both wall time and whole-core cycles, and point estimates straddle `1.00`
  (`+0.139%`, `-0.075%`, `-0.083%`, `-0.169%`).
- **`between-rounds` (`R=25` rounds, `k=5`, `df=14`):** **0/4 attempts PASS** — every attempt misses `1.000000`
  (`+0.147% ± 0.014%`, `-0.066% ± 0.023%`, `-0.086% ± 0.018%`, `-0.162% ± 0.025%`).
- **Observed pattern (distinguished from `variance-decomposition.log`):** The raw data directly show:
  1. **Persistent per-copy differences across both orders:** individual binary copies in `/dev/shm` maintain consistent relative timing across all 25 rounds and across both `F` and `R` orders (for example, `set7:B2` in `existing/try1` at `F=9.451 / R=9.441 ms` [`+2.69%`], `set2:B1` in `existing/try2` at `F=9.284 / R=9.297 ms` [`+1.02%`], `set3:A2` in `new/try1` at `F=9.443 / R=9.444 ms` [`+1.14%`], and `set5:A2` in `new/try2` at `F=9.572 / R=9.567 ms` [`+2.53%`]), while `mean(y_F)` and `mean(y_R)` stay within `0.01%–0.03%` of one another in all four runs.
  2. **Much narrower `between-rounds` intervals than `between-files`:** across all four attempts, `SE_files` (`0.0838%–0.1689%`, 95% half-widths `0.1980%–0.3993%`) is `7.7x–25.3x` larger than `SE_rounds` (`0.0067%–0.0119%`, 95% half-widths `0.0143%–0.0254%`). Because all 25 rounds reuse the same 32 fixed file copies, the realized mean difference across those 32 copies persists across every round and shifts the narrow `between-rounds` interval away from `1.000000` even when `between-files` covers `1.000000`.
- **Possible explanation and limitations (not established here):** Per-copy physical-page placement variation when copying `#6915`'s `4,654,520`-byte (`4.65 MB` / `4.44 MiB`) two-copy binary (which predates `cc.ld` 64 KiB segment alignment and `cc.order`) into `/dev/shm` is a plausible explanation consistent with earlier placement records (`#5789`, `wavefront-placement-spread-5237-2026-12-22`). However, these runs did **not** collect page-table or cache-conflict counters identifying physical page coloring as a measured root cause, and they do **not** rule out every small residual order effect.
- **Note on unmodified `variance-decomposition.log`:** `variance-decomposition.log` is preserved unmodified as originally generated. Its `null P(|delta_files| <= hw_rounds)` values are illustrative conditional normal-model calculations under distributional assumptions not established here — never measured probabilities or a combined chance for both states — and are omitted from this summary.
- **Pause and follow-up diagnostic authorization:** This session initially paused for David after two plain-control attempts per state (four holds total), with no design-mandated maximum of two attempts or formal "control-attainment stop rule" in the guide. David subsequently instructed running exactly one `-g1` measurement per output state (`g1-existing` and `g1-new`) and reporting both as **unqualified diagnostics** alongside all four failed controls (no control repeats and no diagnostic retries).

## Source identity, build, mode proof, and hashes

- **Frozen `#6915` commit:** `744e18583d4b9c126f068af53d27be0e6a6d588c` (`refs/heads/agy/6604-m1-g1 == refs/pull/6915/head`,
  tree `ae86b7038e64aa4d8b2a3e05119d404e6a99a1ab`, 3 commits `5cc8f8c9ab`..`744e18583d` on base `ec705ec455`), extracted via
  throwaway `git archive` with zero repository edits.
  - Note on `a95870dd1` / `4e62fbefe`: neither pre-linearization SHA exists in `buster14a/buster` locally or on GitHub
    (HTTP 422/404). However, compiling pinned `sqlite3.c` with `-g1` and `-fdebug-prefix-map` to the original
    `wavefront-6604-m1-dwarf5-2026-12-28/p5_hold.log` paths produces the **exact SHA-256**
    `744dc0037e1f8b420b478362ddff16451228b9ee41bcdcba71dab8fb382adc9e` (`1,855,944` bytes) recorded in `p5_hold.log`, and
    the plain object is the exact `1,588,112` bytes (`mode-and-input-verify.log`).
- **Build (`build-6915.log`):** built locally on minipc (`cores -n 2`) with pinned upstream
  `clang version 23.1.4 (https://github.com/llvm/llvm-project 7a941dfb2877a0b8cf30323fefa85ad019e0b0f5)`, `#6915`'s own
  `src/buster/app/drivers.flags` (`buster-cc compile` and `-static` `buster-cc link`), `#6915`'s Zen 5 flags
  (`BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags`), and `#6915`'s own `--rename-dbg-obj` phase.
- **Mode & input verification (`mode-and-input-verify.log`):**
  - Two-copy ELF verified (`wf_eval_expr` / `wf_dbg_wf_eval_expr`, `wf_encode_flush` / `wf_dbg_wf_encode_flush`,
    `wf_cc_dbg_run`, shared `wf_cc_front`).
  - Plain `sqlite3.o`: `1,588,112` bytes, `0` `.debug*` sections (`PLAIN_DEBUG_SECTIONS=ABSENT`).
  - `-g1` `sqlite3.o`: emits `.debug_abbrev`, `.debug_info`, `.rela.debug_info`, `.debug_line`, `.rela.debug_line`,
    `.debug_rnglists`, `.debug_aranges`, `.rela.debug_aranges` (7 debug relocations), `llvm-dwarfdump --verify` `No errors.`,
    and `llvm-objcopy --strip-debug` matches plain byte-for-byte (`STRIP_DEBUG_NORMALIZED_VS_PLAIN=BYTE_IDENTICAL`).
  - Unfiltered local untimed `wf_bench --corpora check` with `bench_corpora.c` env vars: `exit 0` across all 8 corpora
    (`sqlite3` hash `14a3058d7a4e2831`, `9,507,037` bytes).
- **Checksums (`manifest.txt`, `raw-sha256sums.txt`):**
  - `wf_bench` (`7a855b03363622e9d1cc7b4f970280d68554e032`): `589c8adfdeab0969520b3c01e3d48a39eac73b55b27c99fa954fc4ef2dcf5f52`
  - `buster-cc-6915` (`744e18583d4b9c126f068af53d27be0e6a6d588c`): `88f73311d715c8978c55bbb46b23a6de47a54a7c40167ba3b476d6c64660c66a` (`wf_cc.o` `925ffeca...`, `wf_cc_dbg.o` `1cf006eb...`)
  - `sqlite3.c` (`9,507,037` B): `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d` (`sqlite3.h` `9e69a135...`, `sqlite3ext.h` `ac9645e5...`)
  - `ctrl-existing-try1.raw`: `901559f019fd42357b5c3b27372484dc124899f6143e6ee1cbc5dcbdf8dd8e91`
  - `ctrl-existing-try2.raw`: `cc830bcd1a45a6576d693861748085264fd534b23428ec3204f3af0a60fc73c2`
  - `ctrl-new-try1.raw`: `d41ea5b88601ea8d5906160a639492595e880f2583b37f80965dd78973227b93`
  - `ctrl-new-try2.raw`: `47cb98d0b386308e69a7cb5e36a9e22582e658c9732fefc4e0064d320907dd3a`
  - `g1-existing.raw` (`629,163` B): `c44a15a8da5acda78605ca62da756fbbf3a6c3de8e5fe0b3af65272facdb3012` (`g1-raw-sha256sums.txt`)
  - `g1-new.raw` (`629,258` B): `e32c1a9eedc2e842cc18245006d50826e396faff9099e3c1edd23ce710c4853d` (`g1-raw-sha256sums.txt`)

## Hold metadata, lock proof, isolation, and counts (`benchpress`)

Host: `Linux benchpress 6.18.50-2-lts #1 SMP PREEMPT_DYNAMIC Tue, 08 Sep 2026 10:48:06 +0000 x86_64 GNU/Linux`
(AMD Ryzen 7 9700X, `cpus_online=0-9,11-15`, `cpu2_siblings=2`, `no SMT sibling online`). Every hold used
`EXCLUSIVE_OWNER=neon-7191-ref`, `EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/7191`, one short hold per run.
Note: local home-directory path prefixes in `build-6915.log` and `*.lock.log` were normalized to `./` and `~/` for publication.

| Attempt | UTC window (hold) | `HOLD_EXIT` / `wf_bench_exit` | Lock wait & settle (`*.lock.log`) | Loadavg (before -> after) | Live vs local `--read-raw` |
| --- | --- | --- | --- | --- | --- |
| `ctrl-existing-try1` | `17:32:41Z`–`17:33:12Z` (31 s) | `0` / `0` | waited behind `codex-7014` (`#7014`); clean settle, 0 busy warnings | `2.29` -> `1.72` (idle `ps`) | `IDENTICAL (exit 0)` |
| `ctrl-existing-try2` | `17:34:12Z`–`17:34:43Z` (31 s) | `0` / `0` | waited behind `codex-7014` (`#7014`); `settle: 0.75 s (sync 0.24 s), quiet, 0.03 busy CPUs`, 0 busy warnings | `3.36` -> `2.43` (idle `ps`) | `IDENTICAL (exit 0)` |
| `ctrl-new-try1` | `17:35:43Z`–`17:36:15Z` (32 s) | `0` / `0` | waited behind `codex-7014` (`#7014`); `settle: 0.94 s (sync 0.44 s), quiet, 0.00 busy CPUs`, 0 busy warnings | `4.03` -> `2.84` (idle `ps`) | `IDENTICAL (exit 0)` |
| `ctrl-new-try2` | `17:37:09Z`–`17:37:41Z` (32 s) | `0` / `0` | waited behind `codex-7014` (`#7014`); `settle: 0.73 s (sync 0.22 s), quiet, 0.00 busy CPUs`, 0 busy warnings | `2.85` -> `2.12` (idle `ps`) | `IDENTICAL (exit 0)` |

All four raw files contain exact counts: `header=1, first=32, warmup=128, sample=3200 (self=1600, other=1600), footer=1`.

## Exact raw intervals (6-decimal `wf_bench` and 12-decimal IEEE-754 double)

Control criterion: `lo <= 1.0 <= hi` and `max(ratio - lo, hi - ratio) <= 0.005` for both intervals and both metrics.

| Attempt | Metric | Interval | `wf_bench` 6-decimal | Full double (12-decimal) | `ratio - lo` | `hi - ratio` | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `ctrl-existing-try1` | `time` | `between-files` | `1.001393 [0.997402, 1.005400]` | `1.001393052707 [0.997402224248, 1.005399849359]` | `0.003990828459` | `0.004006796653` | PASS |
| `ctrl-existing-try1` | `time` | `between-rounds` | `1.001469 [1.001326, 1.001613]` | `1.001469305538 [1.001325906741, 1.001612724871]` | `0.000143398797` | `0.000143419333` | **FAIL** (misses `1.0`) |
| `ctrl-existing-try1` | `cycles` | `between-files` | `1.001369 [0.997376, 1.005377]` | `1.001368831565 [0.997376286296, 1.005377359186]` | `0.003992545270` | `0.004008527621` | PASS |
| `ctrl-existing-try1` | `cycles` | `between-rounds` | `1.001490 [1.001351, 1.001629]` | `1.001489730590 [1.001350780074, 1.001628700387]` | `0.000138950516` | `0.000138969797` | **FAIL** (misses `1.0`) |
| `ctrl-existing-try2` | `time` | `between-files` | `0.999254 [0.997277, 1.001235]` | `0.999253810694 [0.997276766200, 1.001234774565]` | `0.001977044493` | `0.001980963872` | PASS |
| `ctrl-existing-try2` | `time` | `between-rounds` | `0.999337 [0.999104, 0.999569]` | `0.999336507833 [0.999103892941, 0.999569176884]` | `0.000232614893` | `0.000232669051` | **FAIL** (misses `1.0`) |
| `ctrl-existing-try2` | `cycles` | `between-files` | `0.999267 [0.997299, 1.001239]` | `0.999267185830 [0.997298907381, 1.001239348893]` | `0.001968278450` | `0.001972163062` | PASS |
| `ctrl-existing-try2` | `cycles` | `between-rounds` | `0.999338 [0.999113, 0.999563]` | `0.999337848844 [0.999112535744, 0.999563212755]` | `0.000225313100` | `0.000225363911` | **FAIL** (misses `1.0`) |
| `ctrl-new-try1` | `time` | `between-files` | `0.999172 [0.997114, 1.001234]` | `0.999172001849 [0.997113874141, 1.001234377708]` | `0.002058127708` | `0.002062375858` | PASS |
| `ctrl-new-try1` | `time` | `between-rounds` | `0.999141 [0.998961, 0.999320]` | `0.999140714590 [0.998961390041, 0.999320071329]` | `0.000179324549` | `0.000179356739` | **FAIL** (misses `1.0`) |
| `ctrl-new-try1` | `cycles` | `between-files` | `0.999158 [0.997143, 1.001176]` | `0.999157505964 [0.997142920301, 1.001176161811]` | `0.002014585663` | `0.002018655847` | PASS |
| `ctrl-new-try1` | `cycles` | `between-rounds` | `0.999159 [0.998992, 0.999326]` | `0.999158982753 [0.998992172644, 0.999325820716]` | `0.000166810109` | `0.000166837963` | **FAIL** (misses `1.0`) |
| `ctrl-new-try2` | `time` | `between-files` | `0.998313 [0.994833, 1.001805]` | `0.998312977075 [0.994832896695, 1.001805231319]` | `0.003480080381` | `0.003492254244` | PASS |
| `ctrl-new-try2` | `time` | `between-rounds` | `0.998379 [0.998125, 0.998633]` | `0.998378538542 [0.998124595146, 0.998632546545]` | `0.000253943395` | `0.000254008004` | **FAIL** (misses `1.0`) |
| `ctrl-new-try2` | `cycles` | `between-files` | `0.998297 [0.994837, 1.001769]` | `0.998296995183 [0.994837203790, 1.001768818852]` | `0.003459791392` | `0.003471823669` | PASS |
| `ctrl-new-try2` | `cycles` | `between-rounds` | `0.998385 [0.998142, 0.998629]` | `0.998385222259 [0.998141860815, 0.998628643038]` | `0.000243361444` | `0.000243420779` | **FAIL** (misses `1.0`) |

## Observed per-copy and round spread (`variance-decomposition.log`, unmodified)

The table below lists the directly observed quantities from the four raw files (wall time). Unmodified `variance-decomposition.log` also prints an illustrative conditional normal-model column (`null P(|delta_files| <= hw_rounds)`), omitted here because its distributional assumptions are not established by these four runs.

| Attempt | `mean(y_F)` | `mean(y_R)` | `SE_files` (95% hw) | `SE_rounds` (95% hw) | `SE_files / SE_rounds` | Copy outliers (`>= 0.6%` from median) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `ctrl-existing-try1` | `+0.1326%` | `+0.1458%` | `0.1689%` (`0.3993%`) | `0.0067%` (`0.0143%`) | `25.3x` | `set7:B2 (+2.69%, F=9.451/R=9.441 ms)` |
| `ctrl-existing-try2` | `-0.0672%` | `-0.0821%` | `0.0838%` (`0.1980%`) | `0.0109%` (`0.0233%`) | `7.7x` | `set2:B1 (+1.02%, F=9.284/R=9.297 ms)` |
| `ctrl-new-try1` | `-0.0986%` | `-0.0670%` | `0.0872%` (`0.2062%`) | `0.0084%` (`0.0179%`) | `10.4x` | `set3:A2 (+1.14%, F=9.443/R=9.444 ms)` |
| `ctrl-new-try2` | `-0.1789%` | `-0.1588%` | `0.1477%` (`0.3492%`) | `0.0119%` (`0.0254%`) | `12.5x` | `set5:A2 (+2.53%, F=9.572/R=9.567 ms)` |

## `-g1` vs plain unqualified diagnostics (one hold per state, authorized by David)

Pre-run validation (`g1-precheck.log`, `g1-stage-benchpress.log`) confirmed identical SHA-256 digests against
`manifest.txt` for `buster-cc-6915`, `wf_bench` (`7a855b03`), and pinned `sqlite3.{c,h}` / `sqlite3ext.h` locally
and on `benchpress` (`~/buster-fast-bench/7191-hist-6915-g1`, cleaned up afterward with `ZERO_STRAY_PROCS`). Both
runs used the exact same `wf_bench` flags (`--cpu 2 --reps 25 --repeat 2 --copies 8 --core-cycles --equalize-stack
--pair --both-orders`) with `A1`/`A2` plain and `B1`/`B2` adding `-g1`. Each run executed in its own short
`exclusive.sh` hold (`EXCLUSIVE_OWNER=neon-7191-ref`, `EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/7191`).

### Hold metadata, lock proof, isolation, and counts (`g1-existing`, `g1-new`)

Host: `Linux benchpress 6.18.50-2-lts #1 SMP PREEMPT_DYNAMIC Tue, 08 Sep 2026 10:48:06 +0000 x86_64 GNU/Linux`
(`cpus_online=0-9,11-15`, `cpu2_siblings=2`, `no SMT sibling online`). Local home-directory path prefixes in
`g1-*.lock.log` were normalized to `~/`.

| Run | UTC window (hold) | `HOLD_EXIT` / `wf_bench_exit` | Lock wait & settle (`g1-*.lock.log`) | Loadavg (before -> after) | Live vs local `--read-raw` |
| --- | --- | --- | --- | --- | --- |
| `g1-existing` | `18:03:14Z`–`18:03:46Z` (32 s) | `0` / `0` | waited behind `codex-7014` (`#7014`); `settle: 0.77 s (sync 0.26 s), quiet, 0.00 busy CPUs`, 0 busy warnings | `3.16` -> `2.31` (idle `ps`) | `IDENTICAL (exit 0)` (`g1-replay-diff.log`) |
| `g1-new` | `18:04:42Z`–`18:05:15Z` (33 s) | `0` / `0` | waited behind `codex-7014` (`#7014`); `settle: 0.70 s (sync 0.20 s), quiet, 0.00 busy CPUs`, 0 busy warnings | `2.84` -> `2.11` (idle `ps`) | `IDENTICAL (exit 0)` (`g1-replay-diff.log`) |

Both raw files contain exact counts: `header=1, first=32, warmup=128, sample=3200 (self=1600, other=1600), footer=1`.

### Exact `-g1` vs plain intervals (unqualified diagnostics; compared against unchanged `1.10` / `1.11` upper bounds)

> **Unqualified status:** `verify_both_orders.py` (`g1-*.precision.log`) checks only the arithmetic inequality
> `hi <= limit` (`1.10` for `existing`, `1.11` for `new`). Being below the upper bound does **not** qualify either
> state because the four all-plain controls failed on `between-rounds`.

| Run (limit) | Metric | Interval | `wf_bench` 6-decimal | Full double (12-decimal) | `limit - hi` | Diagnostic status |
| --- | --- | --- | --- | --- | ---: | --- |
| `g1-existing` (`<= 1.10`) | `time` | `between-files` | `1.089182 [1.086451, 1.091920]` | `1.089182048180 [1.086451242618, 1.091919717648]` | `+0.008080282352` | **UNQUALIFIED** (controls failed; `hi <= 1.10`) |
| `g1-existing` (`<= 1.10`) | `time` | `between-rounds` | `1.089340 [1.089095, 1.089586]` | `1.089340302704 [1.089095141680, 1.089585518915]` | `+0.010414481085` | **UNQUALIFIED** (controls failed; `hi <= 1.10`) |
| `g1-existing` (`<= 1.10`) | `cycles` | `between-files` | `1.089073 [1.086318, 1.091836]` | `1.089073352216 [1.086317958386, 1.091835734971]` | `+0.008164265029` | **UNQUALIFIED** (controls failed; `hi <= 1.10`) |
| `g1-existing` (`<= 1.10`) | `cycles` | `between-rounds` | `1.089333 [1.089083, 1.089583]` | `1.089333124755 [1.089083347370, 1.089582959427]` | `+0.010417040573` | **UNQUALIFIED** (controls failed; `hi <= 1.10`) |
| `g1-new` (`<= 1.11`) | `time` | `between-files` | `1.091802 [1.090892, 1.092714]` | `1.091802198272 [1.090891530824, 1.092713625938]` | `+0.017286374062` | **UNQUALIFIED** (controls failed; `hi <= 1.11`) |
| `g1-new` (`<= 1.11`) | `time` | `between-rounds` | `1.091793 [1.091411, 1.092175]` | `1.091792729059 [1.091411037279, 1.092174554325]` | `+0.017825445675` | **UNQUALIFIED** (controls failed; `hi <= 1.11`) |
| `g1-new` (`<= 1.11`) | `cycles` | `between-files` | `1.091751 [1.090847, 1.092656]` | `1.091751271652 [1.090847121123, 1.092656171588]` | `+0.017343828412` | **UNQUALIFIED** (controls failed; `hi <= 1.11`) |
| `g1-new` (`<= 1.11`) | `cycles` | `between-rounds` | `1.091757 [1.091407, 1.092106]` | `1.091756520865 [1.091407042378, 1.092106111258]` | `+0.017893888742` | **UNQUALIFIED** (controls failed; `hi <= 1.11`) |

## Files

- `commands.txt`: Part A (sanitized verbatim executed invocations for controls and `-g1` diagnostics) and Part B (clearly labeled reconstructed replay recipe).
- `manifest.txt`, `raw-sha256sums.txt`, `build-6915.log`, `mode-and-input-verify.log`, `stage-benchpress.log`, `replay-diff.log`, `variance-decomposition.log`, `verify_both_orders.py`.
- `g1-precheck.log`, `g1-stage-benchpress.log`, `g1-replay-diff.log`, `g1-raw-sha256sums.txt`.
- `ctrl-{existing,new}-try{1,2}.{raw,stdout.log,stderr.log,meta.log,lock.log,replay.log,precision.log}` (each `.raw` file is `627,578` bytes, `~613 KiB` / `627.6 kB`, unmodified).
- `g1-{existing,new}.{raw,stdout.log,stderr.log,meta.log,lock.log,replay.log,precision.log}` (`g1-existing.raw` is `629,163` bytes [`~614 KiB` / `629.2 kB`]; `g1-new.raw` is `629,258` bytes [`~615 KiB` / `629.3 kB`]; every file is under the `1,000,000`-byte per-file limit; total record `~3.85 MB` / `~3.67 MiB` `< 50 MB`).
