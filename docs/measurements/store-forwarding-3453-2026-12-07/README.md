# Store-to-load forwarding on Zen 5, and #3453's object reader and bind join (2026-12-07)

The evidence behind two unfinished #3453 items, `import_object_scalar` and `bind_join_records`, handed off on
2026-12-07, and a Zen 5 store-forwarding rule that both ran into. All timings are from the Ryzen 7 9700X
(`benchpress`), Release builds, under `exclusive.sh`, pinned to CPU 2 with `BUSTER_TEST_HOST_BUSY=0`.

The code is on [buster14a/buster](https://github.com/buster14a/buster)'s branch `claude/hopeful-lovelace-anjvke`:

- `ea4dbff1c` "Import: an object has one reader" (the exact reader `import_object_scalar` gone, refusals worded by
  vector passes);
- `7116f37f5` "WIP import: translate fixup targets in the batch (o8)" (= `patches/o8.patch` over `ea4dbff1c`);
- `b3c51ead8` "WIP bind: join a member's records as blocks (v5)" (= `patches/bh5.patch` plus docs, from main
  `ed4b2de1c`).

None of it is merged. The bind work is meant as its own pull request after the reader's.

## 1. Store-to-load forwarding (`stlf/`)

`stlf/stlf.c` and `stlf/stlf2.c` (built on the host with `/usr/bin/clang -O2 -march=znver5`) time a dependent
round trip: store a vector made from the last loaded value, load part of it back. `stlf/*.txt` are their outputs.

| Shape | ns a round trip |
|---|---|
| 4-byte store, 4-byte load | 0.18 |
| ymm store (or `vpmovqd` to memory), narrower load anywhere in it | 2.53 |
| zmm store (plain, or masked with every lane set), narrower load within its first cache line | 2.89 |
| zmm store, load of the same zmm | 2.89 |
| masked store with a partial mask, any load from it | 3.61 (not forwarded) |
| zmm store crossing a line (`zmm_cross8`, `zmm_cross40`), load in its **second** line | 3.61 (not forwarded) |
| zmm store crossing a line, load in its first line | 2.89 |
| ymm store crossing a line, load on either side | 2.56 |
| zmm store, then a gather of its dwords | 7.21 |
| eight 4-byte stores, then one ymm load over them | 0.72 |

In the microbenchmark a non-forwarded load waits ~3.6 ns; in real code it waits until the store commits, behind
every older store, which measured ~100 cycles. A 64-byte store that crosses a cache line forwards only its first
line's bytes. Where such a store lands in a stack frame depends on the kernel's stack randomization, so the stall
appears or disappears run to run (one source of gate spread and of the difference between two runs of one binary).

Rules drawn (drafted as a "SIMD and Zen 5" bullet in `docs/coding-style.md` in `7116f37f5`):

- Don't load back what a batch just stored with a partial mask or a gather; load from the source instead (as o8's
  `import_vector_fixups` reads each fixup's symbol index from its entry).
- A struct or column that is filled by 64-byte stores and then read in narrower pieces sits on a 64-byte boundary
  (`_Alignas(64)`, or an arena push aligned to 64).

## 2. The bind join's 1-atom loss (`bind/`)

`bind_join_records` joins a runtime member's records one at a time; the replacement `bind_join_block` copies a
member's columns as blocks and compresses out COMDAT-discarded atoms. Gate g3 (v3, `patches/bh3.patch`, against
`bb3` = main `ed4b2de1c` + `patches/bb3.patch`, the benchmark's `--discards` rows): `bind/gate-g3.txt`. Gate g4
(v4, `patches/bh4.patch`): `bind/gate-g4.txt`. Ratios are head/base, under 1 is faster, five placements each:

| Row | g3 (v3) | g4 (v4) |
|---|---|---|
| static runtime `bind_end` | 0.959-0.975 | 0.955-0.970 |
| static PIE runtime `bind_end` | 0.960-0.971 | 0.956-0.962 |
| joins discarding a group, 1-atom members | 1.82-2.21 | 1.59-1.62 |
| 2-atom members | 1.06-1.12 | 1.07-1.09 |
| 4-atom members | 0.85-0.87 | 0.82-0.86 |
| 8 | 0.77-0.78 | 0.75-0.79 |
| 16 | 0.78-0.84 | 0.75-0.81 |
| 64 | 0.74-0.78 | 0.73-0.78 |
| 256 | 0.70-0.73 | 0.70-0.72 |
| 1,024 | 0.70-0.71 | 0.70-0.71 |

Root cause of v3's 1-atom loss, found with `ls_bad_status2.stli_other` samples (`bind/evs-*`) and IBS op samples
with data addresses (`bind/evi-*`): `runtime_piece_view` copies `runtime->link` (320 bytes) into `bind_join`'s
stack `view` by five 64-byte stores. In that process `view` sat at 0x30 mod 64, so each store crossed a line, and
`bind_piece_fits`' loads of `from->atoms.alignment_log2` and `.size` (offsets 0x28, 0x38) fell in a store's second
line: not forwarded, 35.7% of v3's cycles at one address. Main has the same stall at other stack placements (27% of
its 2-atom cycles in one run). v4 makes the view `_Alignas(64)`, pushes the atom map, the marks and `taken` on
64-byte boundaries, stores them whole, and skips a batch that keeps no atom.

