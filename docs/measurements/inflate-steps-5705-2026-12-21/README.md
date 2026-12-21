# `inflate.c`'s step table ([buster#5705](https://github.com/buster14a/buster/issues/5705)), Ryzen 7 9700X, 21 December 2026

The gate and the working record of [buster#5729](https://github.com/buster14a/buster/pull/5729): `inflate.c`'s fast
loop taking steps of a table (an entry is one or two literals, or a whole short match, taken without a branch on
which) instead of a symbol at a time. The [census](../inflate-census-2026-12-21/README.md) measured what the old loop
cost and predicted what this design would give; this record measures it, with the variants tried on the way.

Every run was on benchpress under the exclusive lock, one hold a script (`scripts/hold.sh`), on the census's inputs
(its `scripts/prep.sh`; `sqlite`, `self` and `tools`, their debug sections uncompressed, `none`, or zlib-compressed,
`zl`, and SQLite compiled by `gcc -gz`).

## Findings

- **A one-lane link of zlib-compressed inputs is 1.46× and 1.56× faster:** Buster's own objects 26.06 → 17.79 ms,
  SQLite's shell 7.94 → 5.08 ms. The user cycles saved (45.9 M and 15.7 M) are the decoder's own saving
  (44.8 M and 15.6 M measured alone). Links of uncompressed inputs are unchanged (7.99 against 8.00 ms, 2.03 against
  2.04), and every arm of an input writes the same bytes.
- **With default lanes:** 8.213 → 7.021 ms (Buster's objects, 6 lanes) and 4.872 → 3.715 ms (SQLite's shell,
  2 lanes).
- **The decoder alone runs 1.80–2.08× main's:** 1,080–1,742 MB/s of output against 600–838, 3.15–5.12 cycles a
  byte against 6.58–9.23, 2.8–3.9× zlib 1.3.2.
- **The branch misses are gone:** 0.044–0.069 a symbol against 0.38–0.49. Instructions fell only 10–17% a byte:
  the gain is the misses.
- **The census's model was optimistic.** It predicted 2.1–2.5× for the decoder and 1.6× and 1.8× for the two links.
  The loop is bound by its chain from one step to the next (a shift, a mask and the byte table's load, about
  7 cycles by those instructions' latencies) and by loads that wait for the stores before them, not by its
  instruction count; and the step table's build, which the model didn't price, is 6% of the new decoder's cycles
  (13% with the codes' own tables, which were 4%).
- **Costs:** the step table's build adds about 10,900 cycles to a dynamic block's 12,600. Streams under 4 KiB cost
  up to 14% more each (29,300 → 33,400 cycles on Buster's objects); they are 0.3–4% of an input's decoding.

## The change

`InflateCodes` holds a block's two codes and, by the next 12 bits of the stream, `taken` (a byte: the bits a whole
step takes, 0 for no step) and `steps` (the code bits before a distance's extra bits, the bytes the step writes, and
its value: the literals' bytes or the distance's base). A step is one literal, two literals whose codes fit the
12 bits, or a match whose length code, extra bits and distance code fit them, that is at most 32 bytes long and no
closer than it is long. `inflate_steps` builds the table 16 entries at a time: the first symbol by a 64-byte load of
the literal/length code's table, the second by one gather over both codes' tables.

A turn of the fast loop reads `taken` and `steps` at the index, shifts the buffer, computes the next index and
refills; then it writes the step's bytes by one masked 32-byte load and one masked store of exactly the step's
bytes, a match's from the output and literals from the table's entry. Nothing branches on what the step is. A step
of 0 bits leaves the loop for one symbol through the codes' own 11-bit tables (`inflate_decode_long` past them), as
before. `inflate_copy`, which the symbols outside the steps and the careful loop use, copies a match of up to 32
bytes that is no closer than it is long by the same masked load and store.

## The gate: links, main against the change

Base is main `3bb0f10361d1899cc1a204ec620b23a5afba0215`; head is `scripts/head.patch` (the pull request's `inflate.c`
and `inflate_test.c`) applied to it. Both were built by `./build.sh --config Release` in one tree with the 9700X
job's toolchain (`scripts/build-arms.sh`; `results/build-*.txt` has the executables' SHA-256; base's is the
census's own executable, bit for bit). The head's `test-inflate` there: 88,825 checks, 0 failures
(`results/test-head.log`).

`link-foreign` with the census's command lines (its `results/link-*.args`), each arm over its own last output on
tmpfs, the four arms taking turns (`scripts/link.sh`). All four arms of an input write the same bytes
(`results/link-*.log`: one SHA-256 an input).

One lane (`--lanes 1`, CPU 2), medians of 21 links under `perf stat` (`scripts/links.sh results`):

| Input | Arm | Task time, ms | User cycles | Kernel cycles | User instructions | User branch misses |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| `self` | base, `none` | 7.99 | 29,759,816 | 14,472,477 | 65,322,199 | 227,693 |
| `self` | head, `none` | 8.00 | 29,797,926 | 14,483,690 | 65,331,843 | 227,359 |
| `self` | base, `zl` | 26.06 | 129,249,512 | 15,323,417 | 300,882,440 | 1,759,207 |
| `self` | head, `zl` | 17.79 | 83,386,763 | 15,274,399 | 273,118,610 | 425,755 |
| `sqlite` | base, `none` | 2.03 | 6,036,640 | 5,148,035 | 11,087,715 | 48,111 |
| `sqlite` | head, `none` | 2.04 | 6,041,931 | 5,188,842 | 11,096,061 | 47,902 |
| `sqlite` | base, `zl` | 7.94 | 38,753,056 | 5,143,834 | 88,723,522 | 556,271 |
| `sqlite` | head, `zl` | 5.08 | 23,064,762 | 5,091,079 | 75,391,776 | 104,494 |

What compression adds to a link: 18.07 → 9.79 ms on `self`, 5.91 → 3.04 ms on `sqlite`.

Default lanes, every CPU, `link-foreign --time`'s own wall time, medians of 15 (`scripts/wall.sh`,
`results/wall-all.txt`):

| Input | base, `none` | head, `none` | base, `zl` | head, `zl` |
| --- | ---: | ---: | ---: | ---: |
| `self` | 4.604 ms, 8 lanes | 4.636 ms, 8 lanes | 8.213 ms, 6 lanes | 7.021 ms, 6 lanes |
| `sqlite` | 1.479 ms, 3 lanes | 1.455 ms, 3 lanes | 4.872 ms, 2 lanes | 3.715 ms, 2 lanes |

`results/link-*-all.tsv` has the default-lane links' counts under `perf stat` (its task time there is every lane's,
not the wall's).

## The decoder alone

`scripts/census.c` is the census's tool with three additions: a `builds+steps` row (a block's three table builds and
its step table), and the `splits` and `back` lines below. It includes a variant's `inflate.c` as the linker's units
do, checks every stream's output against zlib's `uncompress` and its own decoder byte for byte, and times
`inflate_zlib` and `uncompress` taking turns. `scripts/ab.sh` builds a census for each variant by one line and runs
them as whole processes taking turns, 3 turns of 11 rounds, CPU 2; `scripts/table.sh` takes the medians.

Main's `inflate.c` (`base`) against the pull request's (`head`, SHA-256 `2ba7a7d2…2f59db3`), `results/ab7-*`:

| Group | Decoder | MB/s out | Cycles a byte | Instructions a byte | Cycles a symbol | Misses a symbol | Cycles |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite/zl` | base | 617 | 8.97 | 21.22 | 26.5 | 0.407 | 32.80 M |
| `sqlite/zl` | head | 1,169 | 4.71 | 17.92 | 13.9 | 0.044 | 17.23 M |
| `sqlite/zl` | zlib 1.3.2 | 390 | 14.17 | 22.08 | 41.8 | 0.973 | 51.84 M |
| `sqlite/gcc-gz` | base | 838 | 6.58 | 15.46 | 27.6 | 0.494 | 33.10 M |
| `sqlite/gcc-gz` | head | 1,742 | 3.15 | 12.80 | 13.2 | 0.069 | 15.86 M |
| `sqlite/gcc-gz` | zlib 1.3.2 | 450 | 12.30 | 18.85 | 51.5 | 1.319 | 61.85 M |
| `self/zl` | base | 652 | 8.49 | 20.16 | 24.8 | 0.381 | 99.24 M |
| `self/zl` | head | 1,187 | 4.66 | 18.14 | 13.6 | 0.050 | 54.44 M |
| `self/zl` | zlib 1.3.2 | 390 | 14.20 | 21.91 | 41.4 | 0.979 | 165.94 M |
| `tools/zl` | base | 600 | 9.23 | 22.08 | 26.4 | 0.403 | 248.53 M |
| `tools/zl` | head | 1,080 | 5.12 | 19.33 | 14.7 | 0.052 | 137.92 M |
| `tools/zl` | zlib 1.3.2 | 379 | 14.60 | 22.74 | 41.8 | 0.979 | 393.09 M |

Head over base: 1.89×, 2.08×, 1.82× and 1.80×. Base read 1–2% slower in the census and in the holds `ab1` to `ab4`
(593–827 MB/s, the same source and build line), against which head is 1.82–2.11×.

A dynamic block's tables (`time … all` rows): the codes' three builds 12,400–12,700 cycles (unchanged), with the
step table 23,100–23,500 cycles and 56,900–61,500 instructions.

By the size of a stream's output (`scripts/classes.sh ab7 base head`), cycles a byte, and a stream's cycles under
4 KiB:

| Group | Under 4 KiB, a stream | 4–64 KiB | 64 KiB–1 MiB | 1 MiB and up |
| --- | --- | --- | --- | --- |
| `sqlite/zl` | 26,555 → 26,292 | 8.02 → 7.04 | 8.99 → 4.60 | none |
| `sqlite/gcc-gz` | 19,820 → 18,926 | 7.73 → 4.50 | 7.40 → 3.47 | 5.98 → 2.89 |
| `self/zl` | 29,321 → 33,427 | 8.13 → 5.80 | 8.62 → 4.63 | 8.36 → 4.34 |
| `tools/zl` | 27,841 → 29,519 | 9.72 → 6.22 | 9.05 → 4.66 | 8.29 → 4.16 |

## How the loop got here

Each variant against main's `inflate.c` (`base`) or the variant before it, `self/zl` and `sqlite/gcc-gz`, MB/s of
output (`results/ab1-*` to `ab6-*`; `scripts/table.sh abN VARIANT...` gives every group):

| Hold | Variant | What | `self/zl` | Cycles a byte | Misses a symbol | `sqlite/gcc-gz` |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| `ab1` | `base` | main | 644 | 8.59 | 0.383 | 827 |
| `ab1` | `masked` | steps of one 32-bit entry; a step's bytes by a masked load and store, an empty load at the output's place for literals | 867 | 6.38 | 0.060 | 1,332 |
| `ab2` | `quiet` | literals loaded from a place nothing stores to | 1,066 | 5.19 | 0.060 | 1,550 |
| `ab2` | `quiet16` | 16-byte loads and stores, matches to 16 bytes | 1,064 | 5.20 | 0.061 | 1,473 |
| `ab3` | `lean` | fewer instructions a step, the entry's fields packed for it | 981 | 5.64 | 0.059 | 1,426 |
| `ab4` | `soa` | the bits a step takes in a byte table of their own | 1,159 | 4.77 | 0.059 | 1,699 |
| `ab5` | `copy` | `inflate_copy`'s short matches by a masked load and store | 1,186 | 4.66 | 0.050 | 1,742 |
| `ab5` | `pair` | two steps a refill | 1,094 | 5.05 | 0.049 | 1,588 |
| `ab6` | `copy13` | a 13-bit step table | 1,130 | 4.89 | 0.039 | 1,650 |

`copy` is the pull request's loop. What each step showed:

- **A select between pointers became a branch.** The first version chose a step's source (the output or a zeroed
  buffer) and its store's target with conditional expressions and copied 32 bytes plainly; clang compiled the
  selects to branches and removed the store to the dead target. Masked loads and stores keep the step branch-free
  (`masked`).
- **A literal step's empty load at the output's place waits for the stores before it.** In `masked` 63% of the
  loop's samples were at the masked load and `ls_bad_status2.stli_other` (store-to-load conflicts) counted 118 M
  against main's 10 M over the same 31 rounds (`results/profile-*.txt`, `scripts/profile.sh`). Loading a literal
  step's bytes from a place nothing stores to (in the end the table's own entry) took the count to 43 M and the
  decoder from 867 to
  1,066 MB/s (`quiet`; the count is `soa`'s, whose loads are the same).
- **The loop is bound by its chain, not its instructions.** `lean` runs 15% fewer instructions a byte than `quiet`
  (19.63 against 23.21) and is 8% slower: packing the entry put an `and` and a `shl` on the path from one step's
  index to the next. `soa` takes the opposite side: a byte table of the bits a step takes makes the chain a shift,
  a mask and a byte load, and is 9% faster than `quiet` with the other fields in a table off the chain.
- **Two steps a refill is slower** (`pair`, 0.92 of `copy`): fewer instructions (17.06 against 18.14 a byte), a
  longer chain.
- **16-byte loads and stores are no faster than 32-byte ones** and split more matches (`quiet16`).
- **A larger table doesn't pay.** With 13 bits, 41,448 more of `self/zl`'s matches are steps and misses fall from
  0.050 to 0.039 a symbol, but the table's build costs 11,150 cycles a block more (3.43 M on `self/zl`), against
  0.73 M the loop saves: about 18 cycles for each exit avoided.

## What is left in the loop

`results/splits.tsv` (`scripts/splits.sh`): why a match is no step, and how far matches reach back.

| Group | Matches | No step | Longer than 32 | Codes past 12 bits | Of those, 13 bits | Closer than long | Reaching back 1–31 bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite/zl` | 459,396 | 26,964 | 2,897 | 23,275 | 9,123 | 792 | 125,316 |
| `sqlite/gcc-gz` | 482,010 | 41,156 | 10,032 | 28,248 | 14,601 | 2,876 | 65,639 |
| `self/zl` | 1,339,420 | 112,024 | 16,236 | 93,175 | 41,448 | 2,613 | 385,894 |
| `tools/zl` | 3,342,334 | 224,590 | 24,547 | 194,076 | 82,169 | 5,967 | 967,546 |

- **Exits.** 6–9% of matches leave the loop, 69–86% of them because their codes are past 12 bits. By `copy13`'s
  arithmetic an exit costs about 18 cycles, so all of `self/zl`'s 112,024 are about 2 M of its 54.5 M cycles (4%).
- **The step table's build:** 10,900 cycles a block, 3.37 M of `self/zl`'s 54.5 M (6%): 256 turns of 16 entries,
  each with a gather (`vpgatherdd zmm` is 64 µops on Zen 5). Where its cycles go was not profiled.
- **Loads behind stores.** 14–29% of matches reach back less than 32 bytes, into bytes the last few steps stored;
  `soa` still counts 43 M store-to-load conflicts over 31 rounds of `self/zl` (1.4 M a round, against 1.9 M steps)
  and has 36% of the loop's samples at the masked load.
- **Short streams.** A stream under 1,024 bytes gets no step table and decodes in the careful loop alone; one of
  1,024 to about 2,700 bytes pays more for the table than it saves (10,900 cycles against about 4 a byte).

## Files

- `scripts/`: `hold.sh` (the lock), `ab.sh`, `table.sh`, `classes.sh` (the decoder by variant, group and stream
  size), `profile.sh`, `splits.sh`, `build-arms.sh`, `link.sh`, `links.sh`, `wall.sh`, `gate.sh` (the gate's holds
  in order), `census.c`, `head.patch`.
- `results/`: `abN-VARIANT-TURN.tsv` (the census's output, which a stream that doesn't match stops; `.err` has
  the timing loops' sinks), `abN.log`
  (the variants' and the tools' SHA-256), `profile-*.txt`, `annotate-*.txt`, `splits.tsv`, `build-*.txt`,
  `test-head.log`, `link-*`, `wall-all.txt`.
- The variants' sources other than the final one are not kept: `ab.sh`'s logs have their hashes, and the table
  above says what each was.
