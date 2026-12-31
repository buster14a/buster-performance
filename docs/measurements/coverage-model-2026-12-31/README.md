# What lets defects through Buster's tests, measured before the coverage model is built

The evidence behind buster's `docs/coverage-model.md` ([#5715](https://github.com/buster14a/buster/issues/5715)), taken on 31 December 2026.
`PROTOCOL.md` was pushed before anything was measured (`a3769df2c5`, 07:32 UTC). Its last section lists every later change and what had been seen by
then. Buster `main` was `00bf3038` (H); R1, R2 and R3 are the last merges of 23, 27 and 29 December.

**Nothing here is a timing of Buster, and nothing is a comparison of two versions of the generators.** A cloud container ran everything
(4 virtual CPUs of an Intel Xeon at 2.60 GHz, 15 GB, Ubuntu 24.04, clang 23.1.8, gcc 13.3.0, Csmith 2.3.0). The defects of the development set shaped the design. So
what is measured on them tests the procedure and gives first numbers, but no evidence that the new tables are right.

## The predictions and what came out

| | Predicted | Measured | |
| --- | --- | --- | --- |
| B1 | At most 10 of 100 classes are wrong | 19 of 100 (13 to 28) | Wrong |
| B2 | At least 110 of the 129 reports get a program that is wrong on R1 to R3, and right on H if fixed | 123 of 129 | Right |
| B3 | No seed finds more than 15% of the compiler's defects that its revision has | At most 4.2% on R1, 2.7% on R2, 9.5% on R3 (2 of 21) | Right |
| B4 | At least 20 of 30 pairs have a rate whose lower bound is 1% or more | 28 of 30, the three with a third value among them | Right |
| B5 | The reference compilers take more than half of the CPU time in every mode | 62% to 76% for `init` and `expr`, 40% to 45% for `wide` | Wrong for `wide` |
| B6 | 10% to 30% of the compiler's regions aren't run by anything | 8.1% | Wrong |

## 1. The issues by kind (B1)

`issues/classes.tsv` has the 1,129 issues created from 17 December to 31 December, 07:20 UTC, each with a class by its title. `issues/checked.tsv` has the 100
that were read. `scripts/check-classes.py` prints this table:

| Group | By title | Corrected by the sample | 95% interval | Share |
| --- | ---: | ---: | ---: | ---: |
| Compiler defects | 429 | 384 | 333 to 435 | 34% |
| Linker defects | 70 | 36 | 0 to 72 | 3% |
| Gaps: builtins, attributes, flags, C23 | 111 | 122 | 86 to 159 | 11% |
| Missed optimizations, fallbacks to `-O0` | 172 | 149 | 107 to 192 | 13% |
| Planned work and studies | 259 | 304 | 253 to 355 | 27% |
| Tests, CI, tools, messages, other | 88 | 133 | 92 to 175 | 12% |

All defects and gaps together are 692 issues (634 to 749), 61% of the tracker, not the 782 of the titles. 37 of the 100 have more than one part, and 21 of
the 59 defects and gaps. So an issue can't simply be turned into one row of a table, and no issue can be closed from its title.

## 2. The development set (B2)

129 reports of defects filed from 24 to 30 December, 102 of the compiler and 27 of the linker.

| File in `development/` | What it has |
| --- | --- |
| `programs/*.sh` | A program for each defect that judges itself: right, wrong, or can't say. The reference is C17, clang or gcc, GNU ld or lld |
| `ids.tsv`, `defects.tsv` | The IDs `D-0001` to `D-0131`, and for each its verdict on the four revisions, its fix, when it came to `main`, and my reading of what was missing |
| `results.tsv` | Every run: program, configuration, revision, verdict and what the program saw |
| `fixes.tsv`, `bisections.tsv`, `introduced.tsv` | The merge that fixed each defect, and those that were found by bisecting with its program |

- **131 defects from 129 reports.** #6732 and #6541 hold two each. 129 have a program that fails on an affected revision. The two others are #6565, which only the
  optimizer's own IR can show, and #6628, a race that needs a linker built with ThreadSanitizer.
