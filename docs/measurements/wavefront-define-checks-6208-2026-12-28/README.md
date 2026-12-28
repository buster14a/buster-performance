# The checks of a macro's replacement list (buster#6645)

[buster#6645](https://github.com/buster14a/buster/pull/6645) fixes buster#6208, #5973 and #5921 in the wavefront
compiler's preprocessor. #5921 adds a check to each `#define`, so the change was swept against its merge base on the
Ryzen 7 9700X with `wf_bench --sweep`: eight placements, five corpora, four fresh copies of each build. The gate is 1% at
the slowest placement.

| directory | driver | head | base | means | slowest | gate |
| --- | --- | --- | --- | --- | --- | --- |
| `first` | `buster-cc` | `2c95542a5` | `1fc44f11d` | 1.0029 to 1.0053 | 1.0167 (lua33) | over |
| `final` | `buster-cc` | `34ece8de2` | `5f6794715` | 0.9977 to 1.0025 | 1.0098 (shell) | within |
| `final-opt` | `buster-opt -O2` | `34ece8de2` | `5f6794715` | 0.9997 to 1.0027 | 1.0092 (musl1336) | within |

**Why the first head was slow.** Its test for a `#` was in the loop that looks for `__LINE__`, which then spilled
registers. About a dozen of glibc's spliced or commented macros also went to the cold reader of tokens in every unit.
The final head has a separate loop for the test, and settles most `#` and `##` by the text beside them.

Each directory has `table.md` (the output of `wf_bench --sweep report`), `manifest` (the hashes of the programs and
inputs), `machine`, `run.log` and `raw/`. To make a sweep again, check out the head in buster and run
`wf_bench --sweep build DIR INPUTS`, `send` and `report`, with
`BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220`, and `BUSTER_SWEEP_DRIVER=buster-opt` for `final-opt`.
