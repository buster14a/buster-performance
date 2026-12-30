# The base and the linker on `os.h` (buster#6269, Mod 3c)

December 28 and 29, 2026, in a container with 4 CPUs, with the pinned clang 23.1.4. `outputs.txt` is of buster `57dd3a2a6`, and `rows/` of `8eb382d7a`, against `main` at
`6663dfee8`, after #6480 and #6920. #6939's head `f01cf1231` on `main` at `87ff319c6` makes the same linkers, byte for byte, and differs from the two in the module table,
in `wf_bench` and in guides.
`faults-candidate-linker.txt` is of an earlier head, `106cdcf50` on 3b's `c3c141776`.

**The question:** the base and the linker call the system only through `os.h` now. Does `buster-ld` still write the same files, and when may timings of it
be used again for another `main`?

| | |
| --- | --- |
| Ten inputs, each linked by `buster-ld`, by a `buster-ldc` that has only the daemon, and by one that starts `buster-ld` (`outputs.txt`, by `wf_bench --linker outputs`) | All 30 files are byte for byte the parent's |
| `buster-cc`, `buster-opt`, `buster-cxx` and `buster-ldc` against the parent | The same code, by `same-code --strict`. `buster-ld`'s own code changes, so it is timed after the review |
| All of `correctness.tests` in the merge queue's four rows, Release at `-O3` with TSan, ASan and UBSan, MSan, and without a sanitizer (`rows/`) | 19 commands each, none failed. With a sanitizer the one that links buster with its own linker is skipped, as in CI |
| What else only the queue runs: the linker's fuzzer with its three entries, the C compiler's fuzzer for AVX-512 and for AVX2, and `wf_gates` in full for both | All pass |
| ASan with UBSan, TSan and MSan at `-O1`, on the earlier parent `b6bc16ba7`: `test-lanes`, `test-link`, `test-inflate`, `test-zstd`, `test-executable`, `test-import`, `test-foreign` | All pass. TSan had `race:executable_pool_frames` suppressed, which was buster#6628 and on that parent too. The row above has no suppression, since #6685 has fixed it |

**The rows found two tests that hadn't followed the change,** both before the pull request: `src/tests/lane_resources.c` read `errno` after a refused reservation, where `arena` only keeps the
error in `arena_failure` now, and the fingerprint of `src/tests/app/main.c`'s shared declarations was the old one. The programs that ship had nothing wrong.

## The linker's timings

`linker/table.txt`, on the Ryzen 7 9700X, December 29, 17:18 to 18:16 UTC, by `wf_bench --linker`: `main` at `87ff319c6` against `f01cf1231`. **All 35 rows are within their limits.**

| | Rows | Within |
| --- | ---: | --- |
| Whole links, one lane | 10 | 1% each. The ratios are 0.996 to 1.001, 0.999 on average |
| Whole links, default lanes | 10 | 1% for four, 2% for the six that the comparison calls noisy. 0.997 to 1.006, 1.000 on average |
| Relinks through the daemon | 15 | 1% for three, 2% for the twelve noisy ones. 0.989 to 1.007. Each edit is patched or linked in full on both sides alike |
| All 18 noisy rows together | | 1%: 0.9986 (0.9943 to 1.0018) |

`linker/manifest` has the hashes of the eight executables, of `wf_bench` and of the inputs' sources. The samples are `linker/raw.tar.xz`, archived (`ARCHIVED.tsv`).
Two starts before it, at 17:11 and 17:15, were ended before their first turn, because `wf_bench` had changed.

**Again with #6959,** a large change of the linker that `main` got at 21:50 UTC on December 29: `linker-6959/`, `main` at `0db47719a` against the trial merge `0f93ba5c9` of #6939's head `a7b5218ee`.
**All 35 rows are within their limits.** The whole links have 0.997 on average on the default lanes and 0.999 on one lane, the relinks 0.997 to 1.006, and the 18 noisy rows together
1.0003 (0.9971 to 1.0062).

## The build times