- **117 are confirmed** (a merge makes the program pass, and it lies between the last wrong and the first right revision), 12 are provisional.
- **In 12 cases the merge wasn't the one that closed the report,** or none was named. A bisection with the program found it.
- **Age.** 96 of the 103 compiler defects with a program are wrong on R1 already, so they were on `main` before the week in which they were reported. The other seven came
  in that week, by five merges, and stayed for 8.7 to 110 hours, the median 13.9.
- **Two full runs** of the first 116 programs on the four revisions gave the same 744 verdicts.

- **Do the two drivers check each other?** Hardly. 85 of the 103 compiler defects are in both `buster-cc` and `buster-opt -O2` (83%, 74% to 89%), nine only in `-O0`'s code and nine only in the optimizer. So comparing our two drivers with each other, as `wf_tokfuzz` does, can't show most of them. For this the programs of the 36 reports that
  name one driver ran with the other one, too. (`#6396` stays the optimizer's: its program asks for a report that `buster-cc` doesn't have.)

Six DeepSeek workers wrote first versions of most programs from the reports' texts. I ran each on all four revisions and rewrote or repaired those that
didn't fail where the report says so, or failed for another reason.

**What was missing,** by my reading (`reading.tsv`): 20 reports need one unusual value, 99 need two together, 10 need three. It is a reading and
not a proof. The pairs below test it for 30 of them.

## 3. Version 0: what today's tools find on three old revisions (B3)

`wf_gen`, `wf_calls`, `wf_tokfuzz` and Csmith through `wf_opt_diff`, all as on H, and libFuzzer searched R1, R2 and R3 with new seeds (`scripts/version0.py`). Each of the five seeds had 31 CPU minutes a revision, in the same twelve shares. In all that is 7.7 CPU hours and 3.8 million programs.
`scripts/attribute.py` ran every find on H and looked for the merge that ended it. `scripts/version0-table.py` makes the tables (`pilot/version0.txt`) from its results and from `pilot/version0-matches.tsv`, which says for each merge which finds are the set's defect.

| Revision | Compiler defects of the set | Found by seeds 1 to 5 | By any of them | Mean of the shares |
| --- | ---: | --- | ---: | ---: |
| R1, 23 December | 96 | 3, 4, 3, 3, 4 | 5 | 3.5% |
| R2, 27 December | 73 | 2, 1, 2, 2, 2 | 3 | 2.5% |
| R3, 29 December | 21 | 2, 1, 1, 1, 1 | 2 | 5.7% |

- **More time with these tools would add little.** Seven of the defects were found at all. `D-0011` and `D-0030` came within 20 CPU seconds with every seed, `D-0101` within 81. The others need luck: `D-0016` and `D-0115` came once each.
- **Why the rest wasn't found,** by two readings that were made apart (`pilot/version0-reach.tsv`; the second by a DeepSeek worker that saw neither mine nor the results): for 83 of 99 defects no tool can show them, whatever the time. Nothing draws the combination, or nothing would notice. All seven that were found are among the nine
  that both readings call drawn and seen. The two others are `D-0102` and `D-0112`. This is a reading and not a measurement.
- **What the 25,050 finds are:**

| | R1 | R2 | R3 | All |
| --- | ---: | ---: | ---: | ---: |
| No find by the protocol: other words, or clang and gcc differ | 2,848 | 2,676 | 1,031 | 6,555 |
| Refused by name: a gap that is known | 7,089 | 5,869 | 1,321 | 14,279 |
| A defect of the set | 279 | 55 | 6 | 340 |
| Another fault, fixed since (by 37 merges) | 3,648 | 45 | 7 | 3,700 |
| Still wrong on H, or right when the case is alone | 72 | 43 | 61 | 176 |

