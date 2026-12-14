# #2924 PR takeover: whole-compiler A/B against main (2026-11-29)

One Claude session (https://claude.ai/code/session_01TiDLnuSzYCds2kZbZugPkJ) took the eleven open #2924 PRs
(#3680, #3683, #3689, #3693, #3695, #3697, #3704, #3728, #3733, #3736, #3742) to merge readiness at David's request.
Each PR, merged with the main of its run, was measured against that main on the 9700X (benchpress), under the lock.

## Method (`ab.sh`, `queue.sh`)

- Release builds of main (`base`) and of the PR merged with main (`head`), each at four code placements:
  `./build.sh shifts --config Release --jobs 8 DIR main_unit_checker.c 0 256 1024 3072`.
- Output identity first: each spec compiled once by each build's `compiler-0` in the same directory (`-g` objects name
  their compile directory), with sha256 of every object, of `-E` output and of linked executables, plus stderr and status
  (lock messages filtered out). Every spec of every PR was identical (`runs/*/obj/*/*.sha`).
- Timing: `compiler time-runs --copies 2 --runs 3` over the eight binaries (24 processes a label), two rounds with the
  order swapped. CPU 2 for compiles and `-E`; CPUs 0-7 for `link-foreign` (1 and 8 lanes).
- Specs: `tierN-{lua,sqlite,musl}` = `-g -c --lanes 1 [--tier1]` over Lua 5.4.8's sources, sqlite3.c and musl's
  sources (the corpus `preprocessor-391e729af658` and the inputs of the earlier #2924 records); `pp-*` = `-E`;
  `ppC-*`/`ppCC-*` = `-E -C`/`-E -CC`; `linkN-*` = `link-foreign --lanes N` of the gcc `-g` objects of
  `d-foreign-debug-relocations`.
- Verdicts read user instructions first (they repeat to about 1e-5 here; `instr.sh`, `instr.txt`), then user cycles,
  whose placement spread is 0.2-4% (SQLite Tier 0 is bimodal). A cycle delta whose sign flips with the run order, with
  instructions equal, is an order or placement effect.

## Results

| PR | Instructions vs main | Verdict |
| --- | --- | --- |
| #3704 parser recovery | within 0.001% | parity; merged |
| #3689 branch sizing | -0.001% to -0.015% | merged |
| #3683 member lookup | within 0.001% | merged |
| #3695 CFG targets | Tier 1 -0.07% to -0.14% | merged |
| #3728 preceding newlines | `-E` -0.03% to -0.40% | merged |
| #3742 wide raw strings | within 0.013% (lower) | merged |
| #3736 `-C` arguments | as submitted: `-E` Lua +0.278%, Tier 0 Lua +0.138%; after `7fda34ca3` (the `-C` collector out of line): +0.036% / +0.003%, `-C` -0.07% to -1.4% | merged |
| #3733 debug relocations | links -0.006% to -0.021% | queued |
| #3693 literal kinds | `-E` +0.007% to +0.045%, Tier 0 within 0.006% | queued |
| #3697 dollar punctuation | `-E` +0.012% to +0.014% (main merged with a semantic conflict fixed: `pp_file_lex_flags`) | queued |
| #3680 decoder stack (WIP base) | Tier 1 -0.07% to -0.14%, but Tier 1 cycles +0.1% to +0.5% in both rounds | held for David |

`prof.sh` (`runs/pr3680/prof/`): perf stat and a symbol profile of 8 Tier 1 Lua compiles for #3680: no single symbol
differs (main's `instruction_is_valid` 1.06% is the stack's `x86_validate` 0.95%).
