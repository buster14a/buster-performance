# buster-ld: the fixes from mold's benchmark suite, timed one by one (buster#6363)

From December 27, 2026, on the Ryzen 7 9700X, each hold under the host's lock.

Each pull request is timed against its own base with `wf_bench --linker` of buster `2d6985737`, the version that
[passed its qualification](../linker-sampling-6269-2026-12-25/README.md#13-the-fifth-qualification-everything-passes): 20 whole links and 15 relinks
through the daemon. A row passes if the upper end of its interval is at most 1.01, and undecided is no pass.

| Pull request | Head over base | Links, default lanes | Links, one lane | Relinks | Result | Report |
| --- | --- | ---: | ---: | ---: | --- | --- |
| [#6412](https://github.com/buster14a/buster/pull/6412), fixes that the suite showed | `c027263cb` over `4f7314b1d` | 0.999 | 1.000 | 1.000 | All 35 rows within 1% | [6412.md](6412.md) |
| [#6411](https://github.com/buster14a/buster/pull/6411), objects with CREL and with clang's profile | `5827fcec9` over `85c57e1a8` | 1.000 | 1.001 | 1.001 | All 35 rows within 1% | [6411.md](6411.md) |
| [#6462](https://github.com/buster14a/buster/pull/6462), lanes for links from archives | `ae4d833f5` over `5827fcec9` | 1.001 | 0.999 | 1.000 | All 35 rows within 1% | [6462.md](6462.md) |
| [#6413](https://github.com/buster14a/buster/pull/6413), [#6446](https://github.com/buster14a/buster/pull/6446) and [#6545](https://github.com/buster14a/buster/pull/6545) together, first time | `823e8dc95` over `afae25a2c` | 1.003 | 1.001 | 1.000 | **Not passed:** 3 rows undecided | [three-1.md](three-1.md) |
| The same three, with #6446's cause fixed | `0ce2c1e0e` over `703deb72c` | 1.003 | 1.000 | 1.001 | 33 rows within 1%, **2 undecided:** 1.005 [1.000, 1.011] and 1.006 [1.003, 1.010]. Accepted by David | [three-2.md](three-2.md) |

The three numbers are geometric means of head over base. The last three are timed together, as David decided on December 27, with the tool's version after the move of all files (#6543). From the samples of #6411 and #6462 that gives the same tables as `2d6985737`.

## #6412

- **148 timings in 135 holds,** 95 minutes in all. 33 rows were decided after four, and two relinks after eight: the unwind record of `synth_o` and the string of
  its own of `synthcpp_g`.
- **Highest upper end:** 1.010 for the smallest program on one lane, 1.002 [0.994, 1.010]. All 20 links write the same file with both builds.
- **What was timed is what merges:** with `main` at `993597bed` merged in, `buster-ld` is byte for byte the same at all four places.

## #6411

- **What was timed:** `5827fcec9` is #6411's `0d1870c26` merged into `main` at `85c57e1a8`, which has #6412.
- **152 timings in 95 holds,** 102 minutes in all. 32 rows were decided after four, and three after eight: the 128 C++ objects at `-O2` on the default lanes,
  and the function's byte and the string of its own of `synthcpp_g`.
- **Highest upper end:** 1.010 for the unwind record of `synth_o`, 0.999 [0.989, 1.010]. All 20 links write the same file with both builds.
- **What was timed is what merges:** with #6414 in `main` as well, which changes tests alone, `buster-ld` is byte for byte the same at all four places.

## #6462

- **What was timed:** `ae4d833f5` is #6462's `48d38bd0e` merged into `5827fcec9`, which has #6412 and #6411.
- **148 timings in 81 holds,** 214 minutes in all, since others used the machine too. 33 rows were decided after four, and two relinks after eight: the
  function's byte and the string of its own of `synthcpp_g`.
- **Highest upper end:** 1.010 for the unwind record of `synth_o`, 1.000 [0.991, 1.010]. All 20 links write the same file with both builds.
- **What it doesn't show:** the change's own gain. No input has archives with indexes near its step of 5 MiB. That is in
  [linker-archive-lanes-6429-2026-12-25](../linker-archive-lanes-6429-2026-12-25/README.md).
- **What was timed is what merges:** with `main` at `ea4024eaa` merged in, `buster-ld` is byte for byte the same at all four places.

## #6413, #6446 and #6545, the first time

**It didn't pass, and the reason was real.** Three links of many objects were undecided after eight holds each on the default lanes, and each interval lay
above 1.000: 512 C objects at `-O2` 1.006 [1.001, 1.010] and with `-g` 1.007 [1.003, 1.012], 128 C++ objects at `-O2` 1.007 [1.002, 1.012]. On one lane the
same links showed nothing.

**The cause was in #6446.** It asked for each name whether it has a version, and read the name's hash for that. The conversion's names phase had not
read the hashes before, and with several lanes they lie in other lanes' caches. `buster-ld --time` shows it:

| `convert.names`, 8 lanes | main | #6446 | #6446 with a flag for the whole link |
| --- | ---: | ---: | ---: |
| 512 C objects `-O2` | 0.846 ms | +76 ± 17 µs | -2 ± 18 µs |
| 512 C objects `-O2 -g` | 0.883 ms | +23 ± 19 µs, and +59 ± 17 µs in an earlier run | -21 ± 17 µs |

- **A wrong guess first:** new fields had moved others in three structures that the lanes share. Moving them into gaps changed nothing
  ([counters.txt](6446-cause/counters.txt)).
- **What the flag doesn't change:** 7 to 11% more context switches than `main`. They aren't waits at barriers. The lanes take their first faults of the same page of
  `buster-ld`'s code together, and which function that hits depends on the code's layout ([sleeps.txt](6446-cause/sleeps.txt),
  [#6610](https://github.com/buster14a/buster/issues/6610)).
- **How it was timed:** 172 timings from 15:39 to 22:00 UTC, with many others at the machine. #6446's cause was looked for the next morning, on the idle machine.

## The same three, the second time

- **What was timed:** `0ce2c1e0e` is `main` at `703deb72c` with #6413 (`d6890d301`), #6446 (`f076ad3e6`, with the flag) and #6545 (`ce21f1673`).
- **No row is over 1%, and two are undecided** after eight holds each, both on the default lanes: `buster`'s 45 objects with `-g`, 1.0055 [1.0002, 1.0111], and 128 C++ objects
  at `-O2`, 1.0064 [1.0027, 1.0104]. The other 18 links and all 15 relinks are within 1%. On one lane the same two links read 0.999 and 1.000.
- **Highest upper ends of the rows that pass:** 1.009 on the default lanes, one lane and for the relinks.
- **What is left of the cost is on eight lanes alone.** The likely part of it is [#6610](https://github.com/buster14a/buster/issues/6610): lanes that sleep on each other's first
  faults of the code's pages ([linker-code-mapping-6610-2026-12-28](../linker-code-mapping-6610-2026-12-28/README.md)).
- **It isn't a pass by the rule** that undecided is none. David decided on December 28 that #6446 and #6545 may merge with such rows if their averages are below 1.01.
- **#6413 merged before the end,** after a comparison of its own in which every row passed
  ([linker-options-6413-2026-12-28](../linker-options-6413-2026-12-28/README.md)).
- **What was timed isn't byte for byte what merges.** #6692 changed the linker in `main` meanwhile, and #6446 was joined with it (`cdaed494a`). Of `buster-ld`'s 1,463 functions and other
  pieces 35 differ from the timed state: 33 only in numbers, as one structure is 8 bytes smaller, `foreign_link_build_finish`, which has three instructions fewer and runs once a
  link, and `foreign_relink_write`, which only `-r` runs ([joined-functions.txt](three-2-joined/joined-functions.txt), made by [functions.py](three-2-joined/functions.py) from
  `same-code`'s texts of buster `66811e94a`, which has the timed files' bytes, and `f86b7adf5`). The joined state wasn't timed. David decided that this comparison counts for it.
- **172 timings** from 06:35 to 17:07 UTC, 114 minutes of the lock in all, with many others at the machine.

## Files

- `6446-cause/`: the scripts of that search and their sums. `three-2-joined/`: what differs between the timed code and the joined one. `raw/6446-*` has what they were made of.

- `NUMBER.md`: the tool's report. `raw/NUMBER-manifest.txt` has the executables' hashes, and `raw/NUMBER-revisions.txt` the commits with their trees.
- `raw/NUMBER-samples.tar.xz`: every sample and the run's log. `ARCHIVED.tsv` says how to get them.
