# Do the build's units in parts still pay after buster#5156? (buster#5337)

2026-12-17, the 9700X, under the lock, one hold a build. buster main `ee862e14`.

**Question.** `presplit`, `split` and the join (`tools/codegen/`, `cmake/BusterCodegen*.cmake`) compile a unit up to
LLVM's optimizer and optimize it in parts. They were sized for the checker's unit, 56.6 s of one clang process, which
buster#5156 deleted. With the units that are left, are they still worth their code?

**Answer.** Yes where they are the default, no where they are the option.

| Build | Clean | After an edit of `foreign.c` | After an edit of `x86_64_encoder.c` |
| --- | ---: | ---: | ---: |
| Release, whole units (the default) | 16.2 s | 15.3 s | 16.1 s |
| Release, `BUSTER_RELEASE_PARTS=1` | 20.6 s | 14.0 s | 17.8 s |
| Develop (units in parts) | 8.2 s | 3.9 s | 4.1 s |

- **Develop's edit loop is 4 s against Release's 15 to 16 s**, and its clean build half of Release's. Develop also
  leaves out the ten benchmark units (it compiled 6 or 7 units where Release compiled 7 to 17), so not all of that is
  the parts' doing, and there is no Develop with whole units to split the two; but an edit of `foreign.c` there ran 6
  part jobs where Release's parts ran 14 and its whole build one 12.7 s clang process.
- **`BUSTER_RELEASE_PARTS=1` no longer pays**: a clean build takes 27% longer than whole units, an edit of the
  largest unit 8% less, an edit of the encoder (15 units recompile) 11% more.

The times are `build.sh`'s own "the build took N s", so the lock's wait is outside them; every repeat agreed to
0.1 s.

## What was run

- `code-edits.sh`, whose results the table has: three copies of the tree, one a build; a clean build each, then three
  rounds of an edit to `foreign.c` and an edit to `x86_64_encoder.c`, each followed by a build. An edit appends a
  `static __attribute__((used, noinline))` function, so the unit's code changes. `code-edits.status.txt` has each
  build's line (`whole` and `parts` are Release; two builds printed no time and one of Develop's third round didn't
  either: the build ran, `build.sh`'s summary line was missing from the log).
- `comment-edits.sh`, the first attempt, appended a comment instead: three rounds, clean builds included
  (`comment-edits.status.txt`). Release's numbers are the same as above (clean 16.1 to 16.2 s whole, 20.5 to 20.7 s
  in parts). Develop's edits took 1.9 s there, because a comment changes no part's bitcode and nothing is optimized
  again: that is the cost of the front end and the link alone, not of an edit.

An earlier run with non-static probe functions failed to link (the file is in several units) and is not kept.
