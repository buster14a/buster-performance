# #5349: compact MEDIUM_UNIT tables in the shared 2 MiB vfs_slab THP

[buster#5349](https://github.com/buster14a/buster/issues/5349) (Phase 1A of
[buster#5296](https://github.com/buster14a/buster/issues/5296)), measured 2026-12-21 on the Ryzen 7 9700X
(`benchpress`, CPU 2, its sibling offline, under the host lock) with `buster-wf-cc` built from buster
`242e14c8727cf81e3f04a2bc610ea1da577fbf6d` (base) and `ba086bf6d13368245231ca255e031dd360bc6eda` (core) and `9b52375731b928c81b3027ae8daabe31a3ec070a` (final head, pipe-promotion guard from review; non-pipe path measured on this final head),
`-O3 -march=znver5 -fno-strict-aliasing -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start`,
CI's staged Clang 23.1.4. `provenance.txt` records binary SHA-256s and tool versions.

## Step 0: vfs_slab floor and first-page ranges

`vfs_floor` at the end of `wf_engine_init_ex` for `BUSTER_WF_INIT_MEDIUM_UNIT` (hello `<stdio.h>` + `main`,
67-byte source, no `DENSE_TILE`), measured by an instrumented copy of `wf_cc.c` (same flags):

| | base | head |
|---|---:|---:|
| `vfs_floor` after init | 1,753,664 B | 2,082,496 B |
| free in 2 MiB THP after init | 343,488 B | 14,656 B |
| `vfs_used` after `<stdio.h>` header text | 1,912,981 B | 2,241,813 B |
| header text | 159,317 B | 159,317 B |
| `BUSTER_WF_FIRST` `process_madvise` ranges | 62 | 33 |

The current main floor is 48,640 B above the 1,705,024 B recorded in the issue comment (intervening changes grew
`cur_dir` slots, `WfSwitchCase` and `label_off`), so the 328,832 B of compact tables leave 14,656 B of the THP before
header spill; `wf_vfs_arena_alloc_cold` populates the spill in 64 KiB stretches. `member_l1` remains 64 KiB here (no
32 KiB T8 saving from #5241 in the tree). All twelve compact caps start in the shared page: ident 2,048, macro 1,024,
str_pool 32 KiB, pp_tok 4,096, sym 512, reloc 1,024, patch 1,024, struct 256, struct_field 512, fn_sig 256,
lazy_proto 512, lazy_tok 4,096. For >=16 KiB inputs the `DENSE_TILE` work page holds the header caches, leaving
~352 KiB of the shared THP for headers and no spill.

## Cold paired runs (`wf_bench --pair`, 4 fresh copies each arm)

`scripts/pair_medium.sh` (31 rounds) and `scripts/full_corpora.sh` (15 rounds) ran base and head interleaved;
ratios are head/base of the after-itself medians (the state a fresh compiler starts in). Raw lines are under
`results/pair-*.raw`; `results/pair-summary.tsv` has the table. The 49.5 KiB base had one copy at 0.661 ms (spread
7.74%) while its other three copies were 0.613-0.617 ms; head's four copies were 0.601-0.609 ms (spread 1.30%).

## Cold fresh-process `perf stat` and RSS

31 interleaved rounds of `perf stat -e cycles,minor-faults,dTLB-load-misses -- taskset -c 2` (`results/perf-stat-5349.tsv`),
and 15 rounds of `wait4` `ru_maxrss` (`results/rss-5349.tsv`), medians:

| input | cycles base -> head | ratio | minor-faults | dTLB-load-misses | RSS KiB |
|---|---:|---:|---:|---:|---:|
| `hello.c` (67 B + `<stdio.h>`) | 2,582,847 -> 2,548,704 | 0.9868 | 148 -> 146 | 667 -> 652 | 3,564 -> 3,620 |
| `med16.c` (16.5 KiB + headers) | 3,843,459 -> 3,758,683 | 0.9779 | 175 -> 165 | 778 -> 687 | 5,820 -> 5,620 |
| `med48.c` (49.5 KiB + headers) | 4,363,012 -> 4,266,181 | 0.9778 | 212 -> 208 | 939 -> 849 | 6,108 -> 5,780 |

Final-head `perf stat` medians: `hello.c` cycles 2,533,224 -> 2,474,513 (0.9768), minor faults 148 -> 146, dTLB
667 -> 645; `med16.c` 3,781,109 -> 3,673,000 (0.9714), 174 -> 165, dTLB 772 -> 673; `med48.c` 4,296,726 -> 4,190,532
(0.9753), 212 -> 208, dTLB 931 -> 837. RSS was unchanged for `hello.c` (+56 KiB, 3,564 -> 3,620), -200 KiB on
`med16.c` (5,820 -> 5,620) and -328 KiB on `med48.c` (6,108 -> 5,780). The 29 removed `BUSTER_WF_FIRST` table ranges
were already prefaulted by `process_madvise` on base, so the minor-fault event mainly reflects the four compact
tables that were not in that list plus header spill on `hello.c`; the TLB and cycle wins are the larger effect.
`hello.c` keeps its 145 KiB of header spill in 4 KiB pages, while the 16-49 KiB units fit headers in the shared THP
and drop RSS by 200-328 KiB.

## Correctness and gates

- `scripts/run_gates.sh`: `wf_gates` all ten gates PASS on the final head tree (`build`, `self`, `tile`, `ctest`, `sqlite`,
  `lua`, `musl`, `rad`, `skip`, `san`), including `wf_test_medium_compact_growth` under ASan+UBSan+LSan.
  It generates a medium source and forces every compact table past its cap; grown caps were ident 8,192,
  macro 16,384, reloc 2,048, patch 32,768, sym 16,384, fn_sig 1,024, lazy_proto 16,384, struct 512, field 1,024,
  pp_tok 16,384, lazy_tok 32,768, str_pool 524,288, and the object was byte-identical to base's.
  `wf_test_medium_pipe_promotion_guard` forces string-pool promotion to decline and checks pipe entry is refused
  while the compact 32 KiB pool stays valid for the serial path; `--wf-pipe` objects on hello/med16/med48/pipe_asm
  match serial objects byte for byte.
- `full_corpora.sh` parity: `sqlite3.c`, `shell.c`, 33 Lua units, 1,336 musl units, RAD `raddbg_main.c`,
  `radbin_main.c`, `lnk.c`, `hello.c`, `med16.c` and `med48.c` are byte-identical between base and head.
- Local `./build.sh check-call-graph --config Release` passed (0 cycles) and `single_return check` found 0 violations;
  `style check` passed.

## Files

- `scripts/`: build, pair, full-corpora, perf, RSS/stat and gate drivers as run on benchpress.
- `results/pair-*.raw`, `results/pair-summary.tsv`: paired `wf_bench --pair` samples and summary.
- `results/perf-stat-5349.tsv`, `results/rss-5349.tsv`: per-round counters and max RSS.
- `results/rss-stat-run.log`, `results/perf-stat-run.log`: run outputs including the `vfs_floor` census.