`builds/`, by `wf_bench --build-times` on the same machine, December 29 and 30. In each directory `samples.txt` has every build, and `manifest` the two revisions. A build passes if the upper end of
the 95% interval is within 1%, for its wall time and for its CPU time. If 15 rounds leave a clean build's wall time open, its CPU time decides.

| | The first two edits, `t3` | #6939 with `os_calls.c`, `t4` | On `main` with #6959, `t6` |
| --- | --- | --- | --- |
| `main` and head | `87ff319c6`, `f01cf1231` | `cb0713440`, `77369408f` | `7bb719935`, `b2b1fc18c` |
| After an edit of `arena.h` | Passes | Wall -0.02% (at most +0.19%), CPU +0.12% (at most +0.59%) | Wall +0.26% (at most +0.77%), CPU +0.35% (at most +0.66%) |
| After an edit of `import.c` | **Undecided:** wall +0.63% (+0.22 to +1.04%) | Wall +0.21% (at most +0.45%), CPU +0.08% (at most +0.46%) | Wall +0.13% (at most +0.45%), CPU +0.11% (at most +0.30%) |
| After an edit of `base.h` | Not timed | Wall -0.29% (at most +0.10%), CPU -0.05% (at most +0.21%) | Wall -0.15% (at most +0.25%), CPU -0.07% (at most +0.11%) |
| After an edit of `lower.c` | Not timed | Wall 0.00% (at most +0.16%), CPU -0.02% (at most +0.15%) | Wall +0.02% (at most +0.57%), CPU +0.08% (at most +0.32%) |
| Clean, Develop | Not timed | CPU +0.24% (at most +0.54%), wall open | CPU -0.20% (at most +0.09%), wall open |
| Clean, Release | Not timed | CPU -0.03% (at most +0.35%), wall open | CPU **+0.40%** (at most +0.65%) over 30 rounds, wall open, see below |

### Why an edit of `import.c` took longer at first

The build after that edit waits for three steps of `build/compiler`'s executable unit, which `steps.sh` counts one by one, eight times a side (`steps.txt`):

| Step | CPU time on `main` | On the first head | More cycles |
| --- | ---: | ---: | ---: |
| Clang's front end, to bitcode | 1,240 ms | 1,242 ms | 0.2% |
| The split into parts | 1,085 ms | 1,089 ms | 0.3% |
| Clang on the edited part, `part0` | 1,780 ms | 1,808 ms | **1.6%** |

`os.h` had the calls as `static inline` functions, and clang inlined 85 of them into that one part. `part0.sh` counts three versions of the part against `main`'s in turns, ten times each (`part0.txt`): the first head has 2.0% more
instructions, with functions that aren't inlined (`new2`) 0.9%, and if they also share the function that makes the call (`new3`) 0.7%. What was left were the copies that each unit has for itself. So #6939 has 39 of the
functions once, in `os_calls.c`, since `9bec4e048`, and `t4` and `t6` are with it.

### The clean Release build

With #6959 its CPU time came out at +0.68% after 15 rounds, and the upper end is above the limit. The same build had -0.03% before #6959. So the work itself was counted, which hardly varies:

- **Whole builds,** two a hold and four a side (`whole.sh`, `whole.txt`): 1,270.7 against 1,267.2 thousand million user instructions, **+0.27%**, each time the same within 0.02%. Their cycles vary by almost 2% from one build to the next.
- **Command by command** (`units.sh`, `units.txt`): 1.8 of the 3.5 thousand million are in `main.c` of `build/compiler`, +4.2%, in the same CPU time (7.90 and 7.86 s). It is the unit with `os_calls.c`'s functions. `cc.c`, `opt.c` and `cxx.c` differ
  by 0.02% at most. `units.sh` leaves out `buster-ld`'s own compile, the split and the links.

So no step stands out that would explain 0.68%. What was decided before any further round ran: up to 15 more, on the `main` of December 30. `pool.py` counts the rounds of both comparisons together by the formula of
`bench_times.c` (`t6-t7-release.txt`):

