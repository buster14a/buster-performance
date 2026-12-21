# buster#5789 on the 9700X: the same bytes in another file, and `wf_bench --pair --copies`

[buster#5789](https://github.com/buster14a/buster/issues/5789), after buster#5749's record
`wavefront-narrow-call-5747-2026-12-21` (sections 4 and 5). Host: benchpress (Ryzen 7 9700X), kernel 6.18.50-2-lts,
transparent huge pages `always` for anonymous memory and `never` for shmem (every per-size `hugepages-*kB` but 2 MiB
`never`), `CONFIG_READ_ONLY_THP_FOR_FS=y`, perf 7.2.9, CPU 2 (its SMT sibling offline), every measurement one
`exclusive.sh` grant. No run waited for the lock or listed another busy process. Binaries: `meta/binaries.sha256`,
buster#5749's builds of main 6141fb5 and head b724cfc. `wf_bench` built from buster `0739ee40`
(`scripts/wf_bench-as-run.c`, the same but for its header comment) with the 9700X job's Clang 23.1.4,
`-O2 -march=znver5 -static`; `--self-test` passed on the host.

## 1. What a file's physical pages do (`scripts/exp1.sh`, `logs/exp1.log`)

Six fresh copies of main's p0 `buster-wf-cc` on btrfs (`cp --reflink=never`, h1-h6), six in `/dev/shm` (s1-s6) and two
much-run originals of buster#5749 (main p0, head p48, read in place). Each file: `scripts/pageprobe.c` (root:
`/proc/self/pagemap` and `/proc/kpageflags` for every page of the executable segment), then `perf stat -r 15` of
`sqlite3.c`'s `-c` in two event groups. Two rounds, then the btrfs copies' pages dropped (`POSIX_FADV_DONTNEED`), read
back with `cat` and measured again (`evicted`). Each cell is the mean of 15 runs.

