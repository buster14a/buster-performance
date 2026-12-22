# Merging string literals on the lanes (buster#5898), 2026-12-22

[buster#6021](https://github.com/buster14a/buster/pull/6021) replaces the serial pass behind `--merge-strings`, which
merged nothing in a PIE, with a round of the link's lanes that merges every literal. This record holds its gate on the
9700X. #5898 asks that:

- `--merge-strings` costs at most 4 ms on one lane (6.5 for buster's own objects) and 2 ms on default lanes;
- default links stay within +1% of main's, at the upper end of the 95% interval;
- the merged strings are the size of mold's.

## Result

**All three are met on all five inputs**, the time limits at the upper ends of the 95% intervals. The merged strings are
LLD's size but for 4 bytes and 1, and the size that #5898 gives for mold on the C program.

Whole processes, wall time, ms. "Default" is the PR against main without the option; "merging" is the PR with
`--merge-strings` against the PR without it.

| Input | Lanes | main | this PR | Default, 95% (limit: up to +1%) | Merging adds, ms, 95% | Limit |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 512 C objects, `-O2` | one | 43.55 | 43.47 | −0.17% [−0.35, +0.01] | +2.23 [+2.14, +2.31] | 4 |
|  | default | 17.16 | 17.15 | −0.06% [−0.45, +0.28] | +1.03 [+0.96, +1.12] | 2 |
| 512 C objects, `-O2 -g` | one | 66.73 | 66.98 | +0.37% [−0.18, +0.79] | +2.50 [+2.18, +2.77] | 4 |
|  | default | 26.42 | 26.36 | −0.23% [−0.79, +0.27] | +1.02 [+0.88, +1.16] | 2 |
| buster's 45 objects, static `-g` | one | 57.25 | 57.17 | −0.14% [−0.20, −0.07] | +4.55 [+3.68, +5.06] | 6.5 |
|  | default | 26.83 | 26.82 | −0.03% [−0.54, +0.44] | +1.24 [+1.12, +1.39] | 2 |
| 128 C++ objects, `-O2` | one | 29.22 | 29.23 | +0.03% [−0.11, +0.16] | +0.17 [+0.14, +0.22] | 4 |
|  | default | 10.57 | 10.52 | −0.57% [−1.06, −0.11] | +0.18 [+0.13, +0.23] | 2 |
| 128 C++ objects, `-O2 -g` | one | 157.35 | 157.57 | +0.14% [−0.13, +0.43] | +0.32 [−0.80, +1.19] | 4 |
|  | default | 53.24 | 53.27 | +0.05% [−0.46, +0.40] | +0.39 [+0.22, +0.63] | 2 |

`convert.debug`, the step that merges the debug sections' strings in default links, on one lane, ms:

| Input | main | this PR | 95% | first build | second build |
| --- | ---: | ---: | ---: | ---: | ---: |
| 512 C objects, `-O2 -g` | 9.21 | 9.24 | +0.28% [−0.27, +0.73] | +1.48% | +1.20% |
| buster's 45 objects | 7.60 | 7.60 | +0.03% [−0.01, +0.08] | +0.82% | +1.14% |
| 128 C++ objects, `-O2 -g` | 56.98 | 57.02 | +0.07% [+0.02, +0.14] | +0.81% | +2.12% |

## Three builds

The PR was measured whole three times, because the first two builds slowed that step, which #5898 asks to leave as it was:

1. `d9f6aeac18` (`results-1-d9f6aeac1`). Every limit met, but `convert.debug` was 0.8 to 1.5% slower on one lane: the
   kernel that it shares with the literals did their alignment's work for each string.
2. `851df4e702` (`results-2-851df4e70`). The same function compiled for a constant alignment of 0. It was still 1.1 to 2.1%
   slower, with 0.26% fewer instructions in the C++ program's link (`results-2-perf`): the compiler had arranged the function
   otherwise. One default row's interval passed the limit: the C++ program with `-g` on one lane, +0.5% [+0.0, +1.2].
   This set has one hold for each of the two inputs without debug information.
3. `7babf97196` (`results-3-7babf9719`), the result above. The one-lane kernel is main's text again and compiles to main's 1,881
   instructions (`scripts/dis.sh`); aligned pools take the path of several lanes on one lane too.

In the third, two default rows on one lane had intervals wider than the limit after the two holds planned: buster's objects,
+0.11% [-1.27, +1.26], and the C++ program with `-g`, +0.22% [-0.45, +1.21]. Each got two more holds of that row alone
(`c` and `d`, `scripts/hold1.sh`), decided on and sized before they ran, and the table pools all four.

## What was run

- **Base:** main `c574726fc2`. **Head:** `7babf97196`, with that main merged in. The PR's later commits change tests and docs,
  and merge main with #5998, whose linker changes are in both sides: the kernel is still main's code there, and default
  links main's bytes. Both built for znver5 with CI's toolchain in a container and shipped. `scripts/pad4.sh` links the
  same object again with 16, 32, 48 and 64 bytes before its code and 65 times that before its read-only data, so that both
  builds are timed at every 16-byte offset in a 64-byte line and with their literals at four places in a page.
- **Inputs:** #4273's five large ones (`~/buster-fast-bench/5846-claude`): 512 C objects and 128 C++ objects, each at `-O2`
  and `-O2 -g`, and buster's own 45 objects, static, `-g`.
- **Runs:** two holds an input, their rounds fixed before the first (`scripts/queue.sh`'s arguments: 17 to 40 rounds on one
  lane, 78 to 260 on default lanes, a hold). Each round runs every configuration once in a new order, deals the output
  files out by that order, and waits on another core (`scripts/hold.sh`, `scripts/gate6.c`).
- **Statistics:** `scripts/ci.py` and `scripts/debugstep.py`: medians over the rounds at each offset, averaged over the four,
  and 95% intervals from resampling the rounds.

## The merged strings' sizes

By `-Map`, against LLD's (`ld.lld -O1`), in a container:

| Input | Alignment 1 | 16 | Others |
| --- | ---: | ---: | --- |
| C programs | 1,662,507 | | |
| C++ programs | 35,782 | 201 | |
| buster's objects | 1,689,598 | 28,531 | 2: 22, 4: 23, 8: 18,015, 32: 1,115 |

LLD's are the same but for buster's at 16 and 8, 28,535 and 18,014: the last string isn't padded, and theirs is another.
The first is the size #5898 gives for mold.

## Other checks

- `scripts/dbg.py`: the debug information's addresses of literals name the same strings in the merged and the unmerged
  link: 104,449 in the C program with `-g`, 6,494 in the C++ one, and 216,922 of 216,926 addresses into `.rodata` in
  buster's, whose other four are of byte tables without a NUL.
- `scripts/er.py`: with `--emit-relocs`, all 205,099 relocations to `.rodata` in the C program agree with their fields.
- `scripts/odd.py`: none of the 380,811 references through a section's symbol in buster's objects, nor of their 24,237
  symbols in such sections, needs a section's own bytes.
- `scripts/mut_lit.py`: 20 planted faults; `test-foreign` fails on 19. The other is in the importer's slower path, which only
  runs for an object that it then refuses. One in the alignment passed once one lane and several shared a path; the
  kernel's test now takes its rule one string at a time at an alignment too, and fails on all four of those.
- Memory, Address and ThreadSanitizer: `test-foreign`, `test-executable` and `test-import`. Thread found a race on an error
  field, fixed in `561ac8e5a`.
- Buster linked by itself with `--merge-strings --dedup-unwind` passes `test-link`, `test-executable`, `test-import`,
  `test-profile` and `test-lanes`.

The Python here is for this record alone.
