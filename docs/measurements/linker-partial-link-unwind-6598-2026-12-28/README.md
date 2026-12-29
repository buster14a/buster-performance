# Unwinding through `-r`, and lanes that disagreed about the reach (buster#6598, buster#6628), 2026-12-28

Evidence for [buster#6685](https://github.com/buster14a/buster/pull/6685): main `1c4e6c05d` against head `98b7bbc9c`, in a hosted container
(`results/versions.txt`), and the timing of the same head on the 9700X.

## Partial links of Lua 5.4.8

`scripts/lua.sh` merges Lua's 33 objects by each side's `buster-ld -r`, links the result with three linkers, and compares every function's
unwind rows with a direct link's (`scripts/unwind_rows.py`). All of `results/lua.txt`:

| Objects | Final link | Functions in the header, main | head | Rows that differ, head |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | `buster-ld` | 95 of 1,090 | 1,090 | 0 |
| `buster-cc` | GNU ld | no table | all | 0 |
| `buster-cc` | LLD | refused | 1,090 | 0 |
| clang, GCC | `buster-ld`, GNU ld | all | all | 0 |
| clang, GCC | LLD | refused (its hidden symbols were among the locals) | all | 0 |

GNU ld's own programs have one or two FDEs more, in the direct link too.

## One command, several outputs

`scripts/reach.sh` links a program whose `.eh_frame` alone puts the link's bytes past what may leave a 32-bit reference out of reach, 20 times
on each count of lanes (`results/reach.txt`). On main none of the 80 links on 2, 3, 4 and 8 lanes gave the one-lane output, and two runs on 3
lanes could differ from each other: `.got` had 1,064 or 1,544 bytes instead of 4,104. The head gave one output 100 times.

ThreadSanitizer reported the race on every such link at `-O1` and on none at `-O3`: there the sum is of 32-byte loads, which it leaves alone.

## The 9700X

`wf_bench --linker` compared head `98b7bbc9c`, after its review, with its merge base `100934651`: all 20 rows of whole links and all 15 of relinks
are within 1%. The geometric mean of the links is 1.000 on the default lanes and 0.999 on one lane. Every link gives main's bytes, and every
relink takes main's path. None of the rows is a `-r` link: they show what the change costs others, which is nothing they can see.

`results/gate/report.md` is the tool's report. It took 79 holds of the machine, 96 minutes in all, the longest 93 s, from 2026-12-28 14:13 to
2026-12-29 06:53 UTC between other sessions' runs. Three rows were open after four holds and passed after eight: `hello_pie-default`,
`synth_o-default` and `fde-synth_o`. `results/gate/manifest` has the executables' hashes, `holds.log` each hold, and `ARCHIVED.tsv` says how to
get the samples back (`raw.tar.xz`).

## Running it again

```sh
scripts/lua.sh MAIN_BUSTER_LD HEAD_BUSTER_LD BUSTER_CC lua-5.4.8/src WORK
scripts/reach.sh BUSTER_LD WORK
build/wf_bench --linker build DIR INPUTS 98b7bbc9c   # in a checkout of buster; then send DIR OWNER TITLE LINK, and report DIR
```
