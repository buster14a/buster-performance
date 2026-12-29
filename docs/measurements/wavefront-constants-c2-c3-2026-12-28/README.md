# One reader for constants: slices C2 and C3 of buster#6202

Changes: [buster#6657](https://github.com/buster14a/buster/pull/6657) (C2); C3 is [buster#6672](https://github.com/buster14a/buster/pull/6672).

| directory | head | base | result |
| --- | --- | --- | --- |
| `first-sweep/` | `0577da62` | see `revisions` | seven corpora within 1%, c-testsuite +1.18% on average (slowest placement 1.0188) |
| `second-sweep/` | `da9e1a609` | `62e879409` | within 1% on all eight; slowest placement 1.0080 |
| `final-sweep-cc/` | `33170c211` | `1c4e6c05d` | `buster-cc`, C2's final head: within 1% on all eight; slowest placement 1.0083, on c-testsuite, where `main` against itself reads 1.0071 |
| `final-sweep-opt/` | `249f78c93` | `62e879409` | `buster-opt`, the same change before `main` was merged in: within 1% on all eight; slowest placement 1.0091 |
| `cleared-head-sweep-cc/` | `866346d98` | `11907de06` | `buster-cc`, after the review: **over 1%** on c-testsuite, 1.0091 on average and 1.0109 at the slowest placement; the others within 1% |
| `last-sweep-cc/` | `2695ceef5` | `0800396d6` | `buster-cc`, after the fix: within 1%; slowest placement 1.0062, c-testsuite 0.9982 on average |
| `last-sweep-opt/` | `2695ceef5` | `0800396d6` | `buster-opt -O2`, the same pair: within 1%; slowest placement 1.0048 |
| `c3-first-sweep-cc/` | `c0a5db455` (C3) | `33170c211` (C2) | over 1% at one placement, Lua at p3696 with 1.0115 (1.0110 the first time); averages 1.0010 to 1.0042 |
| `c3-second-sweep-cc/` | `205460e6c` (C3) | `d7d6075c3` | `buster-cc`: **over 1%** on Lua, 1.0148 at p3696 and 1.0057 on average; the other four corpora within 1% |
| `c3-last-sweep-cc/` | `042f0c93e` (C3) | `e896d92e6` | `buster-cc`, after the fix: within 1%; slowest placement 1.0061, Lua 1.0017 on average |
| `c3-last-sweep-opt/` | `3becaedce`, which is `042f0c93e` merged with its base | `1888a077b` | `buster-opt -O2`: within 1%; slowest placement 1.0090 (c-testsuite, 1.0013 on average). Over `e896d92e6` the build was refused: `wf_handle_directive` and `wf_warp_inactive_if` of the head had the same address in a page at p0 and p528 |

**Why C3 was over a second time.** It ran 0.07% more instructions. Two things moved the hot code (`placement-of-c3/`):

- *Its cold code,* 4 KB, which the linker puts in front of the hot code. `control-4080.txt` and `control-4160.txt` are official sweeps of `main` with that many bytes in a cold function that nothing calls: 1.0040 and 1.0039 on average on Lua,
  1.0077 and 1.0043 at p3696. So this is not C3's, but it explains at most half of p3696.
- *`wf_find_outside`,* which took the place of the smaller `wf_find_comma` among the hot functions, though only cold code calls it. `arms.txt` has `main` at `e896d92e6`, C3 merged with it (`plain`, `c4d17f550`), and the same with that function
  cold (`cold`, `042f0c93e`), in one hold of 221 rounds with 8 file copies an arm and pad: 1.0025 on average (95%: 1.0017 to 1.0034) and 0.9993 (0.9986 to 1.0001), slowest 1.0088 and 1.0068.

`arms.sh` makes the raw file (arm, pad, copy, user cycles, instructions, mispredictions, instruction cache misses, kernel cycles), `red2.py` the table, and `shift.py` says by how many bytes the functions of two builds moved.

**What made the first one slow.** One unit of c-testsuite's 220, `00205.c`, had 598,987 of the 626,310 extra instructions
(`first-sweep/instructions-by-unit.txt`, made by `cnt2.sh` and `cnt3.sh`): a table of about a thousand sums of integers, which the full
reader reads more slowly than the evaluator of integers. Since `85005c944` an initializer of an integer asks that one first.

**What C3 cost at first.** `c3-first-sweep-cc/instructions/cnt.txt` has user instructions, branch misses and kernel instructions of each Lua unit, SQLite and one
synthetic file for each kind of constant (`gen.py`). A plain number took about 120 instructions more, `sizeof(...)` as an extent about 310, and long
constant expressions up to 880, since each was walked a second time to see where it ends. Real units: 0.00% to 0.28% more.

`cnt-fixed.txt` is the same count at `d6acb10e8`, which reads a plain number at once and walks nothing twice: Lua +0.013% in all, SQLite +0.007%.
`cmp.py cnt-fixed.txt cnt.txt` prints both side by side. The two builds there come from the same flags, without the sweep's pads.

**What the cleared head cost.** `cleared-head-sweep-cc/blocks-by-unit.txt` has the basic blocks that each c-testsuite unit runs more than on the base (difference, base, unit),
counted with `-fprofile-instr-generate`. `00205.c` has 114,370 of the 117,303: the first item of each row of its table was typed to see whether it is a structure.
`2695ceef5` asks the item's words first, and that unit runs 7% fewer blocks than on the base.

**After the last merges of `main`.** `last-sweep-*` timed `2695ceef5`. The head that merged, `188788b9d`, has `main` at `5a089aa12` merged in. `functions-of-both.py` compares the functions:
C2 changes the same 191 over both, and 12 of them have `main`'s lines too. `last-sweep-cc/blocks-after-the-merge.txt` has the basic blocks that `buster-cc` runs over `5a089aa12`: SQLite (`sq`) 1.0020,
its shell (`sh`) 1.0058, Lua 0.9982, c-testsuite (`ct`) 0.9988. All 1,849 objects of the corpora and fixtures were the same as `main`'s at `-O0` and at `-O2`, at `6a51e747a` over `73bf657fa`.

**Scripts.** Each compares drivers on random programs; they take a seed, a time in seconds and the drivers.

- `both.py`: initializers of integers, two builds against each other and against clang.
- `fz.py`: initializers that read random `const` objects, against clang.
- `ctx.py`: integer constant expressions in each context that wants one (C3), against clang.
- `tok.py`: copies of `const_values.c` with changed tokens, for a sanitizer build of `src/tests/compiler/driver.c`.
- `strs.py`: `const` objects of functions that copy each other's string literals, with dead code; text and pointer identity.
- `chain.py`: `const` objects of functions that need each other in any order.
- `rows.py`: tables of structures with the braces left out. It found that `int t[] = { 1, (struct P){ 2, 3 }.b };` was all zeros.
- `rows2.py`: `rows.py` without casts to a union (buster#6699) and `__builtin_choose_expr`, which C2 doesn't have.
- `functions-of-both.py`: `BASE HEAD MAIN MERGED`; which functions a change and `main` both touch.
- `refusals.txt`: 103 units, one a line. clang 23.1 and gcc 13 agree on each: 45 are valid and 58 aren't.