v4's remaining 1-atom cost (`bind/evb-bh4-1.*`, `bind/evj-bh4-1.txt`: per instruction, IBS samples, cycles from tag
to completion and from completion to retirement) is spread over `bind_join_block`'s fixed work per join (prologue,
`arena_push`, `bind_clear`, the symbol batch), about 1,144 instructions and 247 cycles a member against main's
~1,010 and 157 (`bind/evj-bb3-1.txt`). v5 (`patches/bh5.patch`, commit `b3c51ead8`) keeps the marks' first word in a
register and permutes the atom map of a piece of up to sixteen atoms instead of gathering it; **v5 is not gated.**

How many atoms do real discarding members have? `bind/groupcensus.txt` (`scripts/groupcensus.py`): this system's
libc.a has 77 members with a COMDAT group (51 `DW.ref.__gcc_personality_v0`, 26 `.stapsdt.base`), with 5 to 15
allocated sections each (45 have 7); libgcc.a and libgcc_eh.a one each, 6 and 7. No real member is a 1- or 2-atom
one, so those rows test the per-join fixed cost, not a shape the runtime has. Under #2924's rule the vector path still
has to be at least as fast at every size the benchmark has, or the rows' reach has to be argued on the issue.

Next steps: gate v5 (`mkb.sh bh5 ed4b2de1c bh5.patch`) against both `bb3` and `bb4` = main + benchmark + only the
aligned view (`patches/bb4-view.patch` on top of `bb3.patch`), which gives main the same alignment fix and so is the
fair base; profile again if 1 or 2 atoms still lose.

## 3. The object reader (`obj/`)

`import_object` reads an object with its vector passes only; the exact reader is gone. Gates (`scripts/gate3.sh`,
`scripts/gatesum.py`), head/base, five placements of `import_benchmark.c`, three rounds:

| Row | g7 (o7) | g8 (o8) | g9 (o9 = o8 + noinline pass) | g10 (o8 against ob2) |
|---|---|---|---|---|
| program, 64 objects | 1.032-1.040 | 1.019-1.028 | 1.009-1.026 | 0.984-1.012 |
| function sections | 1.017-1.029 | 1.030-1.033 | 1.021-1.035 | 1.021-1.032 |
| many sections | 1.042-1.135 | 1.028-1.049 | 1.021-1.055 | 1.021-1.038 |
| runtime objects | 0.947-0.964 | 0.946-0.955 | 0.946-0.971 | 0.990-1.008 |
| static runtime objects | 0.964-0.979 | 0.957-0.976 | 0.962-0.980 | 1.002-1.019 |
| runtime_import_static, end to end | 1.022-1.036 | 1.003-1.015 | | 0.998-1.022 |

`ob` is main `ed4b2de1c`. Its benchmark times the vector path and the exact path in alternate runs, while the head's
benchmark (`ea4dbff1c` changes `import_benchmark.c`) times `import_object` alone. In the profiled runs
(`obj/ev4-*.out`; samples per case and function in `obj/ev4-*.segs`) o8's cycles a record were 0.99 of main's on the
program row, 1.01 on function sections and 1.04 on many sections, and in the gate logs o8's instructions a record
are 0.99, 1.018 and 1.024 of main's. So part of g8's loss on the first two rows may be the benchmark loop rather
than the reader; many sections loses either way.

Gate g10 (`obj/gate-g10.txt`; o8 against `ob2` = main with `patches/ob2.patch`, which times the vector path alone, so
both sides time the same loop) answers that. The program row is at parity (0.984-1.012) and the small-object rows
lose their apparent win (runtime objects 0.990-1.008, static runtime objects 1.002-1.019): g8's gains there were main's
alternating loop. Function sections (1.021-1.032) and many sections (1.021-1.038) still lose at every placement, as
does the static end-to-end row at most (up to 1.022; static PIE 1.005-1.016). So o8 is not yet at parity: the loss is
the reader's, on objects with many sections and relocations, not the benchmark's.

What o8 changed (`patches/o8.patch`, over `ea4dbff1c`; `patches/o7.patch` is the previous try): o7's profile (`obj/ev3-o7-cycles.lines`,
`--units 2048`) had the targets' translation (`imported[columns.target[f]]`, loading indices a batch had just
stored) on top, then the 64-kind GOT compare. o8 translates in the batch from the records' `r_info`, flags a GOT kind
with one OR of the batch's table entries, and drops `room`. o9 (`patches/o9-noinline.patch`) also keeps
`import_vector_relocation_entries` out of line, to avoid ~9 spills a batch from inlining into `import_object`; it did
not help.

Next steps: g10 still loses on the function-section and many-section rows, so the next cuts are a full-batch main loop
split from the tail, a pointer-bumped record cursor, and GOT lanes handled by a cold call inside the batch; gate each
against `ob2` (`gate3.sh`, `gatesum.py DIR ob2 HEAD`), not against main's alternating benchmark. ASan passed for o8 (the eight linker tests); MSan, `BUSTER_HOST_ARCH=vector` Release and
`check-call-graph` are still to run before a pull request.

## Scripts (`scripts/`)

Copies of what ran on benchpress in `~/buster-fast-bench/3453-index-claude-fable/`: `mko.sh` (reader builds and
four placements), `mkb.sh` (bind builds), `gate3.sh`/`gatesum.py` (reader gates), `gateb.sh`/`gbsum.py` (bind
gates), `ev3.sh`, `ev4.sh` with `segfuncs.py` and `linefuncs.py` (reader profiles), `evb.sh` (bind cycles profile),
`evs.sh` (STLI samples), `evf.sh` (L2 fills, which misled: the stalled loads hit L1), `evi.sh` (IBS with data
addresses, event `ibs_op/cnt_ctl=1/` without `u`), `evj.sh`/`evj.py` (IBS op latencies per instruction),
`groupcensus.py`.
