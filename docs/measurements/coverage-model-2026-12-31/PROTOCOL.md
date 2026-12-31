# Protocol: how Buster's test generators are measured

This file was pushed before anything in this record was measured. It has two parts. Part A holds for every later comparison of two versions of the
generators and of the search that runs them. Part B fixes the pilots of this record. The design that it belongs to is buster's `docs/coverage-model.md`, tracked in
[buster#5715](https://github.com/buster14a/buster/issues/5715). Part A is the protocol of the
plan that the owner reviewed four times and cleared on 31 December 2026. Part B's details were written after that.

A change after the first push gets an entry in [Changes](#changes): the date, the reason, and which results had been seen by then.

## Part A. The rules

### A1. Defects

- A **defect** is one root cause of: wrong code or a wrong object for valid C, a crash or a hang, a limit that is exceeded without a refusal by name, a missing diagnostic that C17 5.1.1.3 requires, refused valid C17, or a wrong link.
  A missing extension, builtin, flag or optimization is a **gap**, not a defect. An extension that is accepted without its meaning is a defect.
- A defect gets an ID, `D-0001` and up, when a report is confirmed. That takes a program, the behaviour that is wrong, and the clause or the references that say so. The ID doesn't depend on a fix.
- **Provisional** until its cause is known, then **confirmed**. Provisional ones count, and every result is also given without them.
- IDs are never reused. If two turn out to have one cause, the later one points to the earlier one. If one has two causes, it is split into new IDs that point back. All counts are made from the list, so they follow.
- One pull request can fix several defects, and one defect can take several pull requests.
- **Attribution.** A failing program belongs to the defect whose fix makes it pass. Without a fix it belongs, provisionally, to the defect that has the same behaviour at the same place in the code.

### A2. Populations

Three populations, reported apart and never added up. Compiler and linker defects are apart, too.

| Population | Enters by | Clock starts | Result |
| --- | --- | --- | --- |
| Stopped | CI finds it on a head or a candidate of a pull request, and it isn't in what merges | The first run on that revision | Count by gate, and prevention |
| Introduced | Its merge lies in the window. The snapshots narrow that to six hours, then its program is bisected | That merge | Share first reported automatically within 24 hours, and within 1, 6 and 72 |
| Older | It was on main before the window and is reported in it | The window's start | Share first reported automatically, and the CPU hours that it took |

*Automatic* means a scheduled job or the merge queue. A person or an agent session that runs a tool isn't automatic. What a session finds on its own machine before a push can't be seen and isn't counted.

**Prevention** is counted by pull request, not by run. Of the defects written in pull requests that merged in the window, it is the share that CI stopped before the merge.

- However many heads and candidates a pull request has, a defect in it counts once. A pull request that replaces another is the same change.
- Merged after a correction: stopped. Merged with the defect still in it: introduced, also if a run had shown it.
- Abandoned: listed apart, outside the share, since nothing merged. Still open at the scoring: carried to the next cohort.

### A3. A cohort's calendar

- 7 days in which defects enter, then 7 days in which anyone may still find what was introduced. Snapshots go on for an eighth day, so that the last merges get theirs. The scoring comes after both.
- What is found later is listed as late and doesn't change the score.
- A defect counts for a version only if that version was frozen before the defect was reported. A cohort that informed a version never judges it.

### A4. Two measures

1. **Operational.** What the service does, by population. It never compares versions, since only one of them can report first.
2. **Comparative.** Two versions, both frozen before the cohort begins, run independently on the same snapshots of main with equal budgets. The defects come from every source: people, sessions, the queue, the search and both versions. For each one the record says which version found it within its deadline:
   the first four snapshots that contain it for an introduced defect, all that contain it in the 7 days for an older one.

| | New finds it | New doesn't |
| --- | --- | --- |
| **Old finds it** | both | only old: a loss, explained one by one before the new version replaces the old |
| **Old doesn't** | only new: a gain | neither, with the reason |

The reasons for a miss: no row in the tables, not generated, another translation outcome than expected, not exercised, not observed, not exposed, not enough time.

**Exposure.** A snapshot of main is taken every six hours, and its drivers are kept until the scoring. Each defect's program runs on every snapshot, which shows whether the snapshot has the defect. Its exposure is the CPU time that each version had on those snapshots, the same for both.

- Defects with their deadline's full budget go into the table. Those with less go into a table of their own.
- A defect that no snapshot has is **unexposed**. It is listed apart, never as "neither", and stays in the operational results.
- The times from a *report* to a fix only helped to choose six hours. Exposure is from introduction to fix, and it comes from running the program on the snapshots and from nothing else.

**Stopped defects** aren't on main. They are compared on their own revisions: both versions' queue lists run on the head or the candidate that had the defect, with the queue's budget. The pull request, head, base and tree hash are kept, so that it can be built again.

### A5. Compute

- **A version** is one hash over the tools' commits, the tables, each tool's share of CPU, the compiler configurations and their shares, the limits, and the rule for seeds.
- **Fresh seeds** are a rule for searches that discover. There, replaying a defect's own program or a frozen case isn't a find. Frozen lists and exact replay stay for the queue, for containment (A7) and for comparing queue lists. A frozen queue test that catches a new regression counts as prevention.
- **Guaranteed:** two jobs an hour with 4 CPUs for 30 minutes, 96 CPU hours a day as allocated. A comparison takes all of it: 48 a day for each version, 43.2 for the search (10.8 a snapshot) and 4.8 for shrinking.
- **One machine for both.** Each job runs both versions, half its time each, in alternating order, since runners differ in their CPUs.
- **Spare:** up to six more jobs an hour while the merge queue is empty. They run only the version in service and count only for the operational measure.
- **Three stores that never mix during a cohort:** the old version's, the new version's and the operational search's, each with its corpus, seeds, finds and list of known failures. Both versions start from corpora made from the same fixtures, named by their hashes, and every later entry is recorded with its time.
  Nothing goes from the operational search into either version. A snapshot's finds are published once both versions have finished it, and count as automatic reports from then on.
- **Charged to the budget:** generating, the reference compilers, our compilers, linking, running, and time-outs in full. **Not charged, but listed:** building a snapshot's drivers, and attribution.
- **Detection** is the first failing program, before shrinking, by CPU time and by clock. A compile that runs out of time where clang doesn't is a candidate.

### A6. Statistics

- **One share:** Wilson's 95% score interval.
- **A paired difference:** Newcombe's hybrid score interval for paired proportions (R. G. Newcombe, Statistics in Medicine 17, 1998, 2635 to 2650, method 10), at 95%.
- **A single rate's bound** in the pilot on pairs: exact one-sided 95% Clopper-Pearson bounds.
- **The decision rule.** A gain is claimed only when the lower endpoint of the 95% confidence interval for the paired difference, new minus old, is greater than zero. A loss is claimed only when the upper endpoint is below zero. Otherwise no difference is claimed. The four-way table is given in every case.
- `scripts/intervals.py` computes all three and checks itself against published values.

### A7. When a new gate may replace an old one

Both run until these two hold:

- **Containment, one by one.** For each defect ID, affected revision and compiler configuration (driver, level, host version) that the old gate catches, the new one catches it as well. The same holds for each planted fault. Finding another defect on the same revision doesn't count.
- **Each archived expectation of the old gate** has a successor in the new one, or a written disposition that a review has accepted.

### A8. When something goes wrong

- A version that has to be changed during a cohort ends its comparison. The cohort then counts only for the operational measure.
- Fewer than 50 exposed defects after 7 days: 7 more days, decided from that count alone, before anyone sees the table.
- Failing programs that nobody has judged by the scoring are counted and shown for each version. They are neither defects nor dropped.
- A lost or half-run snapshot counts for neither version.

## Part B. The pilots of this record

They run in a cloud container (4 virtual CPUs, Intel Xeon at 2.60 GHz, 15 GB, Ubuntu 24.04, clang 23.1.8, gcc 13.3.0, Csmith 2.3.0). Nothing here is a timing of Buster. CPU time is only used as a budget and for the shares of a tool's own cost. None of the pilots is one of the two measures of A4.

**Revisions.** The last merges on main of three days (UTC), and the newest main when this was written:

| Name | Revision | Merged |
| --- | --- | --- |
| R1 | `07992c42` | 23 December, 23:18 |
| R2 | `703deb72` | 27 December, 23:39 |
| R3 | `a59d6f22` | 29 December, 23:23 |
| H | `00bf3038` | 31 December, 07:13 |

### B1. The issues by kind

- **Population:** every issue of buster14a/buster created from 17 December 2026 to the moment of the query, without pull requests.
- **Classes:** wrong result (silent), optimizer wrong or crashing, invalid program accepted, valid C17 refused, limit or crash or superlinear cost, message or line, linker defect, gap (extension, builtin, intrinsic, attribute, flag, C23), missed optimization, optimizer falls back to `-O0`, planned work or study, tests or CI or tools, other. `scripts/classify.py` gives one by the title, with a table of
  corrections made by reading.
- **Check:** 100 issues, `random.Random(20261231).sample(sorted(numbers), 100)`, are read in full. For each: is the class right, and does the issue have more than one part? The error rate is given with Wilson's interval. The classes stay as they were before the check, so that the rate describes them.
- The check says how far the counts can be trusted. It is no basis for closing an issue.

### B2. The development set

- **Members:** the 129 reports of defects filed since 24 December 2026 that were read for the design, 102 of the compiler and 27 of the linker. They chose the design's tables, so nothing measured on them is evidence for the tables.
- **A program each,** from the report where it has one, as a script that judges itself: exit 0 for right, 1 for wrong, 2 for a run that can't say. What is right comes from the clause or from clang's and gcc's answer, never from Buster.
- **Where it shows:** every script runs on R1, R2, R3 and H. A defect that shows on none of R1 to R3 gets a build of its own, the first parent of its fix, or is left out by name.
- **After its fix:** a script of a fixed defect must be right on H. One that isn't is listed.
- **IDs** are given in the order of the reports. Joined and split ones are listed.

### B3. Version 0, today's tools

- **Version 0** is `wf_gen`, `wf_calls`, `wf_tokfuzz`, `wf_opt_diff csmith` and the libFuzzer target. The first four are built from H. The fuzz target is each revision's own, since it contains the compiler.
- **Seeds come from the revision under test.** `wf_tokfuzz`'s units and libFuzzer's first corpus are the revision's own fixtures, never later ones: H's fixtures have the regression tests of these very defects.
- **Budget:** for each of R1, R2 and R3, five seeds of 30 CPU minutes. Each tool has a fifth, 6 minutes, split evenly between its modes and configurations: `wf_gen` init, expr and wide, each with `buster-cc` and `buster-opt -O2`; `wf_calls` base, v3 and v4.
- **Fresh cases:** seed S of revision number N starts at case 100,000,000 × N + 10,000,000 × S + 1, for Csmith at seed 1,000,000 × N + 100,000 × S + 1. `wf_tokfuzz` and libFuzzer get 1,000 × N + S as their seed.
- **CPU time** is the user and system time of the tool and its children. A run in progress when the budget ends is finished and charged. Shrinking isn't part of this pilot's budget.
- **A find:** a program on which clang and gcc agree (for Csmith clang at `-O0` and `-O2`) and the driver doesn't; a refusal of what they accept; a crash, a hang or a sanitizer report. A difference between the two drivers in `wf_tokfuzz` is a candidate until clang shows which one is wrong.
- **Attribution** by A1: the merge between the revision and H that makes the program pass, found by bisecting builds, and the defects that this merge fixed.
- **Results:** for each revision and seed, the defects of the development set that it has and the ones found, with Wilson's interval for each seed and the spread over the seeds. Each miss gets a reason. Finds outside the development set are listed.
- **Limits:** the tools were extended while these defects were found and fixed, so the shares may flatter them.

### B4. Pairs

- **Sample:** 30 of the compiler's defects that have a working script on R1, R2 or R3, `random.Random(20261231).sample(sorted(ids), 30)`.
- **Written down before the run** and pushed as `pairs/pairs.tsv`: each defect's two rows, or its only one, and a suspected third factor.
- **Contexts:** `pairs/contexts.py` draws everything that the two rows leave open, each choice with equal weight unless the table in the file gives another: the types and values of free operands; their form (constant, local, parameter, global, `volatile`, member, element, pointed to, returned by a call); up to four pending operands; up to three statements before and after; the depth of blocks and loops around it; static or
  not; the wrapper (none, parentheses, a cast to its own type, a comma expression). Its hash is in the results.
- **500 contexts for each defect,** on the latest of R1 to R3 that shows the defect, with the driver and level of its report.
- **A hit:** the affected revision is wrong by the references, and H is right on the same program. A program that the references refuse, or on which they differ, is drawn again and counted.
- **Target:** 95% detection. **Outcomes:** with hits, the number of contexts that a pair needs at the lower bound of its rate. Without hits, *insufficient evidence*: the rate is below 0.6% in these contexts, and nothing is said about a sufficient number.
- **A third factor:** where one was written down, 500 contexts with it and 500 without, the rest drawn alike. The result is its effect in the sampled contexts, with Newcombe's interval for two independent proportions (1998, method 10 of the companion paper on unpaired data). It isn't a proof that the factor is always needed.

### B5. Costs by family

`wf_gen`'s three modes, 6,000 fresh cases each with `buster-cc` and with `buster-opt -O2` of H, one job. CPU time per 1,000 cases, split into generating and judging, clang, gcc, our compiler, linking and running, by wrappers that add up each child's time.

### B6. Code that nothing runs

Drivers of H with `-fprofile-instr-generate -fcoverage-mapping`, over the fixture suites, the cases of `known.tsv`, and the corpora that can be fetched here. By file of `src/buster/compiler/`: functions, regions and branches that nothing ran. Which inputs were left out is said.

### B7. Predictions

Written before the measurements, and set beside the results in any case:

1. B1: at most 10 of the 100 classes are wrong.
2. B2: at least 110 of the 129 reports get a script that is wrong on one of R1 to R3 and right on H if fixed.
3. B3: no seed finds more than 15% of the compiler's defects that its revision has.
4. B4: at least 20 of the 30 pairs have a rate whose lower bound is 1% or more.
5. B5: the reference compilers take more than half of the CPU time in every mode.
6. B6: between 10% and 30% of the regions of `src/buster/compiler/` aren't run by anything.

## Changes

- **31 December 2026, 07:40 UTC, B1.** The protocol says that the 100 issues are read in full. 43 of them, which their title and the first 760 characters of their text show to be planned work or tools, were read only that far, since their class doesn't depend on the rest. Their number of parts is
  a lower bound. The other 57 were read without their code blocks, up to 1,500 characters. Seen by then: the 100 excerpts, on which 19 classes looked wrong. The rest of the text changed none of these 19 judgements.
- **31 December 2026, 07:45 UTC, B3.** Details that the protocol left open, fixed before the run (`scripts/version0.py`): each share runs in pieces until its CPU time is spent, `wf_gen` 1,000 cases a piece (`wide` 400), `wf_calls` 100, `wf_tokfuzz` 600 mutants, Csmith 10 programs.
  `wf_tokfuzz`'s piece K has the seed (1,000 × N + S) × 1,000 + K, and its units are the revision's own value fixtures. libFuzzer keeps its corpus over a run, and starts again after a crash with 100,000 more as its seed. Its limit for one input is 20 seconds, not CI's 5, since this machine is slower.
  Csmith is installed after all. Seen by then: one trial of each tool on R1 to test the harness, with 400 cases each of `expr` and `wide`, 60 calls, 6 Csmith programs and 300 mutants, all with other numbers than the run has or from its first piece (`expr` and `wide` 110,000,001 to 110,000,400).
- **31 December 2026, 07:56 UTC, B3.** `version0.py` took the names of `wf_calls`' wrong programs apart at spaces, but they are separated by commas. Corrected while the first shares ran. No share of `wf_calls` had begun, and each share reads the script anew. Seen by then: the first three shares, all of `wf_tokfuzz`.
- **31 December 2026, 08:20 UTC, B4.** Details that the protocol left open, fixed before the run on an affected revision (`pairs/pairs.tsv`, `pairs/pairs.py`, `pairs/run.py`):
  - *The sample* comes from 99 of the 104 compiler defects. Five were left out: 6565 has no C program, and 6254, 6307, 6334 and 6637 are right on R1 to R3, since they came and went between two of them.
  - *Two of the 30 are still open* (`D-0109`, `D-0131`), so H is wrong too. There a hit is a program on which the revision and H are both wrong by the references.
  - *`D-0114`* has clang alone as its reference, since the braces around both parts of a `_Complex` are clang's extension. gcc gets `-fno-stack-protector`, which Ubuntu's turns on.
  - *`D-0122`* (exponential time) is a hit if the revision takes more than 0.2 s and more than ten times H's time, the least of three compiles each.
  - *The driver* is `buster-cc` where the report has it, and `buster-opt -O2` otherwise.
  - *A control* that the protocol didn't have: 500 contexts around an ordinary integer operation, on R1, R2 and R3 with both drivers. It shows how often the contexts alone fail.
  - Seen by then: 8 to 32 contexts of each template on H, with other seeds (`trial/`). Three templates were repaired (a macro had the name of the context's function, a chain of 16,000 redeclarations took clang seconds, and gcc's stack protector showed among the undefined symbols).
    One of these programs failed on H and gave [#7184](https://github.com/buster14a/buster/issues/7184), a defect that nobody had reported.
- **31 December 2026, 08:36 UTC, B6.** A measurement that the protocol didn't have, added after B6's result (8.1% of the regions aren't run): whether the defects of the development set run code that no test had run. `scripts/coverage-old.sh` builds R1's drivers with source
  coverage, runs R1's fixtures, the eight corpora and the generators' fixed cases, and then each program that is wrong on R1 with a profile of its own. The fixture suites' own command lines aren't in it, so the share of defects with new code is an upper bound.
- **31 December 2026, 10:20 UTC, B6 and B3.**
  - *The measurement added at 08:36 is withdrawn.* It asked whether defects ran code that no test of R1's day had run, and its base was wrong: today's `wf_gates` compiled today's value fixtures with R1's drivers (310 files of that directory came after R1, many of them regression tests of these defects), and
    `wf_calls`, `wf_tokfuzz` and `wf_gen`'s `wide` mode are newer than R1 as well. It is made again with R1's own fixtures, R1's own `wf_gen` (`init` 1 to 2,000, `expr` 1 to 6,000), Csmith and the pinned corpora, and without any unit under `src/samples/compiler/`.
  - *A rule for its use, fixed before the new result:* if the lower end of the 95% interval of the share of defects that ran new code is above 50%, the ledger of untested regions steers the generators as well. Otherwise it only lists untested code and helps to choose tests.
  - *Version 0's pilot is run again from the start,* with the same revisions, seeds, shares and tools. The container restarted at 09:43 UTC and lost its results, which were in memory. Seen by then: all of seed 1 (3 of 96, 2 of 73 and 2 of 21 defects found) and the counts of seed 2's finds. The attribution now tries the
    22 merges that the first run had led to before it bisects. Each find is still checked on the merge and on its first parent.
- **31 December 2026, 12:30 UTC, A5 and A7.** The owner asked whether this takes [buster#7187](https://github.com/buster14a/buster/issues/7187) into account, the plan for one `buster` executable with one engine, in which `buster-cc` and later `buster-opt` go away. Three rules follow. None changes a pilot, since they test the programs of their day.
  - *A configuration is a mode:* the level, `-march`, PIC or PIE, and the host version. It isn't a program. Defects, containment (A7) and each version's shares (A5) are recorded by mode. Today `buster-cc` is the mode `-O0`, and `buster-opt` has the others.
  - *A snapshot brings the command for each mode,* and the tools take these commands. So a program can be renamed or joined within a cohort without changing a version.
  - *Our own drivers are no reference for each other.* A find needs clang, gcc or the clause that says so. 85 of the 103 compiler defects of the development set are in both drivers, and with one front end there is little left to compare.
- **31 December 2026, 13:50 UTC, B3.** What the second run did differently from the protocol, and what was decided after seeing its finds:
  - *It was stopped once* by the container's limit of two hours for a program, with 143 of 180 shares done. The shares that were under way began again from nothing, with the same programs.
  - *Two rows of `pilot/version0-matches.tsv`* (`D-0016`, `D-0115`) were added after reading the programs behind merges that fixed a defect of the set. Five more such merges had finds that are something else, and got no row.
  - *A judge for libFuzzer's inputs* was added to `scripts/attribute.py` before its only find was judged.
