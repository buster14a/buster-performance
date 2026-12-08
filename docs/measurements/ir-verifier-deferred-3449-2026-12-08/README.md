# The IR verifier: the rows a batch leaves, decided a chunk at a time

2026-12-08. [buster14a/buster#3449](https://github.com/buster14a/buster/issues/3449), Phase C of
[#2924](https://github.com/buster14a/buster/issues/2924): `ir_check_rows` (`ir.c`) decides 16 rows a batch
(`ir_check_batch`), and a batch leaves the rows it has no rule for. Until now each such row went through
`ir_check_instruction`, the exact check, one lane at a time, straight after its batch: 3.8% of compiled code's rows, a
call mostly, in 35% of its batches. The [2026-12-06 record](../ir-verifier-3449-2026-12-06) measured vector forms of
those rows' rules inside the batch and found none that was as fast at every size
([#4317](https://github.com/buster14a/buster/issues/4317)). This record gates another shape on the 9700X: the batches of
a chunk (32 batches, 512 rows) run first and only say which lanes they left, and one pass after the chunk decides those
rows, lifetime markers, parameters and the float and bit casts 16 at a time and each call's arguments 16 at a time. It
is faster than the per-lane exact check in every size bin measured, and the exact check's reach falls from 3.8% of the
rows to 0.04%.

## The route's reach

Counted by a build with counters (`scripts/census_patch.py`, `scripts/objects.sh`) over the four compiles the gate
uses: `-c --tier1` of sqlite3.c, of Lua 5.4.8's 34 files and of musl's 1,336, and `--tier1 --tier1-passes=+all` of
sqlite3.c; 42,201 verified functions, 12,682,711 rows (`census/o6/census.txt` before the entry's parameters were taken
beside the first batch, `census/o10/census.txt` for the final code):

| | o6 | o10 (final) |
|---|---:|---:|
| rows | 12,682,711 | 12,682,711 |
| rows left by a batch | 478,994 (3.78%) | 392,871 (3.10%) |
| of those, decided 16 at a time (lifetime, parameter, casts) | 231,864 | 145,741 |
| of those, calls | 243,654 | 243,654 |
| calls given the exact check (they pass or return a record by value) | 1,406 | 1,406 |
| other rows given the exact check | 3,476 | 3,476 |
| of those, rows whose columns the batch refused | 2,020 | 2,020 |
| chunks given the exact sweep | 0 | 0 |
| batches | 812,647 | 812,647 |
| batches with rows left | 284,533 (35.0%) | 253,298 (31.2%) |
| chunks | 55,852 | 55,852 |
| chunks with rows left | 54,771 | 47,107 |

The 86,123 rows between the two columns are parameters among a function's first 16 rows. The exact check now takes
4,882 rows, 0.0385% of all and 1.02% of the 478,994 a batch left before: the 1,406 calls with a record passed or
returned by value, and 3,476 rows of the uncommon rules (hinted branches, indirect branches, fences, the stack rule,
atomic and segment accesses, intrinsics) or with columns the batch refused. #4317 keeps those.

The 3,476 by opcode (`census/o12/opcodes.txt`, by a build of the committed code with a counter per opcode,
`scripts/census2_patch.py`; `opcodes-by-input.txt` has each compile's):

| opcode | rows | columns proved | columns refused | where |
|---|---:|---:|---:|---|
| `cbr` with a flag (a hint) | 1,277 | 0 | 1,277 | Lua 1,150, musl 127 |
| `br_indirect` | 1,045 | 1,045 | 0 | all four |
| `load` with a flag beyond volatile and copy-piece | 388 | 0 | 388 | sqlite3.c |
| `store` with such a flag | 351 | 0 | 351 | sqlite3.c |
| `intrinsic` | 327 | 323 | 4 | sqlite3.c 313, musl 12, Lua 2 |
| `alloca` | 26 | 26 | 0 | musl |
| `fence` | 22 | 22 | 0 | musl |
| `vconst` | 20 | 20 | 0 | Lua 14, musl 4, sqlite3.c 2 |
| `stack_restore` | 20 | 20 | 0 | musl |

## The change

`patches/commit.patch` is the pull request's commit against main `3a7ab4d4` (`git diff`, byte for byte);
`patches/final.patch` is the same code as gated, with three comments' numbers still to be filled in
(`builds/commit-identical.txt`: the two builds' `.text`, `.rodata` and `.data` are identical).

- `ir_check_rows` runs a chunk's batches, each storing its mask of rows left and of rows whose columns it proved and
  appending itself to a list of the batches with rows left, branch-free. A wrong terminator only marks the chunk.
- `ir_check_deferred`, called once per chunk with rows left: lifetime markers, parameters, `FEXT`, `FTRUNC` and
  `BITCAST` by masks, 16 rows a step; calls' rows compressed into a list and each decided by `ir_call_proved`, its
  table entry's fields as scalars and its arguments' types 16 at a time. The rest, and a call that isn't proved, go to
  the exact check.
- A chunk with any failure is swept by `ir_check_rows_exact`, which names the first error as before.
- The parameters among a function's first 16 rows are decided once, before the chunks, and the first batch leaves them
  out.
- Masked loads of the parameters' and the calls' types read a zeroed table where the function has none (see below).

## The gate

`scripts/gate.sh`, Release builds (`scripts/mk.sh`) under the host's lock, on CPU 2: the TSC ticks spent in
`ir_check_rows` and in the two other parts the timing patch brackets (`scripts/ticks_patch.py`; `dominance` and
`ordered`, code this change doesn't touch), per function, over the four compiles above on one lane, by size bin of the
function's rows; then `benchmark-ir --only verify` at seven sizes and `benchmark-ir-source --only verify` on
sqlite3.c. The variants' order turns each round. `gates/gN.md` has every round, `gates/gN-raw.tar.xz` the raw files
and `gates/summary.txt` the medians (`scripts/sum.py`). The base of g0 to g5 is main `1c68f218`
(`compiler-base`), that of g6 to g10 main `3a7ab4d4` (`compiler-base2`); `ir.c` is the same in both.

### The final code (g10, 15 rounds, `base2` against `final`)

`ir_check_rows`' ticks per row, final / base (median of the rounds' ratios):

| rows | functions | rows | base ticks/row | all inputs | sqlite3.c | sqlite3.c +all | Lua | musl |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| < 32 | 8,623 | 139,591 | 29.59 | **0.875** | 0.915 | 0.976 | 0.884 | 0.810 |
| < 128 | 14,870 | 1,076,609 | 12.56 | **0.881** | 0.866 | 0.915 | 0.832 | 0.825 |
| < 512 | 13,649 | 3,422,855 | 10.36 | **0.889** | 0.868 | 0.902 | 0.866 | 0.868 |
| < 2,048 | 4,276 | 4,012,501 | 9.98 | **0.907** | 0.890 | 0.911 | 0.916 | 0.902 |
| < 8,192 | 703 | 2,269,955 | 9.61 | **0.922** | 0.914 | 0.924 | 0.905 | 0.929 |
| 8,192 and more | 80 | 1,761,200 | 9.80 | **0.914** | 0.916 | 0.912 | 0.932 | none |
| all | 42,201 | 12,682,711 | 10.43 | **0.901** | 0.894 | 0.912 | 0.880 | 0.863 |

Over all inputs the 15 rounds' ratios lie between 0.819 and 0.933 in every bin. The two untouched parts read 0.985 to
1.050 in the same table (`dominance` 1.001 to 1.020 and `ordered` 1.003 to 1.017 over all inputs), and the three parts
together 0.931 to 0.951 over all inputs, at most 0.994 in any bin of any input (sqlite3.c with every pass, under 32
rows).

`benchmark-ir --only verify`, ns per instruction (medians), and `benchmark-ir-source --only verify`:

| instructions | 32 | 128 | 512 | 2,048 | 8,192 | 32,768 | 262,144 | sqlite3.c, ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| base2 | 9.165 | 2.117 | 1.817 | 1.760 | 1.765 | 1.760 | 1.845 | 6.09 |
| final | 9.093 | 1.985 | 1.734 | 1.692 | 1.701 | 1.697 | 1.778 | 5.63 |
| final / base2 | 0.992 | 0.938 | 0.954 | 0.961 | 0.964 | 0.964 | 0.964 | 0.924 |

The objects of the four compiles are identical between `base2`, `final` and the census build
(`census/o10/objects.txt`, `objects-sha256.tar.xz`), as the verifier writes nothing.

### How the form was found

Ratios are `ir_check_rows`' ticks, variant / base, medians over all inputs by bin (< 32, < 128, < 512, < 2,048,
< 8,192, 8,192 and more; then all).

| gate | variant | what it is | by bin | all |
|---|---|---|---|---:|
| g1 | skip | the batches alone, no row left decided (not a verifier: the floor) | 0.487 0.642 0.728 0.778 0.824 0.823 | 0.753 |
| g1 | s0 | chunks; every row left to the exact check, after the chunk | 0.917 0.930 0.918 0.937 0.949 0.954 | 0.935 |
| g1 | s1 | s0 + lifetime markers, parameters and casts 16 at a time | 0.872 0.895 0.908 0.928 0.945 0.947 | 0.923 |
| g1 | s2 | s1 + calls gathered into one stream of entries and arguments | 1.022 0.973 0.926 0.937 0.952 0.949 | 0.943 |
| g2 | s3 | s1 + each call by its entry's scalar fields and its own arguments | 0.900 0.893 0.881 0.898 0.919 0.915 | 0.899 |
| g4 | s4 | s3 as one form; the batches with rows left found by a 512-bit load of the masks | 0.898 0.892 0.891 0.902 0.919 0.919 | 0.902 |
| g4 | s5 | s4 with a list of those batches written by the loop | 0.884 0.886 0.887 0.902 0.918 0.915 | 0.899 |
| g6 | head | s5 on main `3a7ab4d4`, 15 rounds | 0.857 0.873 0.883 0.900 0.916 0.912 | 0.895 |
| g9 | e3 | head + the entry's parameters masked out of the first batch inside the loop | 0.833 0.881 0.896 0.907 0.924 0.920 | 0.904 |
| g9 | e4 | head + the entry's parameters taken out once, after the first chunk's batches | 0.871 0.877 0.887 0.904 0.920 0.914 | 0.900 |
| g10 | final | e4, 15 rounds | 0.875 0.881 0.889 0.907 0.922 0.914 | 0.901 |

- **The gathered call stream loses to scalar entry loads** (s2 against s3): gathers of each call's table entry and of
  all a chunk's arguments as one stream were slower in every bin than s1, which gives calls to the exact check (g1),
  and over 1 under 32 rows.
- **A 512-bit load of masks just stored 2 bytes at a time** (s4): `benchmark-ir`'s 32-instruction function read 9.440
  ns per instruction against 9.196 with the list (g4), 2.6%.
- **The entry's parameters** (head against e4): head left `benchmark-ir`'s 32-instruction function, whose one row left
  is a parameter, at 9.269 ns per instruction against the base's 9.174 (g6: 1.010; 9.261 against 9.172 in g7, 9.266
  against 9.176 in g8, 9.246 against 9.175 in g9), the one size at which it lost. With the entry's parameters decided
  beside the first batch that row never enters the pass: 9.094 (e4, g9) and 9.093 (final, g10).
- **Masking them inside the loop costs every later batch** (e3 against e4, g9): e3 is ahead under 32 rows (0.833
  against 0.871) and behind in every bin from 128 rows (0.3% to 0.9%), 0.904 against 0.900 over all the compiles'
  rows; in `benchmark-ir` it is 0.3% to 0.6% ahead at every size but 512. e4 keeps the loop as head has it, and was
  chosen for the compiles.
- **A masked load from a null pointer takes an assist** (e1 against e3, g8): `parameter_types` and `call_types` are
  null for a function with none, and a masked load with an empty mask from address 0 faults nothing but is slow. e1,
  the entry check with that load, read 0.904 under 32 rows; e3, the same with a zeroed table in the pointer's place,
  0.839. e2 is head with the calls' types read that way (0.855 against head's 0.857).

### A side finding: `ir_cfg_validated`'s edge stores (g5)

`profile/` has `perf record -e cycles:pp` samples of `benchmark-ir --only verify --instructions 32`
(`scripts/prof32b.sh`): 75% of them are in `ir_cfg_validated`, which writes a block batch's edges with four masked
compress-stores to arrays that are null for a function with no edges. `patches/c1.patch` skips the loop for such a
function: 9.218 to 2.762 ns per instruction at 32 instructions, the other sizes and the compiles' rows unchanged
(0.999 to 1.021 by bin, the code being elsewhere). It is not part of this change:
[buster14a/buster#4492](https://github.com/buster14a/buster/issues/4492).

## Tests

`test-ir` (184,092 checks) has the fixtures: `ir_test_deferred_chunks` builds a 1,100-row function of three chunks
with each deferred kind at six places, alone in its chunk where the break must not be hidden by another failing row,
and a 1,542-row function of calls; 273 and 23 broken variants must each give the exact check's error at the row, and
53 variants of the uncommon rules' function. `mutants/` has 62 faults planted in the new code
(`mutants.py`, switched by `BUSTER_MUTANT`), each killed by `test-ir` (`results.txt`); they were run on the code of
`final.patch`. `builds/tests-*.status` are the variants' test runs on the 9700X.

## Files

- `gates/`: `gN.md` (every round), `gN-raw.tar.xz`, `summary.txt`.
- `census/o6`, `census/o10`: the counters' files, their sums, the objects' comparison and hashes; `census/o12`: the
  committed code's, with the exact check's rows by opcode (`compiler-ocommit`).
- `builds/`: each compiler's SHA-256 (`compiler-tNAME` is the build with the timing patch, `compiler-cNAME` with the
  counters), the build and chain statuses, `commit-identical.txt`, `base.commit` (the clone's last base, `3a7ab4d4`).
- `patches/`: the variants; `skip`, `s0` to `s5` and `c1` apply to main `1c68f218`, the others to `3a7ab4d4`.
- `profile/`: the 32-instruction function's samples by symbol for the base, s3 and s4, and the perf scripts' output.
- `scripts/`: the builds, gate, census and summaries as run (`chainN.sh` is each step's order).
- `mutants/`: the planted faults and their results.

The compilers themselves (220 MB each) and the trees are not kept; `scripts/mk.sh` builds each from its patch.
