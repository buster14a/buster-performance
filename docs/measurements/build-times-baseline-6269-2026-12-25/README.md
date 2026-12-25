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
