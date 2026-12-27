# Build times: two equal trees, and the rule that they led to

December 25, 2026, for [buster#6269](https://github.com/buster14a/buster/issues/6269) (Mod 1d of
[the restructuring](https://github.com/buster14a/buster/blob/main/docs/structure.md)).
`wf_bench --build-times` says whether a change makes the build slower. Here it compares two commits with the same tree
(`e91559581` and `69f824250`) on the 9700X, so it has to say no.

## 1. The first rule called equal trees slower

A round is four builds: base, head, head, base. The head counted as slower if the median ratio of five rounds was above 1 by
more than the median noise (how far the base's two builds were apart), in wall time or in CPU time. `raw/first.txt` has all
builds, made with toolchain `f6dd5c6aa12048f6`.

| Build | Wall time, base | Head / base, 95% interval | CPU time, base | Head / base, 95% interval | First rule |
| --- | ---: | ---: | ---: | ---: | --- |
| Clean, Release | 23.93 s | −0.04% (−2.00 to +1.92) | 142.9 s | −0.82% (−1.79 to +0.14) | |
| Clean, Develop | 17.52 s | +0.43% (−0.46 to +1.32) | 72.3 s | +0.07% (−0.23 to +0.37) | |
| A declaration in the shared header | 16.62 s | +0.01% (−0.35 to +0.38) | 38.5 s | +0.09% (−0.21 to +0.40) | |
| A declaration beside the arena's | 4.51 s | +0.12% (−0.09 to +0.33) | 25.7 s | **+0.33% (+0.28 to +0.37)** | **slower** |
| A function of the linker | 3.66 s | +0.10% (−0.49 to +0.69) | 14.1 s | +0.09% (−0.12 to +0.30) | |
| A function of the C compiler | 16.44 s | +0.08% (−0.28 to +0.44) | 32.5 s | −0.04% (−0.23 to +0.16) | |

- **It wasn't bad luck.** Twelve times are asked in each comparison, and "more than the noise" is a low bar. If the builds of
  these rounds trade places at random, the rule gives 1.4 false alarms for each comparison. With normal noise of 0.2% at least
  one time fails in 59% of all comparisons (`scripts/old_rule.py`).
- **The +0.33% is steady,** from +0.29% to +0.38% in all five rounds. The trees are equal, so it's something of the harness.
  The first build of a round was the cheapest there, and that is always the base's. That is a guess: one run can't tell the place from the directory.

## 2. The new rule

David approved it on December 25, and it was committed here before the first of its runs.

- **A round** is base, head, head, base, and every other one head, base, base, head.
- **A build passes** if the 95% interval (Student's t) of the rounds' mean ratio ends at +1% or below, in wall time and in CPU time.
- **It is slower** if that interval begins above +1%.
- **Anything else is undecided** and gets five more rounds, up to 15. What is undecided then doesn't pass.
- **What it gives up:** a build that is 0.5% slower passes. The table shows it, and what adds up over several steps is found by
  the two checkpoints after Mod 5 and Mod 10, which compare with the tree from before the restructuring.

By this rule ten of the twelve times above pass after five rounds, and the wall times of the two clean builds are undecided.

**What the second run has to show:** the same two trees, and every build passes. If one stays undecided after 15 rounds, or is called
slower, the rule or the harness isn't good enough yet, and this record says so.

## 3. The second run: the clean builds' wall time can't be decided

The same two equal trees, with the new rule, finished on December 26 at 03:16 UTC (`raw/second-report.txt`, `raw/second.txt`).

| Build | Wall time, head / base | CPU time, head / base | Rounds | Verdict |
| --- | ---: | ---: | ---: | --- |
| Clean, Release | +1.79% (+0.12 to +3.46) | +0.19% (−0.18 to +0.55) | 15 | **undecided** |
| Clean, Develop | +0.03% (−1.18 to +1.23) | +0.19% (−0.05 to +0.43) | 15 | **undecided** |
| A declaration in the shared header | −0.06% (−0.51 to +0.39) | −0.18% (−0.46 to +0.11) | 5 | passes |
| A declaration beside the arena's | −0.10% (−0.95 to +0.76) | −0.05% (−0.91 to +0.81) | 5 | passes |
| A function of the linker | −0.34% (−0.73 to +0.05) | −0.18% (−0.61 to +0.25) | 5 | passes |
| A function of the C compiler | −0.08% (−0.35 to +0.19) | +0.00% (−0.20 to +0.20) | 5 | passes |

**By section 2 the rule isn't good enough yet.** Nothing equal is called slower any more, all CPU times pass, and so do the edits. But the wall time of a clean build scatters by 3.0% (Release) and 2.2% (Develop) from round to round. To pass equal trees nearly always it would need about 60 to
150 rounds, which are one to four hours of the 9700X for one comparison.

**Where it comes from,** by ninja's logs of eight Release builds (`raw/clean-builds.txt`):

- **Release:** the wall time ends with one compile, `buster_ld.c`, which takes 18 s. Ninja gives it a slot only 3.8 to 5.5 s after the start, since it orders jobs by the steps behind them and not by their length. When it starts decides when the build ends.
- **Develop:** what lasts longest is the compile of `buster-wf-opt`. It starts at once, and takes 17.2 or 18.0 s.
- **What doesn't help:** one thread for each core (`taskset -c 0-7`): 23.5 to 24.8 s, as before. A duration for `buster_ld.c.o` in ninja's log beforehand: ninja started it as late as before.

**On the side:** if `buster_ld.c` started first, a clean Release build could be about 3.5 s shorter than its 23.5. The next chain of jobs ends at 19.4 to 20.2 s. That is something for Mod 4, which writes the build's table.

What to do about the clean builds' wall time was David's decision (section 4).

## 4. The rule for the clean builds' wall time

**David decided on December 26:** the wall time of a clean build may stay undecided. After 15 rounds its CPU time then decides alone, and the report says *wall time open*. A build whose wall time is shown to be more than 1% slower fails as before. Nothing changes for the CPU times and the edits.

**What the rule finds,** with the scatter of section 3 and normal noise:

| The wall time is slower by | Release: found, open, passes | Develop: found, open, passes |
| ---: | ---: | ---: |
| 0% | 1%, 70%, 29% | 0%, 55%, 45% |
| 2% | 29%, 70%, 1% | 45%, 54%, 0% |
| 3% | 72%, 28%, 0% | 93%, 7%, 0% |
| 4% | 96%, 4%, 0% | 100%, 0%, 0% |

**The samples of section 3 pass by it,** all six builds, two of them with an open wall time. But the rule was made after them, so they prove little. The same two equal trees run once more with the tool of buster `9f6d07e9b`. This was committed before the first of these builds. What has to come out: no build is slower or
undecided. An open wall time of a clean build is a result, and by the table it is the usual one.

## 5. The third run: both trees pass in every build

The run ended on December 27 at 03:07 UTC (`raw/third-report.txt`, `raw/third.txt`). It has what section 4 asked of it: no build is slower or undecided.

| Build | Wall time | CPU time | Rounds | |
| --- | ---: | ---: | ---: | --- |
| Clean, Release | +0.05% (−1.63 to +1.73) | +0.16% (−0.13 to +0.46) | 15 | passes, wall time open |
| Clean, Develop | +0.76% (−0.01 to +1.53) | −0.15% (−0.47 to +0.17) | 15 | passes, wall time open |
| A declaration in the shared header | −0.05% (−0.45 to +0.35) | −0.01% (−0.19 to +0.17) | 5 | passes |
| A declaration beside the arena's | −0.03% (−0.34 to +0.29) | +0.08% (−0.26 to +0.43) | 5 | passes |
| A function of the linker | +0.01% (−0.34 to +0.35) | +0.01% (−0.16 to +0.19) | 5 | passes |
| A function of the C compiler | −0.03% (−0.22 to +0.15) | +0.02% (−0.19 to +0.23) | 5 | passes |

- **Both clean builds ended with an open wall time,** as section 4 expected for most comparisons. Neither ratio of the second run came back: Release read +1.79% there and Develop +0.03%.
- **The edits and all CPU times** passed in this run and in the second one. All the edits needed only five rounds, in both.
