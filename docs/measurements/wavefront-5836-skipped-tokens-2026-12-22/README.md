# Wavefront: refusing tokens that no reader consumes (buster#5836)

What the checks cost, on the 9700X. The change was timed twice: first at `a81e557d6`, then, after the review of
buster#6031 asked for all eight pads and a retest, at `87a983449`, whose pair scan and missing-operand check cost less.
**The second run is the one that counts.** All arms are `buster-wf-cc` built in a cloud container with clang 23.1.8 (not
the pinned 23.1.4), the same flags (`build-pads.sh`), and shipped.

# Second run: head `87a983449` against its merge base `47ced26bf`

The branch's later merge of main (`8cbe23c8a`) builds a byte-identical `buster-wf-cc` at pad 0. `bins-2.sha256` has the
binaries.

## Counts (`stat-2.txt`)

`stat.sh 3 base head` in one hold: `perf stat -r 3`, three interleaved rounds, CPU 2, pad 0. User-mode only.

| | instructions, base | head / base | first run | mispredicts | cycles |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 101.61 M | 1.0049 | 1.0089 | 1.000 | 0.991 |
| `shell.c` | 36.04 M | 1.0039 | 1.0076 | 1.002 | 0.998 |
| Lua, 33 units | 84.65 M | 1.0053 | 1.0086 | 1.007 | 1.005 |
| musl, 1,336 units | 277.42 M | 1.0061 | 1.0086 | 1.000 | 1.006 |
| hello | 1.77 M | 1.0009 | 1.0013 | 0.990 | 0.919 |

Hello's cycles are noise.

## Wall time, the standard eight pads (`wall-2.txt`, `raw-2/`)

`wf_bench --pair --copies 4`, after-itself medians, 21 rounds (10 on musl), one hold a pad. Base's copies spread 0.11% to
1.00%.

| pad | `sqlite3.c` | `shell.c` | Lua | musl |
| --- | ---: | ---: | ---: | ---: |
| 0 (shipping) | 1.0071 | 1.0025 | 1.0033 | 1.0023 |
| 528 | 1.0009 | 0.9993 | 0.9984 | 1.0022 |
| 1056 | 1.0015 | 1.0028 | 1.0100 | **1.0109** |
| 1584 | 1.0011 | 1.0020 | 1.0055 | 1.0041 |
| 2112 | 1.0071 | 1.0081 | 1.0061 | 1.0069 |
| 2640 | 1.0015 | 1.0033 | 1.0040 | 1.0033 |
| 3168 | 1.0006 | 0.9991 | 1.0041 | 1.0021 |
| 3696 | 1.0055 | 1.0046 | 1.0034 | 1.0030 |
| mean | 1.0032 | 1.0027 | 1.0044 | 1.0044 |

**Musl at pad 1056 is over 1%, and it repeats:** two more holds of musl alone there, 30 rounds each, read 1.0147 and
1.0139 (`wall-2-retest.txt`). Fewer instructions did not move it (the scan's rewrite alone, before the second saving,
read 1.0114, 1.0136 and 1.0130, `wall-scan-only.txt`). It is base that is unusual there: head's 24.92 ms is its own mean over the eight pads,
and base's 24.65 ms is 0.65% under its own. Base alone varies by 1.13% on musl between pads, and head by 1.02%.

## Matched layout (`wall-2-matched.txt`, `raw-2/matched/`)

At every pad two or three of the seven functions that `--check-placements` follows sit at other page offsets in head
(`placements-2.txt`). `build-matched.sh` puts 3,264 bytes at the head of `.text.wf_warm_fe`, after which all seven agree
with base at pads 1056 and 3168, as do 409 of the 1,124 functions that both arms hold (215 before).

| pad | `sqlite3.c` | `shell.c` | Lua | musl |
| --- | ---: | ---: | ---: | ---: |
| 1056 | 1.0034 | 1.0039 | 1.0023 | 1.0097 |
| 3168 | 1.0025 | **1.0105** | 1.0051 | 1.0029 |

