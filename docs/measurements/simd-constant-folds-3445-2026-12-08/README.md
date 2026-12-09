# Vector constant folds, every lane at once (buster#3445), 2026-12-08

[buster#3445](https://github.com/buster14a/buster/issues/3445) is one of
[#2924](https://github.com/buster14a/buster/issues/2924)'s lists of scalar routes. What was left of it was
`ir_optimize_simd_fold` in `ir_optimize_simd.c`: SCCP's constant folds of vector operations, which went lane by lane.
This record is the gate of the change that makes each fold one form over the whole vector and deletes the
lane-at-a-time forms (commit `afd6bbfe7`, the pull request that closes #3445).

Host: the Ryzen 7 9700X (`benchpress`), Release builds, every run under `exclusive.sh`, pinned to CPU 2, fresh copies
of both compilers on tmpfs every round. Base: main `a75915175`. Head: that base with `patches/v6.patch`, the source
part of commit `afd6bbfe7` (the PR's head; main moved to `24439e297` meanwhile without touching these files).

## What changed

| fold | main | this change |
|---|---|---|
| integer add, subtract, multiply, compare | lanes read one by one into `ir_optimize_fold_batch`, 16 at a time, itself a loop over the scalar `ir_optimize_fold_one` | `ir_optimize_simd_integer`: the operation by the lane's width on the whole vector; a comparison as three compares and the predicate's choice |
| bitwise | a loop over the vector's 64-bit words | one operation on the vector |
| floating add, subtract, multiply, divide, compare | `ir_optimize_simd_float_lane`: integer arithmetic on one lane's significand and exponent | `ir_optimize_simd_float`: the operation twice by embedded rounding (down, up, exceptions suppressed); lanes whose results agree are exact; compares on ordered integer keys |
| FMA, the four numeric conversions | per lane, 128-bit integer arithmetic | the same two directed results, or the integer's conversion back |
| a scalar floating operation (`ir_optimize_float_binary`) | one lane of the per-lane form | one lane of the vector form, its operands passed in registers |

`ir_optimize_fold_batch` had no other user and is deleted with its test.

## Reach, counted first

`scripts/census.sh` and `scripts/census2.sh` count the folds' calls in `-c --tier1` and `-c --tier1 --tier1-passes=+all`
of sqlite3.c (1 object), Lua 5.4.8 (34) and musl (1,336), on main `a75915175` (`census/`):

| | sqlite3.c | Lua | musl |
|---|---:|---:|---:|
| `ir_optimize_simd_fold` calls, default passes | 0 | 0 | 0 |
| the same, every pass | 0 | 0 | 0 |
| vector instructions SCCP visits, default / every pass | 162 / 187 | 6 / 10 | 126 / 126 |
| functions with vector storage, default / every pass | 23 / 31 | 4 / 6 | 30 / 31 |
| scalar floating folds (`ir_optimize_float_binary`), default / every pass | 9 / 16 | 0 / 0 | 23 / 49 |

No compile of the three corpora reaches a vector fold: the route goes all the same, by #2924's rule, with fixtures that
reach every form (below). The scalar floating fold is reached a few times a corpus, so its one lane is timed too.

## The folds, a cell at a time

`scripts/measure_patch.py` (not for merge) adds `test-ir-optimize --measure-folds`: each cell is 16,384 calls of the
fold over 32 operand sets, the lowest of 9 rounds by `rdtsc`. A cell is an operation, a lane kind, a vector size (128,
256, 512 bits) and, for the floating folds, where the first lane that cannot fold falls (none, the first lane, the last
lane: main's lane loop stops at it, so "first" is its cheapest case). The `scalar-*` cells call
`ir_optimize_float_binary` with exact and inexact operands. `scripts/cells.sh` runs main (`m`), a second copy of main
(`aa`, the A/A control) and the head, 5 rounds, one lock hold a round, the order rotating; the table takes each cell's
lowest reading (`cells-final/`, `summary.txt` has every family).

| family | cells | main, ticks a fold | head, ticks a fold | head / main |
|---|---:|---:|---:|---:|
| integer add, subtract, multiply | 36 | 49.8 to 584.8 | 5.0 to 6.2 | 0.010 to 0.124 |
| integer compare (ten predicates) | 120 | 50.1 to 532.5 | 9.2 to 9.3 | 0.017 to 0.185 |
| bitwise and, or, xor, not | 48 | 23.3 to 24.8 | 0.7 to 1.4 | 0.029 to 0.059 |
| floating add, subtract, multiply, divide: every lane exact | 24 | 60.2 to 435.3 | 12.2 to 13.4 | 0.029 to 0.216 |
| the same, the first lane inexact (main's cheapest) | 24 | 30.9 to 410.7 | 10.8 to 13.3 | 0.030 to 0.380 |
| the same, the last lane inexact | 24 | 51.3 to 434.7 | 10.8 to 13.3 | 0.026 to 0.228 |
| floating compare | 36 | 50.6 to 202.7 | 6.7 to 7.8 | 0.034 to 0.153 |
| FMA | 18 | 39.3 to 527.7 | 9.7 to 11.2 | 0.020 to 0.263 |
| integer to floating | 36 | 27.7 to 250.7 | 6.8 to 8.2 | 0.029 to 0.296 |
| floating to integer | 36 | 30.7 to 286.4 | 6.8 to 7.8 | 0.026 to 0.245 |
| scalar floating arithmetic (`ir_optimize_float_binary`) | 16 | 27.8 to 45.8 | 8.1 to 11.9 | 0.211 to 0.354 |
| scalar floating compare | 12 | 34.2 | 6.3 to 8.2 | 0.183 to 0.241 |

All 430 cells fold the same number of operand sets as main's, and none reads above main's: the highest ratio is
0.380 (a division of doubles whose first lane is inexact, main's cheapest case). The A/A control reads 0.894 to 1.013
(the median 1.000; 15 cells further than 1% from it, all of main's lane loops).

### The scalar entry's three forms

The scalar fold builds two 64-byte values from one word each. Built in Develop on another machine the form that stores a
word into a zeroed value read 50 to 80 ticks, as a stalled store-to-load would; so three forms were timed on the 9700X
(`cells-scalar-entry/`, patches `v2`, `v3`, `v4`): the word stores, whole 64-byte stores, and operands passed in
registers. In Release all three read the same there (the scalar cells 0.183 to 0.354 of main's in each): clang inlines
the fold and builds the vectors in registers either way. The change keeps the register form, which does not depend on
that inlining.

## The optimizer's ticks by function size

The earlier session's trace (`scripts/trace.patch`: each function's ticks in `ir_optimize_verified_path`) and summary
(`scripts/summarize.py`: sums of the functions' median ticks, by IR instruction count), over the same compiles;
`scripts/pipeline.sh`: base, head and a second copy of base (`base-again`), one lock hold a round and policy. Every
object is identical between base and head in both runs (`objects.txt`).

The final head (`patches/v6.patch`, `pipeline-final/`, 3 rounds):

| policy | corpus | functions | head / base | base-again / base | head / base by round |
|---|---|---:|---:|---:|---|
| default | all three | 6,717 | 0.9978 | 0.9802 | 0.9843 1.0038 1.0031 |
| default | sqlite3.c | 2,673 | 0.9966 | 0.9678 | 0.9760 1.0068 1.0045 |
| default | Lua | 1,095 | 0.9909 | 0.9956 | 0.9800 0.9928 0.9948 |
| default | musl | 2,949 | 1.0036 | 0.9992 | 1.0045 1.0031 1.0043 |
| every pass | all three | 10,124 | 1.0024 | 0.9979 | 1.0035 0.9978 1.0016 |
| every pass | sqlite3.c | 4,518 | 1.0008 | 0.9977 | 1.0012 0.9945 1.0035 |
| every pass | Lua | 1,724 | 1.0060 | 0.9990 | 1.0041 1.0097 1.0035 |
| every pass | musl | 3,882 | 1.0047 | 0.9976 | 1.0094 0.9994 0.9950 |

Its default rows' control did not hold (base-again reads 0.968 of the base on sqlite3.c), so those rows say little. By
size, all three corpora, every pass: 1.0042 (under 32 instructions), 1.0052, 1.0031, 1.0007, 1.0016 and 0.9962 (from
8,192); default: 1.0053, 1.0021, 0.9972, 0.9950, 0.9966 and 0.9951.

The change's first form (`patches/v1.patch`: the same folds, before the scalar entry took its operands in registers
and the FMA's rule lost three terms; `pipeline-first/`, 6 rounds), with a control that held:

| policy | corpus | functions | head / base | base-again / base |
|---|---|---:|---:|---:|
| default | all three | 6,717 | 0.9986 | 0.9998 |
| default | sqlite3.c | 2,673 | 0.9993 | 0.9989 |
| default | Lua | 1,095 | 0.9935 | 1.0014 |
| default | musl | 2,949 | 0.9997 | 1.0010 |
| every pass | all three | 10,124 | 0.9988 | 0.9995 |
| every pass | sqlite3.c | 4,518 | 0.9975 | 0.9992 |
| every pass | Lua | 1,724 | 1.0012 | 0.9991 |
| every pass | musl | 3,882 | 1.0011 | 1.0006 |

By size, all three corpora, default: 1.0023 (under 32 instructions; A/A 1.0004), 1.0008, 0.9982, 0.9982, 0.9982 and
0.9947 (from 8,192; A/A 0.9965); every pass: 1.0032 (A/A 1.0010), 1.0020, 0.9982, 0.9973, 0.9973 and 0.9974
(A/A 1.0002). The optimizer's ticks stay within 1% either way in both runs, and the largest functions, where
the earlier session read +0.2% to +0.5%, read below 1 in both.

## Whole compiles

`scripts/whole.sh`: `perf stat -r 5` of user cycles and instructions of the same compiles, 6 rounds, base, head and
base-again (`whole-final/results.txt`, `scripts/whole.py`).

| policy | corpus | base, user cycles | head / base, median (rounds) | base-again / base | instructions, head / base |
|---|---|---:|---|---:|---:|
| default | sqlite3.c | 3.08e9 | 1.0000 (0.9936 1.0020 0.9805 1.0015 1.0001 0.9999) | 1.0001 | 0.999933 |
| default | Lua | 8.30e8 | 0.9989 (0.9420 1.0037 0.9975 0.9988 1.0016 0.9991) | 1.0004 | 0.999956 |
| default | musl | 4.11e9 | 0.9966 (0.9677 1.0045 0.9956 0.9970 1.0060 0.9962) | 1.0029 | 0.999999 |
| every pass | sqlite3.c | 5.66e9 | **1.0054** (1.0057 1.0041 1.0059 1.0055 1.0030 1.0052) | 0.9997 | 0.999965 |
| every pass | Lua | 1.41e9 | **1.0043** (1.0057 1.0052 1.0034 1.0111 1.0013 1.0003) | 1.0000 | 0.999963 |
| every pass | musl | 4.65e9 | **1.0047** (1.0067 1.0097 1.0077 1.0008 1.0010 1.0028) | 1.0017 | 0.999993 |

With the default passes the head reads as the base. With every pass (`--tier1-passes=+all`, which no default command
uses) this link of the head takes 0.4% to 0.5% more user cycles for slightly fewer instructions, in every round on
sqlite3.c. The next section finds where.

## Where the every-pass cycles go: placement

The folds themselves cannot be it: no compile calls a vector fold, the scalar one is called 49 times at most, and
the head runs fewer instructions. Three measurements:

**By symbol** (`scripts/prof.sh`, `placement/profile-summary.txt`): `perf record` of sqlite3.c with every pass, one
sample per 100,003 user cycles, 5 runs a side. The head has 1,135 more samples of 288,358 (+0.39%); 573 of them are in
`tier1_cfg_finish` (14,897 to 15,470, +3.8%), Tier 1's code, which the change does not touch, and no optimizer
function stands out (`ir_optimize_sccp_worklist`, the folds' caller, 5,342 and 5,369). The change makes the
optimizer's functions before it in the executable shorter, so `tier1_cfg_finish` and the functions near it keep
their instructions and start 4,576 bytes earlier (`0x3dcade0` to `0x3dc9c00`): 71 lines and 32 bytes, the other
half of each 64-byte line.

**Over whole-line shifts** (`scripts/place.sh`, `placement/shifts-summary.txt`): `./build.sh shifts` links of each
side with 64 to 2,560 bytes before `main.c`'s code, 8 placements a side, 3 rounds. A start-ordered source's shifts
are whole 64-byte lines (`docs/commands/build.md`), so these move pages and 4 KB offsets and not a function within
its line. Over the base's ordinary link, sqlite3.c with every pass: the base's placements 0.9976 to 1.0029 (the
median 0.9999), the head's 1.0011 to 1.0064 (1.0038); Lua: 0.9986 to 1.0036 (1.0007) and 1.0024 to 1.0073 (1.0050).
The ranges overlap, and the head stays about 0.4% above: whole lines are not what moved.

**With 32 bytes more** (`scripts/whole4.sh`, `placement/padded-summary.txt`): `patches/pad.patch` and
`v6pad.patch` put 32 bytes of no-operations at the start of `ir_optimize_simd_float` (run 49 times a corpus at
most) in the base and in the head, which moves the later functions by half a line: the head's `tier1_cfg_finish`
to the base's offset in its line (`0x3dc9b60`) and the base's to the head's (`0x3dcadc0`). Four builds, 6 rounds,
`perf stat -r 5`, user cycles over the base's:

| policy | corpus | head | head + 32 bytes | base + 32 bytes |
|---|---|---|---|---|
| every pass | sqlite3.c | 1.0053 (1.0045 to 1.0057) | 0.9996 (0.9992 to 1.0004, one round 1.0051) | 1.0009 (1.0003 to 1.0027) |
| every pass | Lua | 1.0031 (1.0006 to 1.0062) | 1.0008 (0.9979 to 1.0042) | 0.9996 (0.9978 to 1.0007) |
| default | sqlite3.c | 1.0010 (0.9996 to 1.0029) | 0.9986 (0.9975 to 1.0005) | 0.9988 (0.9982 to 1.0002, one round 1.0160) |
| default | Lua | 0.9982 (0.9975 to 1.0020) | 0.9991 (0.9968 to 1.0048) | 0.9973 (0.9954 to 0.9992, one round 1.0532) |

The head with 32 unused bytes more, the same folds and the same instructions everywhere else, reads as the base with
every pass (0.9996 on sqlite3.c, 1.0008 on Lua). So the 0.5% is where this link of this base puts Tier 1's code, not
the folds' code. It is not the offset within the line alone either: the base moved to the head's offsets reads
1.0009, not 1.0053. Each merge to main moves this code again (main is 12 merges past this base already); the change
keeps no padding.

## Planted faults

`scripts/faults.py` plants one fault at a time in the folds (each in a form that keeps every variable used, so that
`-Werror` builds it), builds and runs `test-ir-optimize`.

The first full run (130 faults, on an earlier form) caught 120. Of the 10 survivors, four showed fixtures missing
(an integer compare's other predicates and other operations refused, a floating compare of zeros, a floating
compare's unordered predicates refused: fixtures added), two showed terms of the FMA's rule that nothing needed
(removed, with their faults: 128 now), and the simpler rule's one new survivor (a zero second factor) got its
fixture. `faults/status-final.txt` is the whole list on the final head: 124 of 128 caught, every build succeeded,
and the four left cannot fail in this build:

- `float-nan32-from-instruction`, `float-nan64-from-instruction`, `float-nan-lane-refused`: the fold takes a NaN
  result from the operands in source order and not from the instruction, so that a compiler that swaps a
  commutative operation's inputs cannot change which payload comes out. This build's clang does not swap them, and
  the instruction's NaN is then the same one.
- `conv-si32-back-up`: a signed 32-bit result converted back to floating point is exact in either rounding
  direction, so which direction the check uses cannot show.

## The earlier session's patches

The packed floating, FMA and conversion forms, their fixtures, the optimizer trace and its summary script are an
earlier session's of David's on this issue (Codex `6b1427c2-4ba0-83ed-ab1b-1636e83b0067`,
[its comment](https://github.com/buster14a/buster/issues/3445#issuecomment-7447031417)), which left them unpublished
in `~/buster-fast-bench/3445-codex-6b1427c2` on the 9700X after its own gate read +0.2% to +0.5% in the bin of
functions from 8,192 instructions. `earlier-session/` has them as it left them:

```
488aa01f65e1ded0568e87760fb51dcb1c5e7f066e2f0f2572a897ac2ad4cc90  binary-fold-v1.patch
154cbaadc3c677093e729bfac430018aa1f427dd570f40423155354c6f94a357  conversion-outline-v3-production.patch
f47d159c8c6ca55ca17aa695a1047ff3f4b819ed5856474768497a47e30248f7  optimizer-trace.patch
36fde77acbedd2022c4127fb6a561e3587161a8046a32d90e31ab00ea191d456  outline-v2-outlined.patch
0a1a20e6af7296f864bf36529fc099cd836dbd3f40da4df53a62c41763e55c6a  summarize.py
```

The change starts from `outline-v2-outlined.patch` (the three forms together, the FMA and the conversions out of line)
and differs from it in: the integer and bitwise forms and their test, which are new; the deletion of
`ir_optimize_fold_batch`; the floating fold's operands passed by value; and the FMA's rule for a result below the
smallest normal, which here is "a factor is zero" alone (the earlier patch also tested the addend, the signs and the
result for zero, each of which follows from that and from the two directed results agreeing; planted faults in those
terms survived, which is how they were found).

That session's reading of the largest bin does not repeat here: see the bins above.

## Files

- `patches/v6.patch`: the change's source (the PR's head). `v1`: its first form. `v2`, `v3`, `v4`: the scalar
  entry's three forms. `pad.patch`, `v6pad.patch`: the 32 bytes, for the base and with the head.
- `scripts/`: the censuses (`census*.sh`, `census*_patch.py`, `census*_read.py`), the cells (`measure_patch.py`,
  `mkm.sh`, `cells.sh`, `cells.py`), the bins (`trace.patch`, `mkt.sh`, `pipeline.sh`, `summarize.py`), the whole
  compiles (`mkp.sh`, `whole.sh`, `whole.py`), the placement (`prof.sh`, `prof.py`, `place.sh`, `place.py`,
  `whole4.sh`, `whole4.py`), the faults (`faults.py`), the local checks (`local-checks.sh`), and the chains that ran
  them in order.
- `census/`, `cells-final/`, `cells-scalar-entry/`, `pipeline-final/`, `pipeline-first/`, `whole-final/`,
  `placement/`, `faults/`, `local-checks/` (the sanitizer, vector, Release, call-graph and Develop rows on the head).

Compilers timed (SHA-256, each a Release build under the lock on base `a75915175`):

```
664e5c641e7b6941803021030dc146639da579f223062dd48330ff8a33b98cb0  compiler-m          main + measure_patch.py (cells)
373bbbfcd8b58e51c31b64d2feb0ef5e438fb7941737de25580e62d2b54d6b59  compiler-v6         v6 + measure_patch.py (cells)
b50a1b7aec8c504d22b00ded37ab323c59444eb1e80068c1e7f252aa6a00c5f1  compiler-v2         v2 + measure_patch.py
407f81cd5858b4a668c97496e3cc7011ceaede65b7aeef0195cb9a1ac4bfdf3c  compiler-v3         v3 + measure_patch.py
f9b0379a27a80f891dc69929748265bcf77001bbd721e1fde78b18b62225bab0  compiler-v4         v4 + measure_patch.py
32dafdc87f61f548eed0d647997c9fb5c32026cc01217e198794992ce44f9389  compiler-t-base     main + trace.patch (bins)
7c0a5454129869edb0e19fc9aa0b69307638a9ce7d70636ebc530a394146fb82  compiler-t-v1       v1 + trace.patch
514f39619eec3bd2f65693b08f1a4c96c598e339325eec6108a0dff4fc3d8469  compiler-t-v6       v6 + trace.patch
0f5cfb82a9b56221d1d9a419c89ad6f8d7098d98b624e1336c4767c2f9a1b852  compiler-p-base     main (the whole compiles' and the padded runs' base)
72a905a113f8ad16a25907de8720c32cad761800f4cbe45cd3d3095eb6386ced  compiler-p-v6       v6 (the head; the shifts' head placement 0)
64240993d4c9b6d44aa69d59a82e8ab55418d3bbf419f0b2b5aaa4be222385c7  compiler-p-basepad  main + pad.patch
80a22a0d63fcaf35ee75f835e6025d2f5a0159fbbc139e127ac73732c26c5a85  compiler-p-v6pad    v6pad.patch
e231ce275a1f72ada335aa8af7b3d3b58d33d23127c53b1af369c9b8474c7392  the shifts' and the profile's base (main built in a second tree)
```