- **77% of the 18,495 finds are known gaps.** So a search with new seeds has to know them by message and cause, since a case's number says nothing any more. It has to do so for each thing that is wrong in a case: one of the finds of #7200 has a known refusal beside it, and this table counts it as known.
- **The 176 that still fail:** 82 are gcc 13's own crashes, 56 pass when the case is alone, 25 are programs that C17 forbids and that clang and gcc take only because of `-w`. Five are invalid programs that `buster-cc` still accepts: three by #6172, one by #6501, and one has a number behind `aligned()`, which nobody had reported
  ([in #5564](https://github.com/buster14a/buster/issues/5564) now). Three calls stand on rules where clang and gcc differ, and two crash clang 23.1.8 itself. The last three finds lead to **two more defects on today's `main` that nobody had reported: [#7199](https://github.com/buster14a/buster/issues/7199),** a shift by a variable that is silently wrong in `buster-cc` where six operands wait (2 finds in 380,000 programs), **and [#7200](https://github.com/buster14a/buster/issues/7200),** a misaligned parameter that crashes a program.
- *Shrinking.* The run didn't shrink its finds. `scripts/calls-replay-shrinks.patch` makes `wf_calls replay` do it for one token, and `scripts/reduce-tokens.py` cuts an invalid program down. Both were used on the finds that were left.
- **By tool:** each of the five had a fifth of the time. Csmith's 5,000 programs showed nothing. libFuzzer's 1.15 million inputs showed one, a hang on R3 that H refuses in time.
- **Every find by itself** (18,495 lines: share, result, merge, CPU second, token, reason) is in `pilot/version0-attributed.tsv.xz`, which `ARCHIVED.tsv` says how to get. `pilot/version0-finds.tsv` has them by merge and message. The programs come again from the seeds.
- *This is the second run.* A restart of the container took the first one's results after a seed and a half. Seed 1 found the same defects in both.

## 4. Is a pair of rows enough? (B4)

30 of the 99 compiler defects that can be seen on R1 to R3 were drawn. `pairs/pairs.tsv` says what the two rows of each are, `pairs/pairs.py` turns them into a program,
and `pairs/contexts.py` draws all the rest. Both were pushed before the run. `pairs/results.tsv`, by `pairs/summary.py`:

| Defect | Report | First row | Second row | Hits | Lower bound | Contexts needed |
| --- | --- | --- | --- | ---: | ---: | ---: |
| D-0003 | #6255 | store to a bit-field | a member right beside it that may not be written (a read-only page) | 310 of 500 | 58.28% | 4 |
| D-0009 | #6263 | float constant beside the middle of two floats | none | 500 of 500 | 99.40% | 1 |
| D-0017 | #6303 | -include of a file that isn't there | none | 500 of 500 | 99.40% | 1 |
| D-0023 | #6317 | _Atomic | type: pointer to function | 5 of 500 | 0.39% | 758 |
| D-0025 | #6319 | if with a constant zero condition | observer: undefined symbols (the branch calls a function that nothing defines) | 500 of 500 | 99.40% | 1 |
| D-0026 | #6323 | declaration reached again by a goto | initializer that reads its own object | 284 of 500 | 53.03% | 4 |
| D-0032 | #6378 | extern declaration in a block | #pragma GCC visibility push(hidden) | 500 of 500 | 99.40% | 1 |
| D-0042 | #6454 | if with a constant zero condition of 128 bits | observer: undefined symbols | 500 of 500 | 99.40% | 1 |
| D-0044 | #6458 | initializer longer than a tile | another declarator behind it | 0 of 500 | none | insufficient evidence |
| D-0045 | #6486 | old-style definition that returns a pointer to a function | a tile that ends in its head | 258 of 500 | 47.82% | 5 |
| D-0052 | #6572 | __builtin_complex | static initializer | 500 of 500 | 99.40% | 1 |
| D-0053 | #6573 | function that returns a long double _Complex | a local with a cleanup in it. Third, with: the cleanup calls such a function itself | 302 of 500 | 56.66% | 4 |
| D-0053 | #6573 | function that returns a long double _Complex | a local with a cleanup in it. Third, without: the cleanup calls such a function itself | 0 of 500 | none | insufficient evidence |
| D-0059 | #6579 | exact conversion of a floating value to an unsigned 64-bit type | observer: the FP environment's flags | 219 of 500 | 40.08% | 6 |
| D-0076 | #6635 | macro whose expansion ends in another macro's name and an object-like macro with its arguments | read again inside another macro's argument. Third, with: the called macro's body names the first macro | 500 of 500 | 99.40% | 1 |
| D-0076 | #6635 | macro whose expansion ends in another macro's name and an object-like macro with its arguments | read again inside another macro's argument. Third, without: the called macro's body names the first macro | 0 of 500 | none | insufficient evidence |
| D-0088 | #6675 | atomic builtin | side effect in its memory order | 497 of 500 | 98.46% | 1 |
| D-0089 | #6676 | atomic builtin on an integer | operand of a floating type | 172 of 500 | 30.88% | 9 |
| D-0092 | #6691 | attribute packed | enum | 496 of 500 | 98.18% | 1 |
| D-0093 | #6695 | array parameter with a size | the size names an earlier parameter | 335 of 500 | 63.37% | 3 |
| D-0094 | #6699 | cast to a union | static initializer | 500 of 500 | 99.40% | 1 |
| D-0100 | #6727 | array without a size | element with a comma in parentheses | 164 of 500 | 29.33% | 9 |
| D-0109 | #6809 | #pragma pack(pop, name) | pushes behind the one it names | 326 of 500 | 61.54% | 4 |
| D-0112 | #6890 | automatic array without a size | struct with an anonymous struct in it. Third, with: the anonymous struct's initializer has braces of its own | 105 of 500 | 18.04% | 16 |
| D-0112 | #6890 | automatic array without a size | struct with an anonymous struct in it. Third, without: the anonymous struct's initializer has braces of its own | 0 of 500 | none | insufficient evidence |
| D-0113 | #6912 | union with an unnamed bit-field in it | initializer without braces for it | 271 of 500 | 50.42% | 5 |
| D-0114 | #6913 | _Complex member | both parts in braces | 500 of 500 | 99.40% | 1 |
| D-0120 | #6956 | struct nested more than 32 levels deep | passed by value to another compiler's function | 481 of 500 | 94.47% | 2 |
| D-0121 | #6966 | more than 65,536 floating constants in a unit | none | 500 of 500 | 99.40% | 1 |
| D-0122 | #6967 | operands that aren't evaluated, 14 to 16 deep in each other | none | 87 of 500 | 14.66% | 19 |
| D-0125 | #6980 | , ## __VA_ARGS__ | macro call in the pasted argument | 500 of 500 | 99.40% | 1 |
| D-0128 | #7010 | static pointer that gets a string literal through a const pointer | observer: comparison with the literal's address | 336 of 500 | 63.58% | 3 |
| D-0131 | #7146 | intrinsic that isn't there (_mm_pause and six others) | none | 500 of 500 | 99.40% | 1 |

*Lower bound* is the exact one-sided 95% bound of the rate, and *contexts needed* what finds the defect with 95% probability at that bound.

- **28 of the 30 show in at least 17% of the contexts,** and 20 contexts would find any of them. The prediction was 20 of 30 with a lower bound of 1%.
- **Contexts alone never fail.** The control, an ordinary integer operation, had no failure in 3,000 contexts on R1, R2 and R3 with both drivers.
- **A third value decided in ten of the 30.**
  - Three were suspected and written down before the run. With them 60%, 100% and 21% of the contexts fail, and without them none of 1,500. The three intervals of the difference are far from zero.
  - In five more, one choice that the context drew decided nearly alone: a compound literal and not a variable (`D-0100`), a size with `sizeof` and not `n + 1` (`D-0093`), an integer member in front (`D-0113`), an automatic pointer and not
    a static one (`D-0128`), the values 1 to 1024 and neither 0 nor 2^62 and more (`D-0059`). It came from a list of two to eight, so chance found it. This is a look at the results afterwards, not a planned test.
  - Two hid behind a choice that wasn't on any list. `D-0023` shows five times in 500: only with the spelling `_Atomic(type)`, in a block, and with a value that doesn't fit into 32 bits. `D-0044` never shows. The template's long initializer had numbers of one and
    two digits, and the fault needs five digits or wider gaps between them (`{ 0, 1, 2, ... 29999 }` fails, 30,000 or 60,000 short numbers don't). By the protocol that is *insufficient evidence*, not a rate.
- **15 programs of `D-0089` are wrong on H too.** They are [#7184](https://github.com/buster14a/buster/issues/7184).
- **What it doesn't show.** The rows were chosen by someone who knew the defects. That a pair of rows finds a defect says nothing about whether a table would have had these rows.

## 5. What a case costs (B5)

6,000 fresh cases of each mode of `wf_gen`, one job on the quiet machine, in units of 200 cases (`pilot/costs.tsv`, by `scripts/costs.sh`; `scripts/childtime.c` adds up the CPU time of every child):

| Mode, driver | ms of CPU time a case | clang and gcc compile | Linking | Our compiler |
| --- | ---: | ---: | ---: | ---: |
| `init`, `buster-cc` | 1.85 | 64% | 31% | 3% |
| `init`, `buster-opt -O2` | 1.88 | 62% | 30% | 5% |
| `expr`, `buster-cc` | 2.42 | 76% | 21% | 2% |
| `expr`, `buster-opt -O2` | 2.38 | 75% | 21% | 3% |
| `wide`, `buster-cc` | 5.44 | 45% | 33% | 20% |
| `wide`, `buster-opt -O2` | 5.84 | 40% | 29% | 29% |
| A program in a unit of its own, two drivers | 122 | | | |

- **The prediction holds for `init` and `expr` and fails for `wide`.** There our compiler is asked again and again: 80 of the 6,000 cases are refused, and each refusal halves its unit until the case is alone.
- **What a day pays for.** The protocol gives a version 43.2 CPU hours a day for searching: 27 to 84 million cases in shared units, or 1.3 million programs in units of their own.
- **clang itself crashed** on `init` case 500,000,116 (clang 23.1.8, while it generated that case's function), and `wf_gen` gave up the run. The numbers come from cases that begin at 510,000,001. A search with new seeds has to survive that.

## 6. Code that nothing runs (B6)

Drivers of H with clang's source coverage ran the fixture suites, every C file of `src/samples/compiler` at five levels, the eight corpora, and the merge queue's fixed cases of the
generators. Not run by any of them:

| | Functions | Regions | Branches |
| --- | ---: | ---: | ---: |
| All of `src/buster/compiler/` | 218 of 5,334, 4.1% | 14,078 of 173,777, 8.1% | 22,401 of 117,272, 19.1% |
| The optimizer (`opt/`) | 151 of 1,628, 9.3% | 6,932 of 57,255, 12.1% | 9,013 of 37,492, 24.0% |
| The rest | 67 of 3,706, 1.8% | 7,146 of 116,522, 6.1% | 13,388 of 79,780, 16.8% |
| Left out by the fixture suites alone | 10.0% | 17.4% | 28.9% |
| Left out by the generators alone | 11.8% | 18.6% | 31.4% |

`coverage/files.tsv` has it by file, and `coverage/functions-not-run.tsv` names the functions (with those that a header gives to several files counted once a file).

- **The optimizer's own test programs aren't in this.** They compile its sources themselves (`wf_opt_b1_test`, `wf_opt_b2_test` and others), so its row is an upper bound. All 33 functions of `opt/period.c`
  belong to an option that only those tests turn on.
- Also left out: the sanitizer builds, `wf_equiv`, `wf_fuzz`, the linker, and one unit of the corpora (`raddbg_main.c`) that didn't compile in this set-up. The `options`, `driver` and `target` suites report failures with these drivers, since an instrumented
  driver writes a file of its own. Their code ran all the same.
- **Would code coverage have pointed at the defects?** For a third of them at most (`coverage/defects-new-code.tsv`, `scripts/coverage-old.sh`). R1 has 96 of the compiler's defects, and nobody had reported them yet. Its drivers were built with coverage and ran what 23 December had: R1's fixtures at five levels,
  R1's `wf_gen` with its gate's cases, Csmith's 160 seeds and the pinned corpora. Then each defect's program ran. **62 of 95 ran no counter that those tests hadn't run** (65%, 55% to 74%). 33 did (35%, 26% to 45%), three of them a whole function.
  - The fixture suites' own command lines are missing from the base, so 33 is an upper bound. The 96th program crashes before a profile is written.
  - *Control:* 215 of the 282 value fixtures that came after R1 run something that the base never ran, so the base doesn't know them.
  - *An earlier answer was wrong* (67 of 95): today's fixtures had been in the base. PROTOCOL.md's Changes say how.
  - By the rule that was fixed before this result, the ledger of untested regions doesn't steer the generators, since the lower end (26%) is below 50%. It lists untested code and helps to choose tests.

## 7. Generators that sessions wrote (`inventory/generators.tsv`)

331 Python scripts that draw programs, 22,777 lines under 242 names in 119 records of this repository, all since 17 December (at `0176b3b06b`). None is in Buster's repository or in CI. 58 have the name
`mutants.py`. The search looks at names and first lines, so the number is an estimate.

## 8. What references list about themselves (`inventory/surface.txt`)

`scripts/surface.sh` asks the installed clang 23.1.8, GNU ld and lld, in two seconds: 939 builtins, 361 attributes, 6,183 functions and 2,144 macros of `<immintrin.h>`, 4,804 flags, 412 predefined macros in C17 and 445 in C23, 246 and 293 linker options.

## Found on the way

- [#7184](https://github.com/buster14a/buster/issues/7184), a silent wrong result in `buster-cc` that nobody had reported. The first trial of the template of `D-0089` failed on H itself. A table of 27,540 atomic calls then showed how far it goes, in seconds.
- [#7185](https://github.com/buster14a/buster/issues/7185): some builtins' names compile without a call. The token fuzzer's pilot drew one, and one unit for each of clang's 939 builtins showed all 14.
- [#7186](https://github.com/buster14a/buster/issues/7186): `wf_gen replay` refuses every token that its `wide` mode prints. The attribution of the pilot's finds needed it.
- [#7199](https://github.com/buster14a/buster/issues/7199) and [#7200](https://github.com/buster14a/buster/issues/7200), from version 0's new seeds (section 3). Both are on R1 already.
- **A slow refusal, not reported:** an invalid program of `wf_tokfuzz` with 13 errors in a unit of some 200,000 tokens took both drivers 6.8 s on the busy container, and 0.1 s without the errors. Each further message seems to read the unit again.
- The first program of #6416 compiled at the revision that the report names. It broke on 28 December (#6669) and worked again on 30 December (#6997), while the report was open. No test noticed either.

## Running it again

```sh
export COV=~/cov BUSTER=~/buster                              # a disk with 10 GB, not /dev/shm, and a checkout with full history
scripts/build-tools.sh                                        # H's wf_gen, wf_calls, wf_tokfuzz, wf_opt_diff, wf_gates, and wf_gen_replay (#7186)
for r in 07992c42 703deb72 a59d6f22 00bf3038; do scripts/build-rev.sh $r; done
python3 scripts/run-programs.py results.tsv 07992c42 703deb72 a59d6f22 00bf3038   # 2: 4 minutes
scripts/build-fuzz.sh && python3 scripts/version0.py run v0 4                     # 3: 7.7 CPU hours. It skips shares that are done
python3 scripts/attribute.py v0 attributed && python3 scripts/version0-table.py v0 attributed/*.tsv   # 1 hour
python3 pairs/run.py pairs-out $(tail -n +2 pairs/pairs.tsv | cut -f1)            # 4: 40 minutes with three jobs
python3 pairs/summary.py pairs-out
scripts/costs.sh costs.tsv                                                        # 5: on a quiet machine
scripts/build-coverage.sh 00bf3038 && scripts/coverage.sh suites levels corpora generated report      # 6
scripts/coverage-old.sh build && scripts/coverage-old.sh base && scripts/coverage-old.sh control && scripts/coverage-old.sh programs && scripts/coverage-old.sh report
```

`$COV/inputs` needs the corpora of `fetch-pinned wavefront`.