| file | round | cycles:u | instructions:u | `L1-icache-load-misses` (0x81) | `ic_tag_hit_miss` miss | IC requests to L2 | IC fills missing L2 | L1 iTLB misses | 16 KiB groups |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| orig-base-p0 | r1 | 45.26M | 102.79M | 295.8k | 3.06M | 1.25M | 95.7k | 19.7k | 19 |
| orig-head-p48 | r1 | 45.74M | 102.55M | 521.4k | 3.11M | 1.32M | 104.3k | 32.7k | 3 |
| h1 | r1 | 45.28M | 102.79M | 339.5k | 3.02M | 1.25M | 102.1k | 35.7k | 0 |
| h2 | r1 | 45.43M | 102.79M | 376.5k | 3.02M | 1.25M | 98.6k | 35.2k | 0 |
| h3 | r1 | 45.58M | 102.79M | 483.0k | 2.99M | 1.28M | 98.1k | 35.8k | 0 |
| h4 | r1 | 45.20M | 102.79M | 293.3k | 3.07M | 1.26M | 96.9k | 35.2k | 0 |
| h5 | r1 | 45.20M | 102.79M | 297.3k | 3.05M | 1.25M | 99.1k | 35.5k | 0 |
| h6 | r1 | 45.20M | 102.79M | 307.3k | 3.06M | 1.26M | 98.4k | 35.7k | 0 |
| s1 | r1 | 45.12M | 102.79M | 309.1k | 3.04M | 1.26M | 97.9k | 35.5k | 0 |
| s2 | r1 | 45.29M | 102.79M | 357.1k | 2.99M | 1.25M | 98.8k | 35.7k | 0 |
| s3 | r1 | 45.16M | 102.79M | 321.7k | 3.02M | 1.25M | 98.6k | 35.7k | 0 |
| s4 | r1 | 45.20M | 102.79M | 299.9k | 3.06M | 1.26M | 97.6k | 35.9k | 0 |
| s5 | r1 | 45.13M | 102.79M | 305.4k | 3.05M | 1.26M | 97.6k | 35.3k | 0 |
| s6 | r1 | 45.16M | 102.79M | 311.5k | 3.04M | 1.25M | 97.3k | 35.5k | 0 |
| orig-base-p0 | r2 | 44.96M | 102.79M | 295.2k | 3.05M | 1.25M | 97.0k | 19.5k | 19 |
| orig-head-p48 | r2 | 45.73M | 102.55M | 522.6k | 3.10M | 1.32M | 99.0k | 32.7k | 3 |
| h1 | r2 | 45.03M | 102.79M | 339.9k | 3.02M | 1.25M | 98.6k | 35.6k | 0 |
| h2 | r2 | 45.47M | 102.79M | 377.0k | 3.02M | 1.25M | 98.6k | 35.7k | 0 |
| h3 | r2 | 45.56M | 102.79M | 482.7k | 2.99M | 1.28M | 98.1k | 35.5k | 0 |
| h4 | r2 | 45.17M | 102.79M | 292.7k | 3.08M | 1.26M | 96.9k | 35.9k | 0 |
| h5 | r2 | 44.96M | 102.79M | 296.2k | 3.05M | 1.26M | 98.8k | 35.3k | 0 |
| h6 | r2 | 45.15M | 102.79M | 306.5k | 3.05M | 1.26M | 98.6k | 36.0k | 0 |
| s1 | r2 | 45.16M | 102.79M | 309.1k | 3.04M | 1.26M | 100.9k | 35.9k | 0 |
| s2 | r2 | 45.10M | 102.79M | 357.6k | 3.00M | 1.25M | 98.7k | 35.2k | 0 |
| s3 | r2 | 45.11M | 102.79M | 322.8k | 3.02M | 1.25M | 98.6k | 35.8k | 0 |
| s4 | r2 | 45.09M | 102.79M | 299.2k | 3.06M | 1.26M | 97.3k | 35.3k | 0 |
| s5 | r2 | 45.06M | 102.79M | 305.5k | 3.05M | 1.26M | 97.5k | 35.3k | 0 |
| s6 | r2 | 45.14M | 102.79M | 311.5k | 3.04M | 1.25M | 98.2k | 35.7k | 0 |
| h1 | evicted | 45.24M | 102.79M | 316.3k | 3.04M | 1.25M | 99.1k | 35.7k | 0 |
| h2 | evicted | 45.06M | 102.79M | 313.9k | 3.06M | 1.26M | 98.4k | 35.6k | 0 |
| h3 | evicted | 45.13M | 102.79M | 315.8k | 3.03M | 1.25M | 97.9k | 35.5k | 0 |
| h4 | evicted | 45.28M | 102.79M | 327.5k | 3.02M | 1.25M | 98.4k | 35.4k | 0 |
| h5 | evicted | 45.17M | 102.79M | 308.6k | 3.04M | 1.25M | 98.2k | 35.8k | 0 |
| h6 | evicted | 45.04M | 102.79M | 301.5k | 3.04M | 1.25M | 98.2k | 35.9k | 0 |

- **No large folio, no THP.** Every page of every file, originals included, is an order-0 page
  (`compound=0 thp=0` in the log). `buster-wf-cc`'s text mapping (0x401000-0x582000) is under the aligned 2 MiB that
  khugepaged needs to fold file text, so it can't.
- **`L1-icache-load-misses` is raw event 0x81.** perf resolves it to legacy cache config 0x10001, and the kernel
  (v6.18 `arch/x86/events/amd/core.c`, `amd_hw_cache_event_ids_f17h`, used for every family from 0x17) maps that to
  0x0081, Zen 1's instruction-cache miss. Zen 5 doesn't document 0x81. `r81:u` reads the same count (section 2).
- **Its count is a property of the file's frames.** Within 0.1% from round to round on one file (h3 483.0 K and
  482.7 K, h2 376.5 K and 377.0 K, the head original 521.4 K and 522.6 K), 293 K to 483 K across copies, and moved by
  a page drop and read-back (h3 to 315.8 K, h2 to 313.9 K, h4 from 293 K to 327 K).
- **Cycles follow it**, beyond the runs' 0.3% noise: h3 (483 K) read 45.58 M and 45.56 M, h2 (377 K) 45.43 M and
  45.47 M, against 44.96 M to 45.28 M for the files near 300 K. The documented L1I miss event (`ic_tag_hit_miss`) moves
  2.7% between files and not with the cycles: h3 reads the fewest. IC requests to L2 move up to 2.9% between copies
  (h3, the copy with the most 0x81, reads the most), and IC fills that miss L2 up to 5% in no order of the files.
- **Contiguous frames coalesce in the iTLB.** The main original has 19 groups of four physically consecutive,
  16 KiB-aligned frames and takes 19.6 K L1 iTLB misses; fresh copies have none and take 35 K.

