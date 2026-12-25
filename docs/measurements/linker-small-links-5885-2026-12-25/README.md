# Faster small links, and a refused fixup past symbol 255 (buster#5885): the final comparison, 2026-12-25

[buster#6385](https://github.com/buster14a/buster/pull/6385) at `a6835941d` against its merge base with main, `e91559581`, on the Ryzen 7 9700X
(`benchpress`). [The first record](../linker-refused-fixups-5885-2026-12-25/README.md) has the head before the last two commits, `e5a64e940`, whose
smallest link on one lane was over the 1% gate. Those commits save time in every dynamic link.

## Result

- **The gate passes:** all 20 rows of whole links are within 1%, and none is open. No relink is slower, every relink takes main's path, and every output
  is the same file.
- **Dynamic links are faster:** the smallest program by 4.7% on the default lanes and 6.9% on one lane, SQLite by 1.2% to 3.8%, the RAD Debugger by
  1.1% and 2.4%. The big static ones are level.

| Input | Default lanes | One lane |
| --- | ---: | ---: |
| the smallest program, PIE (`hello_pie`) | 0.953 [0.949, 0.957] | 0.931 [0.926, 0.935] |
| the same, static | 0.999 [0.995, 1.003] | 0.999 [0.996, 1.001] |
| SQLite `-O2` | 0.970 [0.967, 0.973] | 0.962 [0.958, 0.966] |
| SQLite `-O2 -g` | 0.988 [0.983, 0.994] | 0.969 [0.966, 0.973] |
| RAD Debugger `-O0 -g` | 0.989 [0.985, 0.993] | 0.976 [0.974, 0.978] |
| 512 C objects `-O2` | 0.990 [0.982, 0.998] | 1.000 [0.999, 1.001] |
| 512 C objects `-O2 -g` | 1.002 [0.995, 1.008] | 1.000 [0.998, 1.001] |
| buster's 45 objects, static `-g` | 0.997 [0.991, 1.003] | 1.000 [0.998, 1.001] |
| 128 C++ objects `-O2` | 0.999 [0.992, 1.006] | 1.000 [0.999, 1.001] |
| 128 C++ objects `-O2 -g` | 1.001 [0.996, 1.005] | 1.002 [1.000, 1.005] |

`results/gate/report.md` is the tool's report, with main against itself and the relinks.

## One relink measured again

A letter of a string in one of buster's own objects read 1.100 [1.030, 1.175] in the gate, and main against itself 1.078 [0.979, 1.187]. The tool
doesn't call that slower. It has four daemons of each build, though, and two daemons of one build differ by 20% for as long as they live, so the relink
was repeated with fresh ones: `scripts/relinks.sh rl4 90 21 1:2` of the first record, on these builds, one hold, with its length and seed set before.
Head against main over 140 sets of two daemons of each build:

| | Main | Head / main |
| --- | ---: | ---: |
| Time | 305 us | 0.986 [0.960, 1.012] |
| The daemon's instructions, user mode | 857,469 | 1.000 [0.999, 1.002] |
| The daemon's cycles, user mode | 462,510 | 1.014 [0.995, 1.033] |
| The daemon's cycles, kernel | 397,766 | 1.006 [0.999, 1.013] |

## Where the time went

`hello_pie` on one lane, by single-stepping the link in a container (`scripts/step.c`, `count.sh`): 1.366 M user instructions before the two commits and
1.009 M after, not counting glibc's scan of the environment and the clearing of pages.

- **Common names from the shorter side.** To export what a needed library defines too, the linker looked each of the library's exports up in the
  program's names, 3,100 times for libc. With fewer names than exports it looks the names up in the library's index.
- **Inputs before options.** `-lNAME`, `-LDIRECTORY`, `--as-needed` and `--no-as-needed` went through every option's spelling, 2,700 calls of `strcmp`.

`scripts/fuzz.py` gave 24,000 random option lines to the linkers before and after: the same exit status, messages and output for each. The 299 lines
that ask for `--time` were left out. A planted fault showed in 132 of 6,000 lines.

## What was run

- **Builds:** `wf_bench --linker build` in a container, with CI's toolchain; `results/gate/manifest` has the revisions and the executables' hashes. The
  tool is buster's `3b016c3b1` ([buster#6322](https://github.com/buster14a/buster/pull/6322), not merged).
- **The gate:** 24 holds, 28 minutes in all, the longest 83 s; two holds for each row and four for the relinks.
- **Main has moved since,** to `3551c2d39`. `same-code` says that its `buster-ld` and `buster-ldc` are the same files as `e91559581`'s, byte for byte, and
  that the merge of the head with it has the head's.

`ARCHIVED.tsv` says how to get the raw samples back.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnubEt6xvCsRMUcuFBL)
Model: Anthropic / claude-opus-5-6
