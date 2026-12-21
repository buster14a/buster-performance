# K-RA: fan-out weights, reload cache, slot webs and the two-address tie (buster#5680)

Record for [buster#5680](https://github.com/buster14a/buster/issues/5680) (part of #5520, input to #5620's item 3,
the `luaV_execute` quality gate). The issue proposed three mechanisms for the gap between B2's `K-RA` (Arm B, on
`main`) and per-block Belady (Arm A) on `luaV_execute`: fan-out-scaled weights, an intra-block reload cache, and
slot webs. All three were measured. None of them is the gap's cause: **2,923 of `luaV_execute`'s 12,886 physical ops
were the copies in front of two-address ops**, because a two-address result never got its dying first operand's
register. A tie in the linear scan removes 2,805 of them; it is the change in the PR
([buster#5781](https://github.com/buster14a/buster/pull/5781), commit `68a84d5c4`).

- Base: `buster14a/buster@e5323c4bb` (`main` on 2026-12-21). Head: `68a84d5c4` (arm `v8` below; its tree is
  byte-identical to what was timed).
- Inputs (`inputs.sha256`): `sqlite3.wfir` and `lvm.wfir` dumped by `wf_opt_b1_test --dump-bin` at base from the
  9700X corpus' `sqlite3.c` and Lua 5.4.8's `lvm.c` (lua.org tarball, SHA-256 `4f18ddae…629ae`) with `wf_gates`'
  flags; `raddbg.wfir` copied from another session's B1 dump on benchpress. Base reproduces the B2 record's
  (`wavefront-opt-b2-5523-2026-12-20`) Arm B rows exactly on `lvm.wfir`, `luaV_execute` and `raddbg.wfir`
  (`pmops` 12,886 / 757,168, `w_mops` 13,906,518 / 2,012,333,412).
- Quality counts come from `wf_opt_b2_test --dump X --verify [--only-fn F]` (deterministic; the container's and the
  9700X's agree to the op, `9700x/logs/verify.log`). Every arm passed the certificate check on all 5,935 functions,
  and ASan+UBSan+LSan on `lvm.wfir` and `sqlite3.wfir`.
- Timing: the 9700X under `exclusive.sh`, one hold a workload, `9700x/scripts/run_wl.py` (the cold-K-RA record's
  script, `wavefront-opt-b2-5620-cold-kra-2026-12-20`, with only `--bdir` and the arm names added): Clang 23.1.4
  `-O3 -march=znver5`, `wf_pad.o` placements 0 / 512 / 1024 B, rounds interleaved, zero multiplexing, isolated
  `K-RA = (all - match) / iters`, median per placement then across placements.

## Where the copies came from

`luaV_execute`'s physical ops by kind (`census/census_base.txt`, `census/census_tie.txt`, from the certificates):

| | base | tie |
| --- | ---: | ---: |
| normal | 6,189 | 6,189 |
| two-address ops | 2,913 | 2,913 |
| **copies before them (`copy_rr`)** | **2,923** | **118** |
| reloads / spill stores | 486 / 91 | 486 / 91 |
| calls, remat, other | 284 | 284 |

Two-address ops are 31% of `luaV_execute`'s vmops (Lua's handlers decode `i` with shift-and-mask chains) against
4.4% of SQLite's, which is why the gap showed there. The cause is the interval convention: a use and a def at one
op share a position, and a lane frees only once its value's end is strictly below the new start, so the result
could never take the register of a first operand dying at the op. The tie gives the result that lane when the
operand's interval ends at the op, the op is not its block's last (a live-out or phi-argument extension ends an
interval at the block's end, the last op's position), and the lane suits the result's hazards. An operand whose
interval ends at `s` still holds its lane unless evicted, which clears its `val_reg`, so no other check is needed.

Quality, base -> tie (`census/quality_table.txt`; `fo_w_*` is the same weighting scaled by fan-out frequency, below):

| | `pmops` | `edge` | spills st / ld / fold | `w_mops` | `w_spills` | `w_edge` | `fo_w_mops` | `fo_w_spills` |
| --- | ---: | ---: | --- | ---: | ---: | ---: | ---: | ---: |
| `luaV_execute` Arm A (B2 record) | 9,744 | 986 | 321 / 342 / 5 | 10,512,440 | 470,040 | 808,301 | | |
| `luaV_execute` base | 12,886 | 781 | 334 / 630 / 7 | 13,906,518 | 1,005,580 | 863,810 | 177,685 | 12,769 |
| `luaV_execute` tie | **10,081** | 789 | 334 / 630 / 7 | **11,114,018** | 1,005,580 | 871,810 | **142,742** | 12,769 |
| `lvm.wfir` base | 15,557 | 855 | 341 / 677 / 11 | 13,925,693 | 1,005,715 | 864,771 | 196,365 | 12,904 |
| `lvm.wfir` tie | 12,520 | 866 | 341 / 677 / 11 | 11,131,254 | 1,005,715 | 872,675 | 159,529 | 12,904 |
| `sqlite3VdbeExec` base | 10,326 | 3,383 | 945 / 3,120 / 37 | 2,436,347 | 496,329 | 346,706 | 26,730 | 5,601 |
| `sqlite3VdbeExec` tie | 9,981 | 3,383 | 945 / 3,120 / 37 | 2,377,700 | 496,329 | 346,706 | 26,165 | 5,601 |
| `yy_reduce` base / tie | 7,562 / 6,881 | 21 / 22 | 2 / 4 / 0 | 7,809 / 7,093 | 6 / 6 | 31 / 32 | | |
| `sqlite3.wfir` base | 236,754 | 17,253 | 5,925 / 18,704 / 649 | 9,896,614 | 1,122,062 | 932,101 | 5,189,219 | 404,635 |
| `sqlite3.wfir` tie | **229,029** | 17,251 | 5,921 / 18,702 / 647 | **9,676,393** | 1,122,020 | 944,038 | 5,072,286 | 404,613 |
| `raddbg.wfir` base | 757,168 | 33,049 | 14,218 / 21,869 / 2,787 | 2,012,333,412 | 89,385,261 | 61,406,681 | 1,201,148,070 | 76,155,038 |
| `raddbg.wfir` tie | **733,474** | 33,027 | 14,241 / 21,971 / 2,693 | 1,993,156,972 | 89,411,693 | 61,784,070 | 1,187,557,258 | 76,181,786 |

`luaV_execute`'s `w_mops` goes from 1.323x Arm A's to **1.057x**, `pmops` from 1.32x to 1.035x. `sqlite3.wfir`'s
`w_mops` is now below Arm A's (9,826,096). The remaining `luaV_execute` gap is its reloads (630 against Arm A's
342), which need split intervals (#5620's lifetime holes). Two-address GPR results left untied (`wf_opt_b2_test`
instrumented, patch not kept, one allocation per function): `lvm.wfir` 101 whose operand lives on, 12 whose lane the
result's hazards exclude and 11 whose operand is spilled, against 3,034 tied; `sqlite3.wfir` 1,191 / 310 / 394
against 7,693 tied.

## Compile cost of the tie (9700X)

The check runs on every value the linear scan allocates, inside a loop that already spills, so where it is
written decides what it costs. Arms tried (`patches/arms/`, each a diff of `c_wavefront_opt_b2_soa.c` against
base; all except `v5` give the same output, `v6`/`v7` slightly less of it), `K-RA` cycles against base:

| arm | how the tie is found | sqlite3 steady | sqlite3 cold | `sqlite3VdbeExec` | `luaV_execute` | `lvm.wfir` | `raddbg.wfir` |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| head | `val_tie[]` written by both interval builders, bitset of block-last ops | +2.47% | +3.04% | -0.34% | -1.97% | -0.06% | +2.47% |
| lean | head without the phi test and `gpr_val` recheck | +3.72% | | +0.81% | | | |
| v3 | 16-wide gather pre-pass over the sorted values into `sorted_t[]` | +6.38% | +7.51% | +1.95% | +3.31% | +5.12% | +5.85% |
| v4 | defining vmop read from `s = 2k + 2` in the loop, bitset | +2.89% | +3.14% | +1.02% | -3.52% | -2.30% | +2.64% |
| v5 | v4's check computed and thrown away (cost of the check alone) | +3.75% | +3.70% | +1.25% | +1.99% | +2.88% | +2.35% |
| v6 | gather scan of vmop heads marks `val_pref` | +4.81% | +4.55% | +1.38% | +2.68% | +4.45% | +2.53% |
| v7 | opcode table gates an outlined `preserve_most` check | +4.27% | +4.19% | +2.75% | +4.58% | +4.68% | +4.70% |
| **v8** | **v4 without the bitset: block-last test from `inst_bb` inside the rare branch** | **+1.67%** | **+2.29%** | **+0.78%** | **-2.02%** | **-1.58%** | **-0.54%** |
| v9 | v8 gated by the opcode table first | +2.78% | +2.59% | +0.95% | -2.09% | -0.70% | +0.47% |

`v5` shows the check itself is the cost and the tie's outcome saves time (fewer ops to emit): the added live
pointers make the compiler spill more of the loop's state on every value (`wf_b2_soa_ra_alloc` has 92 stack
references at base, 105 in `v4` and 100 in `v8`, counted in the container's `-march=native` builds), and the per-function block-last bitset loop reloaded its `out->` arrays on
every block (0.7 M instructions on `sqlite3.wfir`). `v8` is the PR. Same binaries in different holds moved by up to
0.9% (head's sqlite3 steady read +2.47% and +3.35%), so the single-hold rows carry about that much noise; the
confirmation run below interleaves base, head and `v8` in the same holds.

`v8`, all rows (`9700x/9700x_kra_by_arm.txt`, `9700x/logs/wl_v8_*.log`):

| workload | stage | base cycles | `v8` cycles | | insns base -> `v8` | bmiss base -> `v8` | placements |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| `sqlite3.wfir` steady (10 iters) | K-RA | 22.402 M | 22.775 M | +1.67% | 49.79 -> 51.73 M | 358.9 -> 375.3 K | +1.64 / +1.77 / +1.53% |
| `sqlite3.wfir` cold (1 iter, 11 rounds) | K-RA | 23.166 M | 23.695 M | +2.29% | 49.79 -> 51.73 M | 362.2 -> 379.6 K | +2.57 / +2.76 / +1.21% |
| `sqlite3VdbeExec` (150 iters) | K-RA | 2.114 M | 2.130 M | +0.78% | 4.86 -> 4.93 M | 35.6 -> 36.8 K | +0.78 / +0.44 / +2.05% |
| `luaV_execute` (150 iters) | K-RA | 0.712 M | 0.698 M | -2.02% | 2.47 -> 2.61 M | 0.8 -> 1.0 K | -1.96 / -2.07 / -1.89% |
| `lvm.wfir` (100 iters) | K-RA | 0.856 M | 0.842 M | -1.58% | 2.91 -> 3.08 M | 1.6 -> 2.0 K | -1.95 / -1.41 / -1.38% |
| `raddbg.wfir` (5 iters) | K-RA | 65.515 M | 65.163 M | -0.54% | 154.38 -> 161.21 M | 649.3 -> 672.0 K | -0.93 / -0.53 / +0.55% |

Confirmation, base, head and `v8` interleaved in the same holds (7 rounds; cold 11; `9700x/logs/wlc_*.log`):

| workload | K-RA base | head | `v8` | `v8` placements | whole B2, `v8` |
| --- | ---: | ---: | ---: | --- | ---: |
| `sqlite3.wfir` steady | 22.322 M | +3.18% | **+1.78%** | +1.78 / +1.36 / +1.91% | +0.77% |
| `sqlite3.wfir` cold | 23.256 M | +2.79% | **+1.22%** | +1.70 / +1.22 / -0.06% | +0.46% |
| `raddbg.wfir` | 65.290 M | +2.16% | **-0.59%** | +0.28 / -0.68 / -0.68% | +0.06% |
| `luaV_execute` | 0.713 M | -1.89% | **-2.32%** | -2.35 / -1.91 / -2.37% | |

Against #5620's `K-RA <= 16.5 M` target on `sqlite3.wfir` the tie adds about 0.4 M of the 6 M to go; it also hands
the encoder (B4) 3.3% fewer ops on SQLite and 21.8% fewer on `luaV_execute`, which this record does not price.

## Point 1: fan-out-scaled weights (measured; not paying)

The issue assumed `luaV_execute`'s blocks have depth 1. K-RA's weights use the verifier's natural-loop depth
(`wf_b2_compute_exact_loop_depth`), not the IR's `loop_depth`: the `startfunc`, `returning` and dispatch loops nest,
so 887 of the 949 blocks are at depth 3 and weigh 1,000 an occurrence (`census/cfg_census.txt`). The dispatch is
block 93: the loop header and an 83-way indirect jump at once (143 phis, 78 back edges). `sqlite3VdbeExec`'s is a
186-way switch (block 13) whose arms rejoin at blocks 17 and 29 (156 and 105 predecessors).

Frequency (`wf_b2_fanout_rel`, in the PR's scorer): a block runs as often as its immediate dominator, except a child
of a multiway branch, which runs the sum of its forward in-edges (an edge out of an F-way branch carrying 1/F),
capped at the dominator's. A first version summed every forward edge at prob 1 and inflated at each two-way branch
(the 887 handler blocks summed to 91 block-runs a turn); the dominator rule gives 11.8 for `luaV_execute`'s handlers
and 22.4 for `sqlite3VdbeExec`'s 1,334 depth-2 blocks (from 410).

Eviction with the scaled weights (`patches/fanout-eviction-experiment.patch`, `WF_FO_OFF` switches it off at run
time and then reproduces base exactly; weights kept in units of 1/16 so a function without a multiway branch makes
the same choices; `V2` drops the use-count term so every occurrence weighs its frequency):

| | `luaV_execute` | `sqlite3VdbeExec` `w_spills` / `fo_w_spills` | `sqlite3.wfir` `w_spills` / `fo_w_spills` | `raddbg.wfir` `w_spills` / `fo_w_spills` |
| --- | --- | --- | --- | --- |
| base | 334 / 630 spills | 496,329 / 5,601 | 1,122,062 / 404,635 | 89,385,261 / 76,155,038 |
| fan-out weights | **identical output** | 655,291 / 6,385 | 1,286,729 (+14.7%) / 405,199 (+0.14%) | 93,135,535 (+4.2%) / 76,036,571 (-0.16%) |
| fan-out weights, V2 | identical output | 650,933 / 6,510 | 1,280,876 / 405,806 | 91,670,009 / 74,705,721 (-1.9%) |

In `luaV_execute` the competitors are the dispatch header's live phis, full weight at the header, against handler
temporaries of a few hundred units, and scaling the handlers by 1/83 flips no comparison. Elsewhere the scaled
weights are neutral under their own metric and worse under the depth one. Eviction keeps its weights; the scorer
prints both (`fo_w_*`), as the issue asked.

## Point 2: reload cache (census; small)

Body reloads whose value a GPR still holds within the block, register state simulated from the certificates with
calls clobbering the caller-saved set (`tools/kra_census.c`, on the tie build):

| | reloads | value in the reload's own register | in another GPR | share of `w_mops` |
| --- | ---: | ---: | ---: | ---: |
| `luaV_execute` | 486 | 76 | 11 | 0.76% |
| `sqlite3VdbeExec` | 941 | 153 | 24 | 1.1% |
| `sqlite3.wfir` | 14,060 | 944 | 366 | 0.42% |
| `raddbg.wfir` | 15,756 | 1,188 | 347 | 0.09% |

An upper bound: a cache would also have to know a register is unchanged, and it adds state to the emit loop, the
hottest part of K-RA (10.8% of B2's instructions). Not built here; it belongs with #5620's intra-block cache.

## Point 3: slot webs (census; `color_spills` does not do them)

`wf_b2_soa_color_spills` is an interval first-fit with no phi affinity, so a spilled phi and its spilled argument
take two slots and the edge moves one to the other through a register. Edge moves by source and destination
(`census/census_tie.txt`):

| | edge ops | slot -> slot pairs (reload + store) | reg -> slot | slot -> reg | reg -> reg | slot pairs' share of `w_mops` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `luaV_execute` | 789 | 72 | 171 | 72 | 394 | about 1.5% |
| `sqlite3VdbeExec` | 3,383 | 334 | 313 | 1,845 | 520 | about 1.1% |
| `sqlite3.wfir` | 17,251 | 1,041 | 2,488 | 3,601 | 8,333 | about 0.56% |
| `raddbg.wfir` | 33,027 | 1,826 | 5,946 | 3,554 | 18,117 | about 0.72% |

Webs could remove at most the slot pairs, where the phi's and the argument's intervals do not overlap. Not built
here; the larger edge cost is `sqlite3VdbeExec`'s 1,845 slot -> reg reloads, which webs do not touch.

## Reproducing

```sh
# quality (any AVX-512 x86-64 host), from a buster checkout at 68a84d5c4:
clang -std=c17 -O3 -march=native -fno-strict-aliasing -Isrc -Itools/wavefront tools/wavefront/wf_opt_b2_test.c -o b2
./b2 --dump lvm.wfir --verify --only-fn luaV_execute
# censuses: tools/*.c include tools/wavefront/wf_opt_b2_test.c with main renamed; build them like b2
# timing: 9700x/scripts/queue.sh (build, verify, six workloads) and queue_arm.sh ARM REF for each arm's tree
```

Files: `census/` (CFG, op-kind, reload and edge censuses, quality table, point 1's runs), `tools/` (the census
programs), `patches/` (point 1's experiment and every arm), `9700x/` (scripts, logs, CSVs, per-arm summary, two
instruction/cycle profiles by symbol).

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnvKFyAK98sSVFV6zQA)
Model: Anthropic / claude-opus-5-5
