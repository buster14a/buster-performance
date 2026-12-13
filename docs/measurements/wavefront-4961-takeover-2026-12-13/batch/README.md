# #4961: musl's one-process batch, the header replay variants

All runs are on the 9700X, under the host lock, on core 2, at buster `c288c1e9a` and then `cf7fdf3ed`. The row is
musl's 1,336 units in one process (`pair-batch3.sh musl`; `MUSL_LIST=musl.shuf` gives a shuffled order).

## Where the batch goes (`musl-bd2-*`)

- **Totals.** 48.4 ms: 217.9 M user cycles and 50.0 M kernel cycles, with 589.8 M user instructions.
- **User cycles** (`musl-bd2-user.txt`):
  - header recording, about 11.4%: `wf_hdr_rec_capture_tokens_cold`, `_dep_cold`, `_mark_local_def_cold`,
    `_merge_variant_cold`, `_dep_id_cold`, `_mac_eff_cold`;
  - replay and matching, about 10%: `wf_hdr_apply_replay_cold` 6.6%, `wf_hdr_try_match_cold` 3.5%;
  - `memmove` and `memset`, 7.8%.
- **Kernel cycles** (`musl-bd2-kernel.txt`): spin locks, page zeroing, path lookups, opens and tmpfs truncation.

## Counts (`scripts/census.patch`, `batch-census*-bd2.txt*`)

**Pool and replay.**

- The pool restored 696 units and captured 124. It saw 444 blocks for the first time, and 192 units had no block.
- The header replay recorded 1,361 variants of 242 headers, holding 1.41 M tokens, and replayed 2,514 times (1.61 M
  tokens).

**964 variants (75% of the recorded tokens) were never replayed** (`batch-census2-bd2.txt.xz`).

- First variants of a header waste 143 K tokens. Later variants waste 912 K.
- `pthread_impl.h` records 32 variants (234 K tokens) for 28 replays. `locale_impl.h` records 26 variants (202 K)
  for 8.

**Why the variants split** (`batch-census4-bd2.txt.xz`).

- A variant's dependencies are 150–200 macros, mostly musl's `__NEED_*`/`__DEFINED_*` X-macro states from
  `bits/alltypes.h`.
- A parent inlines its nested headers, so it depends on their state as well.
- Of the 2,342 failed matches, the closest candidate failed:
  - only on those atoms in 1,210 cases;
  - on them and on include guards in 161;
  - on other macros in 657.
  244 found no variant at all.
- Only 159 variants duplicate an earlier one's tokens, so the variants differ in content: which typedefs were
  already emitted.

## Recording policies, same binary, set at run time (`scripts/knobs.patch`)

Each ratio is the median of the per-round ratios to the head arm in the same run, with 15 rounds (21 for Lua,
c-testsuite and syn).

| policy | musl, given | musl, shuffled | Lua | c-testsuite | syn_headers_200 |
|---|---|---|---|---|---|
| head (32 variants, 16 nested) | 48.4 ms | 51.7 ms | 11.65 ms | 3.07 ms | 2.12 ms |
| recording off | 1.1795 | 1.1928 | | | |
| at most 1 variant per header | 0.9370 | | | | |
| at most 2 | 0.9553 | 0.9115 | | | |
| at most 3 | 0.9240 | 0.8889 | | | |
| **at most 4** | **0.9086, 0.9094, 0.9152** | **0.8839** | **0.9845** | 1.0033 | 0.9976 |
| at most 6 | 0.9125 | 0.8985 | | | |
| at most 8 | 0.9161 | 0.9043 | | | |
| no recorder at depth 1 | 0.9460 | | | | |
| at most 4, plus no recorder at depth 1 | 0.8939 | | 1.0151 | 1.0024 | 0.9925 |
| pool off | 1.0204 | | | | |

**Every arm's batch objects are identical**, hash `04b8786d337e4868` over all 1,336 objects (`scripts/objhash.sh`),
in the given and the shuffled order.

**A static estimate was wrong here.** One from the counts (tokens saved against replays lost, at guessed costs per
token) predicted the caps would lose. The arms show they win: recording and matching against up to 32 variants cost
far more than the replays they enabled.

## Kept: at most 4 variants per header (`cf7fdf3ed`)

**Checks:**

- the batch's objects are identical to head's in the given and the shuffled order;
- batch equals single for musl (0 of 1,336) and `syn_headers_200` (0 of 200) in given, reverse and shuffled order
  (`bvs-bd3-*.txt`);
- single-unit objects are identical for all 1,592 units (`fixcmp-bd3.txt`);
- `wf_gates` passes (`bd3-gates.txt`).

**Against `c288c1e9a` at three code placements** (`pb-final-*.raw`, both builds by `build-cc2.sh`). Each ratio is
the new build against the head build at the same placement:

