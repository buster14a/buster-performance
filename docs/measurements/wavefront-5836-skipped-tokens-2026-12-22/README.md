# Wavefront: refusing tokens that no reader consumes (buster#5836)

What the checks cost, on the 9700X. Head `a81e557d6` (branch `claude/vigilant-edison-9waiwt`; later commits change no
engine source) against its merge base `16318df9b`. Both arms are `buster-wf-cc` built in a cloud container with clang
23.1.8 (not the pinned 23.1.4), the same flags (`build-pads.sh`), and shipped; `bins.sha256` has the binaries.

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

`header-sweep.py` compiles each of 6,208 installed headers alone with base `18d4101` and the head: base compiles 2,403,
the head refuses 130 of those, and clang refuses 129 of the 130 (`arm_fp16.h` is the other). 58 objects differ, all
OpenSSL's: base declared a parameter of a parenthesized function typedef as an undefined symbol.

Commands: `go.sh ROUNDS ARMS...` and `gopair.sh PADS...` on benchpress, under `exclusive.sh`; `sum.py` and `pairsum.py`
summarize.
