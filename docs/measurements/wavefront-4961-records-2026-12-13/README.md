# Wavefront #4961: smaller preamble pool records (2026-12-13)

The batch preamble pool (M2.6c, [buster#4961](https://github.com/buster14a/buster/issues/4961)) restores a unit's
leading `#include` block from records. This record measures records that hold only what differs from the state the
warm reset leaves, on the Ryzen 7 9700X under the lock.

- Session: [private session](https://claude.ai/code/session_01TiDLnssW88Fdh6cv3TtEVe), model Anthropic /
  claude-opus-5-5; [claim](https://github.com/buster14a/buster/issues/4961#issuecomment-7668509408).
- Pull request: [buster#4982](https://github.com/buster14a/buster/pull/4982), branch `claude/eloquent-ptolemy-phq1mg`.
- The task's figures came from
  [wavefront-4961-takeover-2026-12-13/9700x/m26c](../wavefront-4961-takeover-2026-12-13/9700x/m26c).

## What changed

- **Predefined macros and pools.** Reset restores the predefined macros (`macros`, `mac_fast` and `macro_def_hash`
  up to the predefine snapshot's count) and the snapshot's part of the token, parameter and literal pools. That part
  is now recorded as the 8-byte words that differ from the snapshot, and the rest densely, at a byte offset
  (`WfPreRec.arg`).
  - A predefined entry changes when its plan is cached or the macro is redefined. No musl capture changes one
    (0 of 884 captures, by a probe build in the cloud container); a new fixture group (`d_*`) does.
  - Every write to the pools is at their count or past it, so their words never differ.
- **`arr_ht`.** Rebuilt from the slots of arrays 2 and up (`WF_PRE_K_ARR`), since reset leaves only array 1 in it.
- **`defined_bloom`.** A sparse diff against the snapshot's bloom.
- **`cond_ran_du_*`.** Recorded only when `cond_ran_mask` is set, and only the rows of its set bits. No musl capture
  has it set; the `c_*` fixtures' capture has 0x2 (both by probe builds in the cloud container).
- **Dense when smaller.** A sparse list that would not be smaller than its table is written dense (syn's bloom).

## Builds

All on the 9700X with the staged clang 23.1.4, `-O3 -march=znver5` (`9700x/build.log` has the SHA-256 prefixes):

| name | buster source |
| --- | --- |
| old | `3d04d8c2`, the pull request's head before this work (M2.6c's records) |
| head | `509c44f2`: `7f340bc9` (the record report by table name) and `6409a436` (the smaller records), merged with `3d04d8c2` |
| head12 | head with `2e0e9f80` and `12c79b4b` from [buster#4992](https://github.com/buster14a/buster/pull/4992), for batch against single |

The timed production drivers are linked after `tools/wavefront/wf_pad.c` at `WF_PAD_BYTES` 0, 1040 and 2096
(`9700x/nm/` has the hot symbols of each).

## Record bytes

Musl's most used entry (176 hits):
- before: by name in `container/musl-record-before-7f340bc9.txt`, which gives 85,968 bytes as the 9700X's old
  build does;
- after: `9700x/checks/pool-head/musl.txt`.

| part | before | after |
| --- | ---: | ---: |
| `macros` | 22,080 | 11,616 |
| `mac_fast` | 3,680 | 1,936 |
| `macro_def_hash` | 3,680 | 1,936 |
| `arr_ht` | 8,192 | 0 (4 bytes of slots rebuild it) |
| `defined_bloom` | 4,096 | 2,104 (sparse) |
| `cond_ran_du_hash`, `cond_ran_du_def_mask` | 2,080 | 0 (`cond_ran_mask` is 0) |
| `pp_tok_*`, `pp_param_ids` | 782 | 0 |
| `i64` and `f64` pools | 1,161 | 793 |
| **the entry, with record headers** | **85,968 in 93 records** | **58,400 in 83 records** |

Over a whole batch:

- **musl:** the store holds 12,822,768 bytes before and 9,460,080 after. The process's RSS falls from 53.4 MB to
  49.3 to 49.5 MB; without the pool it is 39.0 to 39.2 MB.
- **`syn_headers_200`:** its entry falls from 207,776 bytes to 182,272. Its 800 macros make the bloom dense, so the
  bloom is written dense.
- **The fixtures:** the most used entry falls from 36,864 bytes to 7,344.

## Checks

| check | result |
| --- | --- |
| batch against single (`bvs.sh`), head12 | musl 0 of 1,336 and `syn_headers_200` 0 of 200 differ, in given, reverse and shuffled order |
| batch against single, head | musl 3 of 1,336 (`erff.c`, `sinl.c`, `tanl.c`, as before #4992's commits); syn 0 of 200 |
| `--bench-restore`, pooled against plain, in process | no new difference: musl's 6 are those three units in two orders, as in the plain batches; the struct diff is 6 ranges as before |
| fixtures (`tests/wavefront/preamble/check.sh`, 33 units) | counts 12,5,5; 0 differences pooled against plain; 0 of 33 batch against alone |
| `wf_gates` | ALL PASS, 9/9, on head (42.23 s) and head12 (42.20 s), ASan+UBSan included |

The pool's counts are unchanged: musl 696 restores and 124 captures, syn 198 restores and 1 capture.

`check.sh`'s batch against alone depends on the checkout's path until `12c79b4b` lands. In the cloud container's
checkout (`/home/user/buster`), `a_2.c` reads `sizeof(__FILE__)` as 112 in a batch and 56 alone, with or without the
pool and with old's binary as well: the leftover byte before a copied literal reads as a wide prefix, the fault
`12c79b4b` fixes. The 9700X's path does not trip it, and head12 passes in both places.

## Timing

Whole batches in fresh processes, `wf_bench --pair`, 31 rounds, CPU 2 (`9700x/time/`). Arms: old with the pool,
head with `--no-preamble-pool` (off), head with the pool (new).

| batch | placement | old | off | new | new/old, per-round median (quartiles) |
| --- | --- | ---: | ---: | ---: | --- |
| musl, 1,336 units | p0 | 48.626 ms | 49.275 ms | 48.447 ms | 0.9975 (0.9948 to 0.9995) |
| | p1040 | 48.930 ms | 49.264 ms | 48.381 ms | 0.9899 (0.9869 to 0.9922) |
| | p2096 | 48.849 ms | 49.497 ms | 48.453 ms | 0.9930 (0.9890 to 0.9948) |
| `syn_headers_200` | p0 | 2.221 ms | 5.838 ms | 2.154 ms | 0.9706 (0.9580 to 0.9798) |
| | p1040 | 2.246 ms | 5.936 ms | 2.169 ms | 0.9645 (0.9564 to 0.9759) |
| | p2096 | 2.200 ms | 5.921 ms | 2.150 ms | 0.9778 (0.9708 to 0.9885) |

- **musl:** the smaller records gain 0.25% to 1.0% (medians of per-round ratios). The pool against off was 0.7%
  to 1.3% faster with the old records, and is 1.6% to 2.0% faster with the new ones (48.38 to 48.45 ms against
  49.26 to 49.50 ms). The gate is 35 ms.
- **`syn_headers_200`:** the new records gain 2.2% to 3.5%; its 3.2 ms gate was already met.

## Counters

`perf stat -r 7` of one batch process on CPU 2, the p0 builds (`9700x/time/perfstat-*-p0.txt`):

| musl | old | off | new |
| --- | ---: | ---: | ---: |
| task-clock | 48.25 ms | 48.74 ms | 48.01 ms |
| page faults | 8,164 | 8,133 | 8,162 |
| cycles:u | 217.95 M | 226.30 M | 218.40 M |
| cycles:k | 49.06 M | 43.56 M | 47.43 M |
| instructions:u | 589.91 M | 680.74 M | 589.93 M |

| `syn_headers_200` | old | off | new |
| --- | ---: | ---: | ---: |
| task-clock | 2.39 ms | 5.87 ms | 2.14 ms |
| cycles:u | 9.19 M | 29.08 M | 8.51 M |
| cycles:k | 3.96 M | 3.44 M | 3.30 M |
| instructions:u | 29.30 M | 151.22 M | 28.98 M |

## Where musl's time went

Cycles by symbol over 40 runs of musl's batch, sampled every 100,003 cycles (`9700x/profile/`):

| symbol | old | new |
| --- | ---: | ---: |
| `__memmove_avx512_unaligned_erms` (user) | 6.24% (13.6 M) | 5.70% (12.4 M) |
| `wf_pre_capture_cold` (user) | 1.53% (3.3 M) | 1.79% (3.9 M) |
| `wf_pre_restore_cold` (user) | 1.04% (2.3 M) | 1.10% (2.4 M) |
| `clear_page_erms` (kernel) | 10.21% (5.0 M) | 8.56% (4.1 M) |

- **User cycles are flat.** `memmove` loses 1.2 M cycles. The capture's diffs against the snapshot add 0.6 M over
  124 captures.
- **The gain is the kernel's.** It zeroes fewer fresh store pages: 1.6 M fewer kernel cycles, 0.9 M of them in
  `clear_page_erms`.
- **Restores were not the limit.** The earlier reading was that restores streaming 86 KB from L3 or memory held
  musl's cold batch back. A third fewer record bytes saved no user cycles.
- **Most units are not restored.** Only 696 of musl's 1,336 units are; the rest compile their include blocks as
  before (444 first sights, 192 units with no leading block, and the refused blocks), and 124 blocks compile a
  second time for their capture. Restores cannot close the gap to 35 ms; that needs less header work in the units
  the pool does not reach.

## Scripts

`scripts/` holds every script run, from `~/buster-fast-bench/4961-records-claude/` on the 9700X:

- `lock.sh` takes the lock for one run, with a timeout inside it.
- `build-all.sh` builds the trees and the placements.
- `run-checks.sh` runs `poolcheck.sh`, `bvs.sh` and `wf_gates`, one lock hold each.
- `run-time.sh` runs `pair-batch.sh` and `perfstat.sh`.
- `profile.sh` records the profiles.

`bvs.sh` and `pair-batch.sh` are the takeover record's scripts with this record's directory. The fixture checks
use the pull request's own `tests/wavefront/preamble/check.sh`.
