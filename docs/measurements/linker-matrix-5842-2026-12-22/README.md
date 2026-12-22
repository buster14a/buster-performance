# The 10-input linker matrix of #4273 on current main (buster#5842)

2026-12-22, Ryzen 7 9700X (`benchpress`, Linux 6.18.50-2-lts), every run under `exclusive.sh`. Main `c03ccb09c84a`
against #4871's build (`87f541638229`), bald 1.0.1 (`--no-incremental --cache=0`), wild 0.10.0, mold 3.0.0 and
LLD 23.1.1. All tables with their intervals: [tables.md](tables.md). Output sizes: [sizes.md](sizes.md).

## Result

- **Main is slower than #4871's build on every input, in every mode.** Over a warm output: 1.07x to 1.58x on one
  pinned lane (geometric mean 1.23x) and 1.09x to 2.38x on default lanes (1.34x). The two builds have the same
  compiler, flags and host target. #4871's build reproduces its times of 2026-12-10, so the inputs are comparable.
- **Default options: main no longer leads everywhere.** It loses 128 C++ objects `-O2` to bald, 0.95x on one pinned
  lane and 0.62x on default lanes, and leads wild by only 1.06x [1.03, 1.07] on 512 C objects `-O2`
  on default lanes. Elsewhere it leads by 1.17x or more.
- **Equal work: main loses four of the five large inputs on default lanes**, 0.38x to 0.68x; it leads the C++ `-g` link
  by 1.09x with an output there and ties it, 1.00x [0.95, 1.02], with none. `--dedup-unwind` is serial.
- **The small links' "slowdown on default lanes" is placement.** hello PIE takes 1.56x as long unpinned as on CPU 2, on
  one lane in both cases; default lanes against one unpinned lane is 1.02x [0.97, 1.05].

Equal work is not fully equal: on PIE inputs `--merge-strings` doesn't merge literals addressed RIP-relatively
(buster#5845). Every input but hello static and buster's own 45 objects is a PIE.

## The issue's estimates against the measurement

Equal work over the fastest other linker, default lanes, warm output:

| Input | Estimate | #4871's build | Main |
| --- | ---: | ---: | ---: |
| 512 C objects `-O2` | 0.59x | 0.46x | 0.39x [0.39, 0.39] |
| 512 C objects `-O2 -g` | 0.79x | 0.61x | 0.53x [0.52, 0.53] |
| buster's 45 objects, static `-g` | 1.03x | 0.76x | 0.68x [0.67, 0.69] |
| 128 C++ objects `-O2` | 0.71x | 0.60x | 0.38x [0.37, 0.38] |
| 128 C++ objects `-O2 -g` | 0.97x | 1.37x | 1.09x [1.03, 1.13] |

## Where main's time went

`--time`'s medians of five alternating links (`results/phases`), ms:

| Step | C++ `-O2`, 1 lane: #4871 | main | 8 lanes: #4871 | main | 512 C `-O2`, 8 lanes: #4871 | main |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| total | 27.4 | 44.0 | 8.6 | 22.8 | 13.6 | 25.3 |
| `convert.sections` | 4.0 | 12.4 | 1.6 | 7.9 | 0.7 | 4.2 |
| `convert.names` | 0.1 | 0.6 | 0.05 | 0.15 | 0.6 | 2.5 |
| `convert.exports` | 0.2 | 2.7 | 0.04 | 2.7 | 0.05 | 1.8 |
| `write.lanes+symbols` | 0.3 | 3.5 | 0.1 | 3.4 | 0.3 | 0.4 |

`convert.exports` and `write.lanes+symbols` cost main as much on 8 lanes as on one in the C++ link, so they are serial, which is why
the loss is larger on default lanes. The one-lane profiles (`results/phases/*.perf.txt`) show functions that
#4871's build spends under 1% in or doesn't have:

- `foreign_link_symver_scan` (#5025): 11.3% of main's user cycles on the C++ link, 6.8% on the C link. It walks every
  defined global of every object, one at a time, looking for `@`; it is called to count at three places, whether or not
  the link has a versioned name.
- `foreign_link_discarded_with_abi` (#5052): 6.1% on the C++ link. It reads the section names of every object, looking
  for `.note.ABI-tag`, whenever the output has an ABI note.
- `strlen` (8.7%) and `foreign_link_linker_name` (3.6%) on the C link. Their callers and the merge that added them were
  not traced.

This is a profile, not a bisection: no build with one of these removed was timed.

## #4871's default-lanes times leave out work

After a default-lanes link of 5 MB or more, #4871's process exits before its output can be run: the first 2 to 6
starts, 20 ms apart, failed with "Text file busy" (`results/check`, last column). #5056 fixed that by unmapping the output
before the exit, so main's time includes the unmapping and #4871's doesn't. It explains little of the regression:
one-lane links, which write without a mapping, regress too, and the steps above account for nearly all of the C++
`-O2` difference on 8 lanes. For the 461 MB output its share wasn't separated.

## Checks

- **Links:** 62,160 timed links, all exit 0.
- **Outputs run:** all 300 checked outputs (30 configurations by 10 inputs) ran and printed the same as the other
  linkers' of their input. RAD Debugger's ran headless (`--bin --dump` of an object).
- **Same bytes on every lane count:** each buster configuration's output is identical in its three modes.
- **Compaction:** `compact_stall` and `compact_fail` didn't move in any hold; `thp_fault_fallback` stayed at 0.
- **A/A:** a second copy of each executable reads within 2.0% of the first on the five large inputs and up to 8.2% on the
  small ones. The A/B averages the two copies.
- **Two holds per row**, each with its own fresh copies, agree to within 0.07 in main/#4871 on every input checked warm.

## Method

- `scripts/linkbench.c` is linker-comparison-2026-12-06's with a seeded shuffle of each round's order in place of the
  rotation, a mode that removes the output before each link outside the timed part (in place of `fresh.py`), and each
  run's `/proc/vmstat` deltas.
- `scripts/lists5842.py` has that record's link lines. One list holds all 30 configurations of an input, so the lane
  modes are paired as well as the linkers. As with `mklists.py --own`, each configuration writes its own path; its three
  lane modes and its second copy share it.
- One hold times one input in one state, 11 to 81 rounds, in under 2 minutes; there are two holds for each.
- Intervals are the 95% bootstrap of the median of per-round ratios, resampled within each hold.
- wild, mold and bald fork; their time is until the parent's exit, when the output is complete.

## Inputs

SQLite 3.50.4 and the generated C and C++ programs were compiled in a cloud container with clang 23.1.8 (the record of
2026-12-06 used 23.1.6), hello and raddbg on benchpress with clang 23.1.1. buster's 45 objects are the Release build of
`fe606dc70`, as in #4273. bald was built in the container at `01fbb39173b2`, as in that record. SHA-256s:
`results/versions.txt`, `results/inputs.sha256`, `results/lists.sha256`; `scripts/lists5842.py` writes the lists.

`results/logs/q1.out` shows one check that exited 126: its script had lost its execute bit. It ran as `q3`.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnvoWbXHPfhHiGrrCn4)
Model: Anthropic / claude-opus-5-6