## 2. Copies in one 2 MiB folio each (`scripts/exp2.sh`, `scripts/collapse.c`, `logs/exp2.log`)

`id1` and `id2`, two fresh copies: `L1-icache-load-misses` and `r81` read 289,298 and 289,298, 328,561 and 328,561.
`r80` read 5.31 M on both, `ic_cache_fill_l2` 1.171 M and 1.153 M, `ic_cache_fill_sys` 91.4 K and 97.4 K.

Then twelve fresh btrfs copies: six folded by `collapse.c` (`MADV_COLLAPSE` on a read-only executable mapping of the
file's first 2 MiB at a 2 MiB-aligned address; `CONFIG_READ_ONLY_THP_FOR_FS`), every page then in one THP, the same
frame colours in every copy (one `pageprobe` digest) and 95 coalescible groups; six left in 4 KiB pages.
Interleaved, two rounds:

| file | round | folio | cycles:u | 0x81 | `ic_tag_hit_miss` miss | IC requests to L2 | IC fills missing L2 | L1 iTLB misses |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| huge1 | r1 | 2 MiB | 45.02M | 281.5k | 3.04M | 1.23M | 94.5k | 1.2k |
| small1 | r1 | 4 KiB pages | 45.04M | 299.8k | 3.05M | 1.26M | 97.7k | 35.3k |
| huge2 | r1 | 2 MiB | 45.08M | 281.9k | 3.05M | 1.24M | 94.8k | 1.1k |
| small2 | r1 | 4 KiB pages | 45.18M | 306.7k | 3.06M | 1.26M | 97.6k | 35.5k |
| huge3 | r1 | 2 MiB | 45.04M | 282.6k | 3.03M | 1.23M | 94.7k | 1.2k |
| small3 | r1 | 4 KiB pages | 45.16M | 294.9k | 3.06M | 1.26M | 97.8k | 35.0k |
| huge4 | r1 | 2 MiB | 44.90M | 283.2k | 3.03M | 1.23M | 94.8k | 1.0k |
| small4 | r1 | 4 KiB pages | 45.04M | 328.2k | 3.02M | 1.25M | 98.7k | 35.1k |
| huge5 | r1 | 2 MiB | 44.94M | 283.7k | 3.05M | 1.24M | 95.0k | 1.0k |
| small5 | r1 | 4 KiB pages | 45.06M | 312.3k | 3.04M | 1.26M | 97.4k | 35.6k |
| huge6 | r1 | 2 MiB | 45.16M | 282.4k | 3.04M | 1.24M | 94.7k | 1.1k |
| small6 | r1 | 4 KiB pages | 45.21M | 337.3k | 3.00M | 1.24M | 97.9k | 35.8k |
| huge1 | r2 | 2 MiB | 44.87M | 281.4k | 3.04M | 1.23M | 94.3k | 1.2k |
| small1 | r2 | 4 KiB pages | 45.11M | 299.9k | 3.05M | 1.26M | 97.7k | 35.2k |
| huge2 | r2 | 2 MiB | 45.11M | 282.2k | 3.03M | 1.23M | 94.4k | 0.8k |
| small2 | r2 | 4 KiB pages | 45.17M | 308.3k | 3.06M | 1.26M | 97.6k | 35.6k |
| huge3 | r2 | 2 MiB | 44.89M | 282.5k | 3.04M | 1.23M | 94.7k | 1.1k |
| small3 | r2 | 4 KiB pages | 44.97M | 294.8k | 3.05M | 1.26M | 97.4k | 35.7k |
| huge4 | r2 | 2 MiB | 45.08M | 282.7k | 3.04M | 1.24M | 95.0k | 1.1k |
| small4 | r2 | 4 KiB pages | 45.12M | 328.6k | 3.02M | 1.25M | 98.6k | 35.4k |
| huge5 | r2 | 2 MiB | 44.88M | 282.9k | 3.04M | 1.23M | 94.8k | 1.1k |
| small5 | r2 | 4 KiB pages | 45.23M | 311.8k | 3.05M | 1.26M | 97.7k | 36.3k |
| huge6 | r2 | 2 MiB | 45.16M | 281.1k | 3.04M | 1.24M | 85.3k | 1.1k |
| small6 | r2 | 4 KiB pages | 45.17M | 337.2k | 3.01M | 1.25M | 98.2k | 36.0k |

- The collapsed copies' 0x81 counts agree: 281.1 K to 283.7 K over six files and two rounds, against 294.8 K to
  337.3 K for the copies in 4 KiB pages. One placement, one count.
- They take 1 K L1 iTLB misses where the others take 35 K. Their cycles averaged 45.01 M against 45.12 M (0.25%),
  inside the rounds' noise (one file read 44.87 M and 45.02 M). This set of fresh copies held no outlier like
  section 1's h3.
- exp2.sh's header names a part (c), sampling 0x81 by address; it was not run.

## 3. `wf_bench --pair --copies 4` on a known A/B (`scripts/exp3.sh`, `logs/exp3/`)

Head b724cfc against main 6141fb5: buster#5749 found head level with main as the mean of placements, +0.06% to
+0.46% at p0. Each cell twice (s1, s2), each run one grant: four fresh copies an arm in `/dev/shm` (`--copies 4`,
two arms), and the old way, one file an arm (a copy on btrfs made for this record) and `main-again` on main's file.
`--repeat 2`, 31 rounds for `sqlite3.c`, 21 for Lua's 33 units. After-itself ratios:

| cell | one file: head/main | one file: main-again/main | copies: head/main (means) | main's copies spread | head's copies spread |
| --- | --- | --- | --- | --- | --- |
| sqlite3 p0 s1 | 1.0071 | 1.0025 | 1.0054 | 0.15% | 1.03% (copy 2 at 1.0130 of main's mean) |
| sqlite3 p0 s2 | 1.0050 | 1.0007 | 1.0017 | 0.13% | 0.33% |
| sqlite3 p1040 s1 | 1.0027 | 1.0000 | 1.0025 | 0.42% | 0.17% |
| sqlite3 p1040 s2 | 1.0030 | 1.0008 | 0.9998 | 1.08% (copies at 0.9956 to 1.0063 of their mean) | 0.08% |
| lua33 p0 s1 | 1.0038 | 1.0005 | 1.0019 | 0.35% | 0.37% |
| lua33 p0 s2 | 1.0058 | 1.0024 | 1.0030 | 0.30% | 0.98% (copy 2 at 1.0095 of main's mean) |

- The one-file A/A control reads 1.0000 to 1.0025 in every cell; the copies show main's own bytes reading up to
  1.08% apart, and head's 1.03%, which it cannot see.
- With four copies the ratio of means moved by 0.37 points between sets at p0 and 0.27 at p1040, where one copy of
  four read 1% off. A sub-1% difference needs four to eight copies an arm, read against the base's spread.
- The one-file head read higher than the copies' mean in all six cells, by 0.02 to 0.33 points (its file a copy in
  4 KiB pages on btrfs).

## Limitations

- Which physically indexed structure makes the difference is not shown. The L2 (1 MiB, 16 ways: a 4 KiB frame's
  low four PFN bits pick its sixteenth of the sets) and the L3 are indexed by physical address. The one count that
  follows the files is an undocumented event, and the documented IC miss and fill events barely move.
- The cycles effect per file is up to about 1% on `sqlite3.c`, near the noise of 15-run `perf stat` cells, so the
  link between 0x81 and cycles rests on section 1's two high files and section 3's medians.
- One host, one kernel, one binary size. A larger executable whose text covers an aligned 2 MiB can be folded by
  khugepaged on this host (`FileHugePages` 251 MB when this ran), which is another way a much-run file can differ.

## Files

- `scripts/exp1.sh`, `scripts/exp2.sh`, `scripts/exp3.sh`: the harness as run, from
  `~/buster-fast-bench/wfcopies-claude`; `scripts/pageprobe.c`, `scripts/collapse.c`: the page probe and the folder;
  `scripts/wf_bench-as-run.c`: the `wf_bench` measured.
- `logs/exp1.log`, `logs/exp2.log`: probe lines and `perf stat -x,` rows; `logs/exp3.log` and `logs/exp3/*.txt`,
  `*.raw`: each `wf_bench` invocation's summary and raw samples.
- `meta/binaries.sha256`: the measured binaries (not kept).

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnwSKALqEAGmuvjMc9i)
Model: Anthropic / claude-opus-5-5
