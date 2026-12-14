# The IR verifier's last rows on the exact check: ABI calls by a vector form, the rarer rules measured

2026-12-08. [buster14a/buster#4317](https://github.com/buster14a/buster/issues/4317), a follow-up of
[#3449](https://github.com/buster14a/buster/issues/3449) under [#2924](https://github.com/buster14a/buster/issues/2924)'s
rule: a scalar route goes only once the vector form is at least as fast at every size on the 9700X.
[The deferred-rows record](../ir-verifier-deferred-3449-2026-12-08) left the exact check
(`ir_check_instruction`, one row at a time) 4,882 of the 12,682,711 rows of sqlite3.c's, Lua's and musl's `--tier1`
compiles: 1,406 calls that pass or return a record by value (calls with ABI records) and 3,476 rows of the rarer rules
or with columns the batch refused. This record measures vector forms of both groups:

- **The calls with ABI records** are decided by the call's vector form (`ir_call_proved`), with their records' sizes
  loaded 16 at a time. Faster than the exact check in every cell measured: 0.80 to 0.97 of its time. The exact check
  keeps 3,476 rows, 0.027% of those compiles'.
- **The rarer rules** (hinted and indirect branches, atomic and segment accesses, stack rows, fences) as masks over
  the rows a batch left: slower than the exact check where a batch of 16 rows holds one such row, which is already
  denser than compiled code, and faster from four a batch. They stay on the exact check.

Release builds, each run under the host's lock on CPU 2; the host, the toolchain and the scripts are the
deferred-rows record's.

## The shapes measured

`benchmark-ir --only verify --rows KIND [--every N]` (new in the pull request) builds a function with one row of KIND
in every N rows (16, the default: one a batch; 4: four a batch; 1: every row) among the common rows: `hint` (a
conditional branch with a hint), `indirect` (an indirect branch of four labels), `atomic` (an atomic access),
`stack` (a stack pointer's row), `fence`, and `abi` (a call of two arguments with records, the first a 24-byte record
passed by value). The two branch kinds end blocks of N rows, the others stand in blocks of 32. Compiled code has one
row of the rarer rules in 234 batches and one call with records in 578 (3,476 and 1,406 in 812,647 batches), so one
a batch is already far denser than a compile; the corpus gate measures the compiles themselves. `scripts/rows.sh`
runs each shape at seven sizes (32 to 262,144 rows) by each compiler in turn, the order turning each round, and
`scripts/rows_table.py` gives the medians of nanoseconds per row and their ratio. `scripts/gate.sh` is the deferred-rows record's gate: `ir_check_rows`' ticks
by function size over the four compiles (`-c --tier1` of sqlite3.c, Lua 5.4.8 and musl, and `--tier1
--tier1-passes=+all` of sqlite3.c), `benchmark-ir` and `benchmark-ir-source --only verify`.

## The rarer rules as masks: slower at one row a batch

`patches/r1.patch` (against `b0`: main `3a7ab4d49` with #4501's commit and the shapes; the full variant with its
tests is `patches/rest-forms-final.patch`) decides the hinted branches, the atomic and segment accesses, the stack
rows and the fences of a batch's left rows as masks over the batch's columns, loaded again in the pass after the chunk
(`ir_check_rest`), and an indirect branch's labels 16 at a time. `rows/w1.md`, five rounds, r1's time over b0's:

| rows | one in | 32 | 128 | 512 | 2,048 | 8,192 | 32,768 | 262,144 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| hint | 16 | 0.973 | 0.994 | 1.068 | 1.086 | 1.090 | 1.089 | 1.087 |
| hint | 4 | 0.863 | 0.794 | 0.837 | 0.834 | 0.837 | 0.832 | 0.839 |
| indirect | 16 | 1.122 | 1.301 | 1.355 | 1.364 | 1.368 | 1.371 | 1.369 |
| indirect | 4 | 1.200 | 1.215 | 1.242 | 1.238 | 1.242 | 1.241 | 1.229 |
| atomic | 16 | 1.009 | 0.988 | 1.037 | 1.042 | 1.051 | 1.053 | 1.045 |
| atomic | 4 | 0.940 | 0.753 | 0.783 | 0.785 | 0.791 | 0.785 | 0.785 |
| atomic | 1 | 0.697 | 0.373 | 0.371 | 0.375 | 0.377 | 0.375 | 0.384 |
| stack | 16 | 1.011 | 1.028 | 1.082 | 1.077 | 1.080 | 1.080 | 1.084 |
| stack | 4 | 0.981 | 0.895 | 0.939 | 0.922 | 0.937 | 0.937 | 0.933 |
| stack | 1 | 0.784 | 0.516 | 0.528 | 0.510 | 0.517 | 0.521 | 0.529 |
| fence | 16 | 1.029 | 1.052 | 1.106 | 1.110 | 1.108 | 1.107 | 1.104 |
| fence | 4 | 0.997 | 0.948 | 1.004 | 0.997 | 1.003 | 0.998 | 1.000 |
| fence | 1 | 0.857 | 0.608 | 0.617 | 0.602 | 0.605 | 0.604 | 0.612 |

The mask forms load the batch's opcodes, flags and operand columns again and compute every rule's mask for the one
row; the exact check of that row is a switch and a few loads. With one such row a batch they cost 4% to 11% more from
512 rows; with four a batch they take 0.75 to 1.00 of the time, and with 16 a batch 0.37 to 0.86. The indirect
branch's labels, 16 at a time, cost 12% to 37% more at one a batch and 20% to 24% more at four. Compiled code is at
the thin end of that table, one such row in 234 batches, so by #2924's rule the exact check stays for them. Over the four compiles
(`gates/g11.md`, nine rounds) r1's `ir_check_rows` reads 1.000 of b0's over all rows (0.995 to 1.002 by round), and
`benchmark-ir-source` 91.93 instructions an entry against 91.40.

A form that could win would have to cost a batch with one such row less than the exact check of it does: a lean form
per kind entered only for the kinds a chunk holds, or the batch keeping its columns' verdicts apart from the rows it
has no rule for, so that the pass after the chunk reloads nothing. Neither was built.

## The calls with ABI records

`ir_call_proved` checked a call's callee, result and arguments, 16 arguments at a time, and left a call with ABI
records to the exact check: such a call's result row is a pointer where the record comes back in memory, and each
argument whose record has a size (an aggregate passed by value) is a pointer whatever the callee's type says. Five
forms of those two rules inside the vector form, each against b0 (`patches/r2.patch` to `r6.patch`):

| | form | `--rows abi`, 32 rows, one a batch | 128 rows, one a batch | 128 rows, every row | corpus, `ir_check_rows`, all rows | `benchmark-ir-source`, instructions an entry (b0 91.40) |
|---|---|---:|---:|---:|---:|---:|
| r2 | one form, the records' rules behind a test, sizes by a gather | 0.994 (`w6`) | 0.964 | 0.829 | 0.999 (`g12`) | 91.82 |
| r3 | two forms by a constant flag, the records' out of line, a gather | 1.007 (`w6`), 1.002 (`w9`) | 0.965 | 0.888 | 0.998 (`g13`) | 91.37 |
| r4 | r3 with the records' form inline | 1.003 (`w6`) | 0.964 | 0.818 | 1.000 (`g14`) | 91.67 |
| r5 | r3 with the sizes by three masked loads and two permutes | 1.002 (`w9`), 1.001 (`w10`) | 0.953 | 0.797 | 0.996 (`g15`) | 91.37 |
| r6 | r5 with the records' form inline | 1.006 (`w9`), 1.004 (`w10`) | 0.954 | 0.763 | 1.001 (`g15`) | 91.88 |

`w6` and `w9` are 30 rounds at 32, 64 and 128 rows; `w3`, `w5`, `w7` and `w10` are 11 to 15 rounds at the seven
sizes. One form behind a test (r2) put the test and the records' loads in every call's path: 0.42 instructions an
entry more on sqlite3.c, whose calls have no records. A second, out-of-line form that the first falls into (r3) took
them out again; its gather of 16 sizes for a call of two arguments cost more than the exact check in the 32-row
function. A record is three dwords and its size the third, so 16 records' sizes are in three vectors of dwords: ten
by a permute of the first two and six by one of the third (r5, `ir_passed_sizes`), which reads only the vectors that
hold a record. Inline (r4, r6) the records' form is faster where every row is such a call and costs sqlite3.c's
verification 0.3 to 0.5 instructions an entry, for 0.011% of the rows; r5 is the form the pull request takes.

`rows/count1.txt` (`scripts/count1.sh`, `perf stat` of the 32- and 64-row runs, three runs a build; the columns are
instructions, cycles, branch misses and branches, user mode): at 32 rows r2, r3 and r4 run 4% to 5% fewer
instructions than b0 in 134 M to 139 M cycles against b0's 135 M to 136 M, so that cell's ratios near 1.00 are fewer
instructions at no fewer cycles. Kinds no variant touches read 0.979 to 1.051 of b0 over five rounds (`rows/w2.md`) and 0.988 to
1.027 over 15 (`rows/w4.md`).

### The gate of the pull request's code

`b1` is #4501's merge head (`builds/base-b1-f1.commit`) with the shapes alone (`patches/b1.patch`), and `f1` the
pull request's change on it (`patches/f1.patch`). `rows/w11.md`, 15 rounds, f1's time over b1's:

| rows | one in | 32 | 128 | 512 | 2,048 | 8,192 | 32,768 | 262,144 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| abi | 16 | 0.966 | 0.954 | 0.947 | 0.960 | 0.959 | 0.961 | 0.963 |
| abi | 4 | 0.862 | 0.869 | 0.863 | 0.866 | 0.867 | 0.870 | 0.872 |
| abi | 1 | 0.829 | 0.804 | 0.803 | 0.814 | 0.809 | 0.809 | 0.810 |

`rows/w12.md`, 30 rounds at 32, 64 and 128 rows: 0.967, 0.956 and 0.960 with one such call a batch, 0.879, 0.882
and 0.877 with four, 0.826, 0.811 and 0.800 with every row one. (The 32-row function verifies in 4.0 ns a
row here and took 10.3 on b0: main's #4492, which the merge head has, skips an edge pass that took a microcode assist
in a function without edges.)

`gates/g16.md`, nine rounds over the four compiles, f1's `ir_check_rows` ticks over b1's by function size:

| rows in the function | functions | rows | f1 / b1, median | by round |
|---|---:|---:|---:|---|
| under 32 | 8,623 | 139,591 | 0.978 | 0.969 to 0.986 |
| 32 to 127 | 14,870 | 1,076,609 | 0.988 | 0.984 to 0.995 |
| 128 to 511 | 13,649 | 3,422,855 | 0.999 | 0.995 to 1.006 |
| 512 to 2,047 | 4,276 | 4,012,501 | 0.998 | 0.994 to 1.000 |
| 2,048 to 8,191 | 703 | 2,269,955 | 1.000 | 0.995 to 1.004 |
| 8,192 and more | 80 | 1,761,200 | 0.998 | 0.992 to 1.001 |
| all | 42,201 | 12,682,711 | 0.997 | 0.994 to 0.999 |

By compile, all rows: Lua 0.992, musl 0.992, sqlite3.c 0.995, sqlite3.c with every pass 0.998. The verifier's whole
time (rows, uses and control flow, whose code the change doesn't touch) reads 1.001 over all (0.998 to 1.002 by
round), and `benchmark-ir-source --only verify` 5.65 ms a pass against 5.64 (medians of nine) at 91.24 instructions
an entry against 91.27.

The other kinds, which the change leaves on the exact check, five rounds (`rows/w13.md`): 0.933 to 1.016, but
where every row is a fence, 1.011 to 1.026 from 128 rows. Fifteen rounds of the fence rows (`rows/w14.md`): 0.982 to
1.017 with one and with four a batch, 1.008 to 1.022 with every row one. The functions on that path (`ir_check_lanes`,
`ir_check_instruction`) are the same sizes in both builds at other addresses (`builds/symbols-b1.txt`,
`builds/symbols-f1.txt`), so that 1% to 2% is where the code sits, on a shape compiled code doesn't have (22 fences
in 12.7 M rows).

## Tests and planted faults

`test-ir`'s fixture of the rarer rules has a call with 18 records, 17 in registers and one in memory. The pull
request adds 51 breaks of it: each of the 17 register records given a size alone, and, with the records' locations
taken away so that the sizes alone decide, the same break and the call cut to end at that argument, which makes the
broken record the call's last. Every tests status is in `builds/` (`tests-*.status`: `test-ir`, `test-ir-simd`,
`test-ir-metamorphic`, `test-ir-optimize`, `test-ssa`, `test-ir-lowering`, `test-ir-parse`, each 0).

