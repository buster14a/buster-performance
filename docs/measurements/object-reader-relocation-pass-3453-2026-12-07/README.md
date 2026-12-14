# #3453's object reader: the relocation pass an object, and the gate against main (2026-12-07)

buster#3453's `import_object_scalar` item: `import_object` reads a relocatable object on one path, eight records at
a time, and the reader of a record at a time goes. The reader commits handed over on 2026-12-07 (`o8`, [the
store-forwarding record](../store-forwarding-3453-2026-12-07/README.md)) still lost to main's vector reader on
`benchmark-import`'s function-sections and many-sections rows (gate g10: 1.021-1.032 and 1.021-1.038). This record
has what closed that: where the instructions of a relocation section went, the pass that replaced it, and the gates.

All times are from the Ryzen 7 9700X (`benchpress`), Release builds, under the host's lock a run, pinned to CPU 2 with
`BUSTER_TEST_HOST_BUSY=0`. Ratios are head/base, under 1 is faster. The base is main `6cf2b93f` with
`patches/ob2.patch`, which makes main's `benchmark-import` time `import_object_vector` alone, as the head's times its
one reader alone. The commits named here (`2ed6b472`, `60dbaead`, `fd7fea2e`, `e3a87fc8`, `00a61abe`, `8f2a617c`)
were buster's branch `claude/epic-cannon-nnaf6f` before it was squashed for the pull request; each is in
`patches/commits.tar.xz` as its `src/` over main `6cf2b93f`. `8f2a617c` is the merged form's source (`00a61abe` with
`patches/e15.patch`, and the names' fixtures in `import_test.c`).

## Where a section's instructions went (`steps/`)

A standalone build of the `import_benchmark.c` unity unit (`scripts/cc.sh`: the Release flags, `-march=znver5`) runs
in a cloud container, where `stephist` (buster-performance `tier1-vector-lexer-breakdown-1344-2026-11-14/stephist.c`)
single-steps one call and counts every instruction. `scripts/step.sh` steps the reader's call for the
function-sections object of `--units 1 --functions 400` (call 2,782 of the run): 400 functions, 410 relocation
sections, 914 batches, 5,257 relocations. `steps/NAME-fs.func` has the counts by function.

| Tree | Instructions | |
|---|---|---|
| main (`import_object_vector`) | 425,908 | about 500 a relocation section |
| `h0`: the handed-over reader, rebased (`2ed6b472`) | 435,403 | +24 a function |
| `e1`: `h0` with the batch loop out of line | 432,865 | |
| `e2`: the pass an object, a fast path a section, targets by a gather (`60dbaead`) | 342,239 | |
| `e3`: `e2` with a scalar load a target (`patches/e3-scalar-targets.patch`) | 378,239 | |
| `e6`: `e3` and the out-of-order hint (`fd7fea2e`) | 409,981 | the same source but for the hint: register allocation |
| `e7`: `e6` with the GOT kinds as a mask of the batch (`patches/e7.patch`) | 371,236 | |
| `e8`: `e7` with the batch loop out of line | 399,083 | +68 a section for the call |
| `e9`: `e7` with the gather (`patches/e9.patch`) | 334,826 | |

