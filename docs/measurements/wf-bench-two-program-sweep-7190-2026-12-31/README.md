# buster#7190 verification evidence (wf_bench two-program / two-level sweeps)

Dry-run and self-test verification evidence only — **no timing runs** (9700X timing awaits independent review clearance).

- **Issue:** [buster14a/buster#7190](https://github.com/buster14a/buster/issues/7190) (part of #7187)
- **Branch:** `neon/astra-7187-7190`
- **Base commit:** `121f20e2cd45f65504e7a6a24e8e15cac48b23d1`
- **Verified head commit:** `c69cbb5c1330f8fa23b6ca1c4d49c6a9789ea191`
- **Host:** Linux/x86-64 development host (CPU 2 available; no timing)

## Files

- `wf-bench-self-test.log`: full `./build/wf_bench --self-test` output on `c69cbb5c1330f8fa23b6ca1c4d49c6a9789ea191` (exit 0), including pre-cell-1 refusal transcripts naming the offending side.
- `equalize-stack-misuse.log`: CLI misuse checks for `--equalize-stack` and `--copies` without `--pair` (exit 2).
- `targeted-isolation.log`: `./build/wf_bench --self-test` run under ambient `BUSTER_SWEEP_PAD_9`, a 24 KiB unrelated env variable, and a disposable caller git repository with poisoned `GIT_DIR`/`GIT_WORK_TREE`/`GIT_INDEX_FILE`/`GIT_COMMON_DIR`/`GIT_CONFIG_PARAMETERS` and hostile `HOME` hooks/signing (exit 0, zero leaks, caller repository unchanged).
- `faults/fault-{A,B,C}.{diff,log}`: mutations A (`wfs_time` passing head flag to `BENCH_WAVEFRONT_BASE_FLAGS`), B (`wfs_bytes_stream` dropping `got == length`), and C (`wfs_is_pr_evidence` allowing any `base != head`) applied separately on disposable exports of `c69cbb5c1330f8fa23b6ca1c4d49c6a9789ea191`; all three compile cleanly (exit 0) and fail `--self-test` (exit 1).
- `replay-legacy.log`: byte-for-byte replay of three archived legacy sweeps from `buster-performance` revision `81a3e8c10597fac4dcc3e96e78ed77bdccc6fa21` (`sweep-cc-block-lists`, `sweep-opt-block-lists`, `sweep-cxx-block-lists`), comparing pre-change `121f20e2cd45f65504e7a6a24e8e15cac48b23d1`, new `c69cbb5c1330f8fa23b6ca1c4d49c6a9789ea191`, and archived `report.md` (all `cmp` exit 0).
- `queue-and-checks.log`: raw outputs of compiler builds (`clang` and `cc`), queue consumer builds and self-tests (`queue-facts`, `queue-plan`, `receipt`, `queue-conflicts`), `style`, `single_return`, `inventory`, `git diff --check`, doc byte-size checks, and `dco audit`.