Moving one section, with no other change, took Lua at 1056 from 1.0100 to 1.0023 and `shell.c` at 3168 from 0.9991 to
1.0105. So layout alone moves a cell by about 1% either way, and a cell near 1% can't be put down to the code. Musl at
1056 stays the highest of its row.

## The missing-operand check (`ablation-3.txt`)

One round of counts at pad 0, `head` being the branch before the second saving. `v1` has no check: 0.08% (musl) to 0.25%
(`sqlite3.c`, `shell.c`) fewer instructions. `v3` marks the branch likely and `v5` inverts it: the same as `head`. `v4`
lets every token but the end of the file go to the rare atom's reader, which refuses it there: the same as `v1`. `v4` is
what `87a983449` has.

`all8.sh`, `retest.sh` and `matched.sh` ran it.

# First run: head `a81e557d6` against `16318df9b`

`bins.sha256` has the binaries. Superseded by the second run.

## Counts (`stat.txt`)

`stat.sh 3 b h` in one hold: `perf stat -r 3`, three interleaved rounds, CPU 2, pad 0. User-mode only.

| | instructions, base | head / base | mispredicts | cycles |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 101.61 M | 1.0089 | 1.001 | 0.993 |
| `shell.c` | 36.04 M | 1.0076 | 0.993 | 0.994 |
| Lua, 33 units | 84.65 M | 1.0086 | 0.990 | 1.000 |
| musl, 1,336 units | 277.42 M | 1.0086 | 0.991 | 1.007 |
| hello | 1.77 M | 1.0013 | 0.985 | 0.917 |

Hello's cycles are noise: the same workload read 0.90 to 1.08 in other rounds.

## Wall time (`wall.txt`, `raw/`)

`wf_bench --pair --copies 4`, after-itself medians, 21 rounds (10 on musl), one hold a pad.

| pad | `sqlite3.c` | `shell.c` | Lua | musl |
| --- | ---: | ---: | ---: | ---: |
| 0 (shipping) | 1.0041 | 0.9985 | 0.9956 | 0.9983 |
| 528 | 1.0030 | 1.0009 | 0.9985 | 0.9987 |
| 1056 | 1.0061 | 1.0087 | 1.0061 | 1.0143 |
| 1584 | 1.0013 | 1.0038 | 1.0001 | 1.0046 |
| mean | 1.0036 | 1.0030 | 1.0001 | 1.0040 |

Base's copies spread 0.08% to 0.69%. Pad 1056 is the slow one on every workload, and was in the round before main's last
merge too (`wall-before-last-merge.txt`: 1.0056, 1.0093, 0.9989, 1.0099). `wf_bench --check-placements` finds that three
hot or warm functions sit at different page offsets in the two arms at every pad, so a single pad's ratio is not the
code's alone. Only four of the standard eight pads were timed.

## Where the instructions go (`ablation-*.txt`)

Variants of earlier heads, each without one check; `b` is that head's base, `h` the head.

- `ablation-1.txt`: `v1` without the pair scan of full 64-token words, `v2` without the check before every statement,
  `v3` without the block-end checks, `v4` without the slice-end checks. On `sqlite3.c` they are worth 0.40%, 0.30%,
  0.12% and 0.03%.
- `ablation-2.txt`: with the statement check moved to the readers outside the body's loop (0.28% saved). `v1` without the
  evaluator's missing-operand call, `v2` without the argument and index ends, `v3` without the file-scope, item,
  initializer and specifier checks, `v4` without the declaration, `return` and `if` ends. The call is never made and costs
  0.25%: a store or an unconditional branch in its place cost the same, and only removing the check saved it.

## Headers (`header-sweep.txt`)

`header-sweep.py` compiles each of 6,208 installed headers alone with base and head: base compiles 2,403,
the head refuses 130 of those, and clang refuses 129 of the 130 (`arm_fp16.h` is the other). 58 objects differ, all
OpenSSL's: base declared a parameter of a parenthesized function typedef as an undefined symbol.

Commands: `go.sh ROUNDS ARMS...` and `gopair.sh PADS...` on benchpress, under `exclusive.sh`; `sum.py` and `pairsum.py`
summarize.
