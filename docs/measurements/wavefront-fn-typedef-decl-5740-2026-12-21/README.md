# Wavefront #5740: functions declared through function typedefs — 9700X A/B

Pull request: [buster14a/buster#5785](https://github.com/buster14a/buster/pull/5785) (issue [#5740](https://github.com/buster14a/buster/issues/5740), follow-up [#5784](https://github.com/buster14a/buster/issues/5784)).

Host: Ryzen 7 9700X (`benchpress`), every run under `~/buster-fast-bench/exclusive.sh`, pinned to CPU 2.
Binaries: static `buster-wf-cc` built in a cloud container with clang 23.1.8:
`clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c`.
Inputs: `sqlite3.c` from the frozen corpus (`tools/ci/fetch-corpus.sh`) and Lua 5.4.8's 32 library/interpreter-core units (`src/*.c` without `lua.c` and `luac.c`) as one batch.
Every head gave byte-identical objects to its main on both inputs (logged at the top of each run).

## After review (head `7e3b809`, binding from #5598's descriptor, vs merge base `e2096eb`)

| | main `wf-main3` | head `wf-head10` | delta |
|---|---|---|---|
| sqlite3.c, user instructions | 105,487,002 | 105,620,918 | +0.13% |
| Lua batch, user instructions | 91,368,283 | 91,467,077 | +0.11% |
| sqlite3.c wall, `wf_bench --pair` (after itself / after other) | | | 0.9943 / 0.9936 |
| Lua batch wall, `wf_bench --pair` | | | 1.0004 / 0.9994 |

SHA-256 `wf-head10` c142533347d860ac381bb9a713a6893a406a3e0ed5aac7da21fb285828fa660b. Log: `logs/bench12.log`.

## Before review (head `03cb617` vs its merge base `e2096eb`)

| | main `wf-main3` | head `wf-head9` | delta |
|---|---|---|---|
| sqlite3.c, user instructions | 105,487,049 | 105,683,123 | +0.19% |
| Lua batch, user instructions | 91,368,278 | 91,565,974 | +0.22% |
| sqlite3.c wall, `wf_bench --pair` (after itself / after other) | | | 1.0017 / 1.0008 |
| Lua batch wall, `wf_bench --pair` | | | 0.9996 / 0.9995 |

SHA-256: `wf-main3` f8450ef1951df285526b0605699338f46031ed29d4386577f9532f05a168efbf,
`wf-head9` eedd3842b9dcb8e08b4fa44721773a729c5282b4dedebaa5d1b62b460628474e.
Logs: `logs/bench10.log` (counts), `logs/bench11.log` (wall pair).

## How the overhead was found and removed

| Run | Arms | sqlite3.c instr vs main | Lua instr vs main | Log |
|---|---|---|---|---|
| bench2 | first version (merged with #5598) | +0.27% | **+3.3%** | `logs/bench2.log` |
| bench3 | specifier scan gated on `eng->seen_fn_typedef` | +0.25% | +0.18% | `logs/bench3.log` |
| bench4 | warm-path check moved behind the flag | +0.34% | +0.16% | `logs/bench4.log` |
| bench5 | bisect: field only, no warm check, no fast-path check, neither | warm check ≈ +0.17%, fast-path check ≈ 0, rest ≈ +0.17% | | `logs/bench5.log` |
| bench6 | warm path back to main's; dispatcher diverts `F name` to the cold path | +0.16% | +0.15% | `logs/bench6.log` |
| bench7/8 | typedef-path refactors (h6/h7) | +0.16% | +0.23% (worse, reverted) | `logs/bench7.log`, `logs/bench8.log` |
| bench9 | after merging #5571 (typedef alignment in the binding's upper half) | +0.25% | +0.28% | `logs/bench9.log` |
| bench10/11 | `wf_bind_td_align` tests the upper half before the function type | +0.19% | +0.22% | `logs/bench10.log`, `logs/bench11.log` |

The +3.3% came from the scan for a function typedef among the specifiers running on every cold local
declaration and slow file-scope declaration (over 12,000 times in Lua's batch, which has no function typedef).
bench8 also shows the size of placement effects on Lua's wall time: arms h6 and h7 have the same instruction
count and differ by 1.3% in time.

`scripts/` holds the run scripts as they ran (`bench5.sh` from the `v/` directory of variants).