Main and `h0` set the pass up again for every section: everything was inlined into one function, so each section
reloaded the tables' pointers and counts from the link, juggled the section's flags through the stack, and ran a
second loop over the stored kinds, 64 at a time, to find the GOT kinds (88% of this object's batches have one).
`import_vector_relocation_sections` keeps the object's tables, the columns and their counts in locals from one
section to the next, stores a section's fixups straight into the columns, and reads a GOT kind's instruction into a
mask of the batch that blends `GOTPCREL` into the kinds before their one store.

After the foreign linker's check below, the pass's state became a struct both readers share (`ImportFixupPass`,
head `00a61abe`): 381,750 instructions with a scalar load a target (`steps/e11-fs.func`), 344,171 with the gather
(`steps/e13-fs.func`, `patches/e13-gather.patch`). The merged form (`e15`: `00a61abe` with `patches/e15.patch`, the
gather and the names' change below) is 336,264 (`steps/e15-fs.func`).

## Quick gates (`gates/q*.txt`)

Each is `scripts/gate.sh` with `PLACES=plain`: `benchmark-import` whole, three rounds, the two compilers' order
swapped every round; `scripts/gatesum.py` prints the medians' ratios. They chose between the variants; the full gate
below decides.

| Gate | Head | program | function sections | many sections | runtime objects | static runtime objects |
|---|---|---|---|---|---|---|
| q0 | `h0` | 0.994 | 1.009 | 1.048 | 1.009 | 0.998 |
| q2 | `e2` | 1.002 | 0.899 | 0.782 | 1.084 | 1.117 |
| q3 | `e3` | 1.019 | 0.905 | 0.828 | 0.992 | 1.016 |
| q4 | `e4`: `e2` and the hint (`fd7fea2e`) | 1.074 | 0.956 | 0.885 | 0.963 | 0.997 |
| q5 | `e5`: `e4` with the symbols' ids stored a whole batch (`patches/e4-slack.patch`) | 1.054 | 0.938 | 0.906 | 0.975 | 0.987 |
| q7 | `e7` | 0.985 | 0.893 | 0.815 | 0.948 | 0.979 |
| q9 | `e9` | 0.979 | 0.887 | 0.772 | 1.004 | 0.986 |
| qa | `e9` over `e7` | 1.001 | 0.997 | 0.965 | 0.992 | 1.009 |
| q12 | `e12`: the shared pass (`00a61abe`) | 1.001 | 0.910 | 0.852 | 0.955 | 0.987 |

What they showed:

- `e2`'s loss on the runtime rows went away with either of two changes, a scalar load a target (`e3`) or the hint
  (`e4`), so the quick gates don't say which caused it. A tenth of libc's and libgcc's members have a relocation
  section whose fields are out of offset order, and `e2` passed over such a section three times: the fast path, the
  general pass over the unsorted entries, then the sorted copy. With the hint the general pass sorts first. On the same
  tree the gather against the scalar loads (qa) is within 1% on both runtime rows.
- The same source can cost 8% more instructions for an unrelated change (`e3` to `e6`: the hint), because clang's
  register allocation of the one big function changes. The GOT kinds as a call out of line cost a spill of four `zmm`
  registers around 88% of the batches; as a mask of the batch (`e7`) they cost none.
- A full store of the symbols' ids (`e5`), so that the relocation pass's loads of them could be forwarded, changed
  no row by more than the quick gates' noise (about 2%) against `e4`.

## The first full gate, and the symbol pass (`gates/g1.txt`, `gates/g2.txt`, `steps/*-pr.*`)

`scripts/gate.sh` whole: the base and the head, each as built and at four placements of `import_benchmark.c`
(`./build.sh shifts`, 64, 448, 1,024 and 2,560 bytes), the two taking turns, three rounds. The ranges are over the
five placements.

| Row | g1: `00a61abe`, a scalar load a target | g2: `00a61abe` with the gather |
|---|---|---|
| program, 64 objects | 0.996-1.013 | 1.000-1.012 |
| function sections | 0.902-0.910 | 0.893-0.902 |
| many sections | 0.832-0.842 | 0.793-0.809 |
| runtime objects | 0.955-1.024 | 0.942-1.072 |
| static runtime objects | 0.990-1.012 | 0.983-1.043 |
| `runtime_import`, end to end | 0.989-1.002 | 0.997-1.014 |
| `runtime_import_static`, end to end | 1.003-1.014 | 1.003-1.021 |
| `runtime_import_static_pie`, end to end | 1.000-1.019 | 1.011-1.027 |

The gather is the same or faster on every reader row (1% on function sections, 4 to 5% on many sections), so the
targets are a gather. But the program and runtime rows were only at parity with main, with single placements above
1.00, and the head's instructions a record were within 1% of main's on them (program 65.77 against 66.26, runtime
objects 234.71 against 236.83, static runtime objects 219.28 against 216.48).

Those rows are the symbol pass's. `scripts/stepp.sh` steps the reader's call for the program object of
`--units 1 --functions 400` (call 2,760: 455 symbols, 5,257 relocations); `scripts/passes.py` gives
the counts by the pass each instruction was inlined from (`steps/NAME-pr.passes`) and `scripts/inl.py` by the line of
the symbol pass (`steps/NAME-pr.sym`):

| Tree | Instructions | relocations | symbols, with the name arena's pushes |
|---|---|---|---|
| main | 206,354 | 134,154 | 68,686: 151 a symbol |
| `e11` = `00a61abe` | 194,677 | 120,454 | 70,551: 155 a symbol |
| `e14` = `e11` with the names' change | 186,787 | 120,454 | 62,715: 138 a symbol |
| `e15` = `e14` with the gather | 162,722 | 96,385 | 62,715 |

The benchmark's program objects have 1,208 symbols and 2,613 relocations each, so three quarters of that row's
instructions are the symbol pass, which the reader commits had made 3% dearer than main's: a test of every name's
length in the lengths' loop, and more of the one function's values kept on the stack. The name arena's pushes are
counted with the symbols (57 instructions each: one a batch of eight names before `e14`, one an object after). Per
symbol `e14`'s pass spends 24 instructions on a name's length, 19 on its row, 11 on its hash and about 32 on its record and copy; a push from the
name arena a batch was a call in the names' loop, with seven `zmm` registers saved and nine loaded around it. `e14`
(in `patches/e15.patch`) sums the lengths eight at a time and pushes the object's names once; the lengths' loop
carries an OR of what would refuse a name, and which name a table or the arena refuses is found out of line
(`import_vector_name_stop`), as one name at a time would find it.

## The full gate of the merged form (`gates/g3.txt`)

`f3` is `00a61abe` with `patches/e15.patch`: `import.c` as merged. Five rounds, five placements
(`gates/compilers.sha256`); `gates/g3.txt` has the times, then the cycles and the instructions of each row
(`scripts/gatesum.py DIR base f3 cycles`).

| Row | time | cycles | instructions |
|---|---|---|---|
| program, 64 objects | 0.965-0.969 | 0.966-0.969 | 0.862 |
| function sections | 0.867-0.878 | 0.867-0.879 | 0.839 |
| many sections | 0.756-0.792 | 0.755-0.792 | 0.784 |
| runtime objects, 307 | 0.949-0.980 | 0.948-0.980 | 0.960 |
| static runtime objects, 2,627 | 0.966-0.982 | 0.969-0.982 | 0.973 |
| `runtime_import`, end to end | 0.990-0.996 | 0.983-0.992 | 0.989 |
| `runtime_import_static`, end to end | 0.990-1.011 | 0.997-1.010 | 0.994 |
| `runtime_import_static_pie`, end to end | 0.996-1.017 | 1.000-1.014 | 0.994 |

Every row that times the object reader is faster than main's vector reader at every placement. The static runtime's
end-to-end rows, a third of whose time is the object reader (the rest is the probes, the archives' reads and the
binding), are within 1.7% either way with 0.6% fewer instructions; one compiler's rounds of that row differ by as
much (2,158 to 2,192 µs in three rounds of `f3` as built). The other rows of `benchmark-import` (libraries, archives,
the exports' index) run no code the change touches and are within 1.1%, but for two: `libc_nonshared.a`'s, 0.09 µs
at its print's resolution (0.10 once), and `table: build` (1.07 to 1.12), which is the benchmark's own
open-addressing table, the index's comparison, with the same 17.13 instructions an export on both sides.

## The gate of the pull request's head against current main (`gates/g4.txt`, `gates/g5.txt`)

The pull request ([buster14a/buster#4462](https://github.com/buster14a/buster/pull/4462)) is the reader rebased onto
main `a6babab2`, head `3af5630b`. Main did not change `import.c` between `6cf2b93f` and `a6babab2`. `m1` is main
`a6babab2` with `patches/ob2.patch`, `h1` the head; three rounds, five placements (`gates/g4.txt`: times, cycles,
instructions; the compilers' hashes and every log in `logs-g4-g5.tar.xz`).

| Row | time | cycles | instructions |
|---|---|---|---|
| program, 64 objects | 0.956-0.967 | 0.957-0.967 | 0.862 |
| function sections | 0.874-0.882 | 0.874-0.884 | 0.839 |
| many sections | 0.788-0.795 | 0.788-0.794 | 0.784 |
| runtime objects, 307 | 0.959-0.973 | 0.959-0.973 | 0.960 |
| static runtime objects, 2,627 | 0.980-0.993 | 0.979-0.991 | 0.973 |
| `runtime_import`, end to end | 0.999-1.006 | 0.989-1.006 | 0.989 |
| `runtime_import_static`, end to end | 0.989-1.008 | 0.997-1.017 | 0.994 |
| `runtime_import_static_pie`, end to end | 0.998-1.009 | 0.994-1.011 | 0.994 |

The reader's rows agree with `g3`. One row that runs none of the changed code moved in this build: `import_library`
of `libc.so.6`, 11.29 to 11.40 µs against 11.00 to 11.08 (1.024 to 1.034), with the same 82.22 instructions a name on
both sides. The same row was 1.000 to 1.005 in `g3`, 1.009 to 1.021 in `g2` and 1.005 to 1.019 in `g1`, three other
builds with the library reader's code unchanged: where the build places that code decides it. The five placements
don't vary it, since they move the benchmark's unit by multiples of 64 bytes. `gates/g5.txt` has the row for `h1`
with the unit's code 16, 32 and 48 bytes later (two rounds, `m1` as built beside each): 11.19, 11.32 to 11.35 and
11.24 to 11.29 µs against `m1`'s 10.88 to 11.20, so the alignment within a line moves it by up to 1.8% and the rest is
elsewhere in the placement. It is 0.3 µs of a link that imports `libc.so.6`.

## The foreign linker's relocation phase (`link/`)

`foreign_link_relocations` reads its objects' relocation sections with the reader's pass, so the reader's change is
the foreign linker's too. `scripts/linkgate.sh`: `link-foreign --lanes 1 --time -static` of
`benchmark-foreign-gc`'s 4,097 kept objects, pinned to CPU 2, 11 links a turn, the two compilers' order swapped
every round; `scripts/linksum.py` prints each phase's median (`link/l1.txt` to `l4.txt`).

| Check | Head | `convert.relocations`, µs | ratio | `convert` | total |
|---|---|---|---|---|---|
| l2 | `h0` | 128 to 139 | 1.086 | 1.010 | 1.010 |
| l1 | `e7` | 126 to 137 | 1.087 | 0.991 | 1.008 |
| l3 | `e12` = `00a61abe` | 128 to 111.5 | 0.871 | 0.988 | 0.996 |
| l4 | `f3` | 130 to 115 | 0.885 | 0.959 | 0.982 |

The handed-over reader had made the foreign linker's relocation phase 9% slower, and `e7`, whose pass an object was
`import_object`'s alone, left it there: the foreign linker still called the general reader of one section, 41
instructions a section dearer than main's (the standalone harness with the fast path turned off;
`scripts/perflink.sh` and `scripts/statlink.sh` are the profile and the counters of that link). With the pass's
state in `ImportFixupPass` the foreign linker's loop over an object's sections keeps it too, and the phase is 11 to
13% faster than main's.

## Files

- `gates/g4.txt`, `gates/g5.txt`, `logs-g4-g5.tar.xz`: the pull request's head against main `a6babab2`.

- `gates/`: `scripts/gatesum.py`'s tables of every gate, and the compilers' SHA-256. `link/`: `linksum.py`'s.
- `logs.tar.xz`: the gates' and the link checks' logs as `benchpress` wrote them (`gate-NAME/COMPILER-ROUND.log`,
  `linkgate-NAME/COMPILER.txt`), the chains that ran them and the status files.
- `patches/`: `ob2.patch` (the base's benchmark), and each variant over the commit named in the tables.
- `scripts/`: `mk.sh` builds a compiler and its placements on `benchpress`; `gate.sh`, `gatesum.py`, `linkgate.sh`,
  `linksum.py`; `cc.sh`, `step.sh`, `stepp.sh`, `attr.py`, `passes.py`, `inl.py`, `byfn.py`, `cmp.py`, `ann.py` are
  the standalone harness (they name this session's scratch directory; `standalone-main.c` is its `main`).