| batch | head | new | ratio at pad 0 | pad 1,040 | pad 2,096 |
|---|---|---|---|---|---|
| musl, given | 48.2–48.3 ms | 44.3–44.4 ms | 0.919 | 0.920 | 0.917 |
| musl, shuffled | 51.9–52.1 ms | 46.1–46.9 ms | 0.887 | 0.901 | 0.886 |
| Lua | 11.67–11.77 ms | 11.44–11.48 ms | 0.982 | 0.978 | 0.974 |

**The gap that remains.** musl's batch is now 44.3 ms against its 35 ms gate.

- The structural fix is compositional replay. A parent would keep each nested include as a point to resolve at replay
  time, so its variant would stop depending on its children's macro state.
- The counts suggest it would turn most of the 1,210 near misses into replays.

## After the cap: what is left (`musl-bd3-*`, `strace-bd3.txt`)

- **Totals at `cf7fdf3ed`.** 44.3 ms: 207.4 M user cycles and 38.7 M kernel cycles. Page faults fell from 8,166 to
  3,806, because fewer variants grow the pool.
- **User cycles.** Replay is 5.9%. The rest is first-time header work: lexing, directives, defines, interning,
  declarations.
- **Kernel.** The batch makes 12,833 syscalls: 3,407 `openat` (224 failed probes), 1,694 `read`, 1,336 `write`,
  1,336 `ftruncate`, 3,176 `close`. Most are needed to read 1,336 sources and write 1,336 objects.

## More policies, same binary (`scripts/knobs2.patch`)

| policy | musl, given | musl, shuffled | Lua | c-testsuite | syn |
|---|---|---|---|---|---|
| a conditional-header child ends its parents' recordings, which are not recorded again | 0.9712 | **1.0429** | 0.9991 | 1.0012 | 1.0011 |
| the same for any child with 2 or more variants | 0.9958 | 1.0514 | **1.1570** | 0.9699 | 1.0106 |
| **unsound bound**: matching ignores `__NEED_*`/`__DEFINED_*` dependencies | 0.8245 | 0.8442 | | | |

**Reading the table.**

- Ending parents' recordings depends on the order: it wins on the given order and loses on the shuffled one, so
  both forms are refuted.
- Both policies left the objects identical.
- The unsound bound changes 1,003 of the 1,336 objects and is not a candidate. It measures what reusing parent
  variants across the `bits/alltypes.h` states could reach: about 7.6 ms of the 9.3 ms gap.
- The sound form is compositional replay. A parent keeps the conditional-header include as a point resolved at replay
  time, through a resumable continuation.

## Misses at `cf7fdf3ed` (`batch-census5-bd3.txt.xz`, `scripts/census-head.patch` on top of `census.patch`)

**Recording and replay.**

- 524 variants were recorded (458 K tokens), of which 326 were never replayed (292 K tokens).
- 2,690 replays carried 969 K tokens.
- There were 3,969 failed matches.

**What the closest candidate failed on:**

| failing dependencies | misses | tokens |
|---|---|---|
| only `__NEED_*`/`__DEFINED_*` | 2,006 | 1.24 M |
| those plus include guards | 326 | |
| only guards | 77 | |
| other macros | 1,316 | 1.58 M |
| no variant at all | 244 | |

**The "other" class's failing names, weighted by candidate tokens.**

- `_GNU_SOURCE` (686 misses, 592 K tokens) and `_BSD_SOURCE` (112 K) are real feature-test differences.
- The rest are macros a child defines, failing by whether that child was already included in the unit. That is
  the same include-order dependence as the X-macro atoms:
  - `__restrict` (572 K), `hidden` (456 K) and `__inline` from `features.h`;
  - `INT_MAX`, `PAGE_SIZE` and `NAME_MAX` from `limits.h`;
  - the socket and syscall constants.

**Conditional-header work stays live in a composed replay.** 355 of the 524 variants contain a `bits/alltypes.h`
splice: 549 events and 473 K bytes spliced.

## Kernel time by caller (`musl-bd3-kernel-children.txt`, `perf record -g`)

Of the batch's ~7 ms in the kernel:

| caller | share | detail |
|---|---|---|
| `openat` | 40% | path walks and dentry opens; source files open by absolute paths about 10 components deep |
| writing the objects | 26% | `write` 10%, `ftruncate` 6.6% |
| reading the sources | 21% | |
| page faults | 18% | mostly inside `memmove` |

## Gate rows (`m2-bd3/`, `m2-bd0p0/`, `scripts/m2table.sh` from the takeover record)

| row | `cf7fdf3ed` | `e5cdfa78c` |
|---|---|---|
| musl, one process | 43.88 ms | 48.33 ms |
| Lua, one process | 11.41 ms | 11.61 ms |
| cold `sqlite3.c` | 10.349 ms, 977 faults, kernel 4.59 M | 10.345 ms, 975 faults, kernel 4.54 M |

- The tile change did not raise page faults.
- The 4.5 M kernel-cycle row stays unmet, as before.
- Every other row is met.