| | Rounds | CPU time | Wall time |
| --- | ---: | ---: | ---: |
| `t6-release`, on `main` at `7bb719935` | 15 | +0.68% (+0.34 to +1.03%) | -0.08% (-1.83 to +1.68%) |
| `t7-release`, on `main` at `ef7f31cd4`, against `228d298d7` | 15 | +0.13% (-0.20 to +0.45%) | +0.55% (-0.90 to +2.00%) |
| **Together** | 30 | **+0.40% (+0.16 to +0.65%)** | +0.24% (-0.84 to +1.31%) |

So it passes, and the instructions' +0.27% are in the interval. **All six builds and the linker's 35 rows still hold on `main` at `ef7f31cd4`,** twelve merges of the C compiler later, by `candidate-linker.sh` and the
`candidate.sh` of `base-modules-6269-2026-12-28`: both sides still make the same objects of the C compiler.

### With #6997, a faster C compiler

#6997 goes into `main` before #6939. It makes `buster-cc` with a profile and a new link, and adds 157 lines to `os.c` and `os.h`, which the linker is built with too. Everything was checked on December 30 with a trial
merge `0517d88b5` of `main` (`fd767edc3`) and #6997's `5fb81ca75`, tree `3ff921ca0`, against #6939's head merged with it, `7854e2b87`:

| | |
| --- | --- |
| The linker's 35 rows | Still hold: `buster-ld` is the timed one on both sides, at all four places (`count-6997/candidate-linker.txt`) |
| After an edit of `arena.h` | Timed again (`t8-arena-import`): wall -0.29% (at most +0.38%), CPU -0.13% (at most +0.20%) |
| After an edit of `import.c` | The same: wall +0.05% (at most +0.59%), CPU -0.02% (at most +0.28%) |
| The other four builds | Not timed again. David decided that they count for a `main` in which only the C compiler has changed. The count that was agreed with him as a check, with a limit of 0.5%: all 22 compiles together have **+0.24%** instructions (`count-6997/units.txt`), a whole clean Release build **+0.14%** (`count-6997/whole.txt`), both sides with the same CPU time |

### The queue refused it once, over a test

At 13:28 UTC #6939's `a3996d429` fell out of the merge queue: `os_overflow` lets a child read past a buffer, AddressSanitizer writes its report into CI's directory, and the audit at the row's end refuses any report. The rows in
`rows/` had run all of the tests, but not that last step. `31d0c1da7` keeps the report in the test. `rows-31d0c1da7/` has the three sanitizer rows again as CI has them, with `sanitizers configure`, `probe` and `audit`,
and `wf_gates` in full for AVX2: on the 9700X, with the pinned clang 23.1.4 and each part in a hold of its own, and `csmith` in the container. On `main` at `0c50033cd` all of it passes, and `candidate-linker.sh` and `candidate.sh` say that all
timings still hold.

## When old timings still hold

`candidate-linker.sh BUSTER TIMED PARENT CANDIDATE INPUTS NOW` decides whether the timings of a finished `wf_bench --linker` still hold for a candidate and
the `main` that it would be merged into. The candidate's own harness makes the comparison anew, and the eight timed executables, `wf_bench` and the inputs'
sources have to have the hashes that were timed. The 9700X is asked for the hash of what it would link now. It takes about a minute, and nothing is built,
linked or timed there.

`faults-candidate-linker.sh BUSTER PARENT CANDIDATE INPUTS WORK [CASE...]` asks it about two pairs whose timings hold and about nine that it has to refuse,
about six minutes:

| Case | Answer |
| --- | --- |
| The same two commits, built again at another place | Still holds |
| A change of the C compiler that both sides have | Still holds |
| A change of the linker that both sides have, that the parent alone has, that the candidate alone has | Stale, and it names the sides |
| Another constant in the harness, one more byte in an input's source, another hash of what was linked | Stale, and it names which |
| A manifest that lacks an executable, a comparison that never timed, a candidate that doesn't contain the parent | It can't say |

All eleven answers are right (`faults-candidate-linker.txt`). The first run of it planted `sh_size != 1` behind a check that the size is a whole number of entries. clang drops that, so "still
holds" was the right answer there, and the script plants 240 now.