- `mutants/abi-form-mutants.py` plants 33 faults in the final form (`ir_call_rule`, `ir_passed_sizes`, the deferred
  pass's call of them); `test-ir` fails for each (`mutants/abi-form-results.txt`). Before the 51 breaks three
  survived, all in which vector a record's size comes from.
- `mutants/rest-forms-mutants.py` planted 63 faults in the rarer rules' mask forms; 62 failed `test-ir`
  (`mutants/rest-forms-results.txt`). The survivor dropped the atomic bit's test on an `i1` access, which the
  alignment rule refuses anyway: the verdict is the same.

## Files

- `rows/`: each `--rows` run's raw lines (`wN/rows.txt`: variant, round, kind, one in, rows, ns per row) and tables
  (`wN.md`, `wN-VARIANT.md`), and `count1.txt`. `w8`, a run of builds shifted in the executable, is left out: its
  builds failed (`build.sh shifts` takes a source's file name) and its rows are empty.
- `gates/`: each corpus gate's table (`gN.md`) and raw output (`gN-raw.tar.xz`).
- `patches/`: `b0.patch` (the shapes on #4501's commit, against main `3a7ab4d49`), `r1.patch` to `r6.patch`
  (against the same main), `rest-forms-final.patch`, `b1.patch` and `f1.patch` (against the merge head).
- `builds/`: the base commits, each compiler's SHA-256 (`compiler-NAME`, and `compiler-tNAME` with the timing
  patch), the builds', tests' and chains' statuses, and the verifier's symbols in b1 and f1.
- `scripts/`: `mk.sh`, `tests.sh`, `gate.sh`, `gate_table.py`, `rows.sh`, `rows_table.py`, `count1.sh`,
  `ticks_patch.py`, the chains that ran them and `pack2.sh`.
- `mutants/`: the two fault lists, their runners and results.
