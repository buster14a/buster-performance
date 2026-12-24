# Typed operations, the first group: binary operators and conversions

For [buster#6089](https://github.com/buster14a/buster/issues/6089), part of [#5520](https://github.com/buster14a/buster/issues/5520). One rule in the shared text says what an operator means
for two C types, and both drivers ask it. The optimizer's side is a new file with convert, binary, step and distance, which take no type of C. `change.patch.xz` is the change, on top of
`main` at `ee9bb872c` with [#6361](https://github.com/buster14a/buster/pull/6361), [#6376](https://github.com/buster14a/buster/pull/6376) and
[#6379](https://github.com/buster14a/buster/pull/6379).

## Compile time

User cycles and instructions of `buster-wf-opt -O2` on the Ryzen 7 9700X, medians of 14 rounds at each of eight placements, in one hold of the machine (`scripts/cnt8.sh`, `scripts/sum8.py`,
`counters.txt`, `counters-summary.txt`):

| | cycles | slowest placement | instructions | mispredicts |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 0.9986 | 1.0060 | 1.0013 | 0.9962 |
| Lua, 33 files | 0.9960 | 1.0027 | 0.9984 | 0.9951 |
| `radbin_main.c` | 0.9986 | 1.0067 | 1.0001 | 0.9967 |
| `lnk.c` | 0.9986 | 1.0028 | 1.0000 | 0.9969 |

The counted version is the one before the last polish, which touches the cold path of the rule and compound assignments at `-O0`.

`buster-wf-cc`, `wf_bench --sweep` at eight placements, an earlier version together with #6376 over `main` at `6b009f654`: 1.0039 on `sqlite3.c` and 1.0033 on `shell.c`, where #6376 alone reads
1.0033 and 1.0031.

## Wrong programs

`scripts/errmat.py` makes 53,449 units: 43 operands with each operator, in each place, and with each conversion. `scripts/drift.py` lets clang judge them and compares. `verdicts.txt` has the
table by place, for `buster-wf-cc` before, after, and `buster-wf-opt` after.

| | before | after |
| --- | ---: | ---: |
| accepted by `buster-wf-cc` though clang refuses them | 18,717 | 7,422 |
| units on which the two drivers differ, in verdict or message | 212 | 0 |

No unit is refused that wasn't before. The 133 that clang takes and both drivers refuse are the same as before: GNU's `?:` with a scalar and a vector, `asm` operands, atomics wider than 64 bits,
and forms that clang only warns about.

## Lines

| | lines of code |
| --- | ---: |
| B1, the optimizer's front end | -628 |
| the operations for the IR, `c_wavefront_opt_ops.c` | +208 |
| the rule and its callers in `-O0`'s lowering | +125 |

B1's hot code shrinks from 23,832 to 22,008 bytes.
