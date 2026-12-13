# Graft: recompiling only the functions that changed, over the wavefront engine (buster#4991)

Measured 2026-12-13 on the Ryzen 7 9700X (`benchpress`), every run under the host lock, one project per hold.
Sources: [buster `64b39af2`](https://github.com/buster14a/buster/commit/64b39af2) (branch
`claude/festive-pasteur-ymnrmw`, on top of #4982's head `7215790f`). Design and limits:
[buster#4991](https://github.com/buster14a/buster/issues/4991) and `docs/commands/graft.md` there.

## What was asked, and what is measured

The goal was a compiler "orders of magnitude faster single threaded than wavefront" on RAD, Lua, musl and SQLite.
A compile from scratch cannot be: #4961's own isolated kernels for sqlite3.c sum to about 10 M user cycles plus
4.4 M in the kernel (2.7 ms against wavefront's 10.4 ms, a factor of 4), and 100x would be less time than reading
the 9.5 MB file. Graft is the other way to get there: it keeps what the last compile learned and, when a function
body changes, compiles that body alone and patches the object. Its result must be the bytes a compile from scratch
gives, and is checked to be (below).

So the factors below are for **rebuilds**. A first build is a little slower than wavefront, and so are the two
cases where graft compiles everything again and records as it goes. They are in the tables, not left out.

## Results

`wf_graft_bench` (in the buster tree): every timed run is a fresh process pinned to CPU 2, started with vfork;
the cases of a round are interleaved; after every graft build the objects are compared with the reference
driver's. Medians of wall time, ms; `x` is wavefront's median over the case's. "Inputs read" builds hash every
input file; "stat trusted" builds (`--graft-trust-stat`) believe size, inode and modification time for files
that did not change, as make does. Raw output with min, max, CPU time and every sample: [raw/](raw).

| | SQLite `sqlite3.c` | RAD `raddbg_main.c` | Lua, 33 units | musl, 1,336 units |
|---|---|---|---|---|
| rounds | 15 | 11 | 15 | 11 |
| **wavefront from scratch** (`buster-wf-cc`) | **11.09** | **53.99** | **11.91** | **49.40** |
| wavefront at #4982's head (before this branch's engine fixes) | 11.01 | 53.76 | 11.92 | 49.02 |
| a process that does nothing | 0.165 | 0.210 | 0.152 | 0.255 |
| graft, first build | 12.08 (0.92x) | 56.27 (0.96x) | 12.98 (0.92x) | 53.65 (0.92x) |
| graft, nothing changed, inputs read | 0.836 (**13.3x**) | 3.34 (**16.2x**) | 0.496 (**24.0x**) | 3.05 (**16.2x**) |
| graft, nothing changed, stat trusted | 0.241 (**46x**) | 0.553 (**98x**) | 0.263 (**45x**) | 1.45 (**34x**) |
| graft, first edit of a unit (it gets its index) | 26.9 (0.41x) | 104.5 (0.52x) | 6.01 (1.98x) | 5.22 (9.5x) |
| graft, edit in a function, inputs read | 2.57 (4.3x) | 9.96 (5.4x) | 1.91 (6.3x) | 3.89 (**12.7x**) |
| graft, edit in a function, stat trusted | 1.72 (6.5x) | 4.32 (**12.5x**) | 1.24 (9.6x) | 2.56 (**19.3x**) |
| graft, edit in the largest function, inputs read | 5.53 (2.0x) | 18.8 (2.9x) | | |
| graft, edit in the largest function, stat trusted | 5.13 (2.2x) | 14.1 (3.8x) | | |
| graft, edit that moves lines, first | 9.95 (1.11x) | 17.4 (3.1x) | | |
| graft, edit that moves lines, next, inputs read | 2.07 (5.4x) | 9.86 (5.5x) | | |
| graft, edit that moves lines, next, stat trusted | 1.73 (6.4x) | 5.38 (**10.0x**) | | |
| graft, edit outside any function (single unit) | 26.1 (0.42x) | 107 (0.50x) | | |
| graft, edit in a header every unit reads (batch) | | | 12.9 (0.92x) | 54.3 (0.91x) |

Read plainly:

- **Nothing changed: 13x to 24x with every input read, 34x to 98x trusting stat**, in all four projects. With stat
  trusted the build is within 0.08 to 1.2 ms of a process that does nothing.
- **One function edited: 4.3x to 12.7x with inputs read, 6.5x to 19.3x trusting stat.** An order of magnitude for
  musl in both modes and for RAD trusting stat; not for sqlite3.c (one 9.5 MB file that has to be read and hashed
  whole to find the edit: 0.6 ms of the 1.3 ms the patch takes inside the process) nor for Lua with inputs read.
- **Slower than wavefront**: a first build by 4% to 9% (the manifest of its inputs); the first build after a unit's
  first edit, which records the unit (1.9x and 2.4x wavefront's time for the two single units; in a batch only the
  edited unit is recorded, so Lua and musl stay ahead); an edit outside every function body of a recorded unit, which
  compiles and records the unit again (2.0x to 2.4x wavefront's time); a header edit in a batch (every reader is
  compiled plainly: wavefront's time plus the manifest).
- The largest function of sqlite3.c (`sqlite3VdbeExec`, 396 KB with its environment) and of RAD cost what
  compiling them costs: 2x to 3.8x.

The baselines for edits are generous to wavefront in one way and to graft in another: wavefront has no rebuild
mode, so for Lua and musl the comparison is with compiling all units in one command, as #4961 measures them. A
build system that ran wavefront on one changed file would pay about one unit's compile plus a process.

## Where a patch's time goes

`raw/phases-sqlite-64b39af2.txt`: the driver's own clock, sqlite3.c, an edit in `sqlite3Strlen30` that keeps the
code's size (the bench's edit above adds a statement, and every later address moves).

| | us |
|---|---|
| open the index | 4 to 7 |
| verify: hash sqlite3.c and its 169 headers segment by segment | 600 to 700 (358 to 519 trusting stat) |
| plan: environment and reduced unit (2.3 KB) | 38 |
| compile the reduced unit, extract | 137 to 155 |
| write the patched object (2.2 MB) | 412 to 461 (382 to 410 trusting stat) |
| update the index | 2.5 |
| **total inside the process** | **1,300 to 1,440** (1,030 to 1,260) |

(The first patch after a recording also creates the spare object file: 1,884 us.)

At the start of this session the same build took 2,220 to 2,350 us inside the process. What changed it: transparent
huge pages off for cached builds (the kernel was clearing 2 MB per first touch: 31% of the build), the object
written as it is made instead of built in a 2 MB scratch copy, one object copy instead of two, written over a
spare file whose pages exist, and no owner lookup for addresses outside the targets.

A recording compile of sqlite3.c is 25.6 ms against 11.1 ms plain. That is why a first build no longer records.

## Correctness

`raw/gates-307-64b39af2.log`, on the 9700X with the znver5 builds, seed 307; every graft build's objects are
compared with a compile from scratch by the reference driver:

| gate | builds | patched by function | objects that differ |
|---|---|---|---|
| test programs (`tests/graft`) | 2 | | 0 failed |
| numbering (structs, arrays, identifiers started higher): sqlite3.c, raddbg_main.c, lvm.c | 27 | | 0 |
| edits of sqlite3.c | 300 | 91 | 0 |
| edits of Lua's 33 units, one at a time | 1,320 | 856 | 0 |
| edits of 100 musl units | 2,000 | 1,227 | 0 |
| edits of four RAD files in the unity build | 200 | 174 | 0 |
| edits of `tests/graft/edits/include_next_macro.c` | 100 | 79 | 0 |
| Lua as a batch, units and headers edited | 201 | | 0 |
| musl as a batch | 81 | | 0 |
| `tests/graft/include_next` as a batch | 81 | | 0 |

In the cloud container the same gates ran over about 42,000 edits of this session's builds, with one object that
differed (the defect below); on the build with that fixed: 7,160 edits, 4,527 patched, 0 differ.

### What the gates found in graft this session

One edit in 6,880 of sqlite3.c gave a different object (`powerOfTen`'s tables twice as long). The cause was
older than the session's changes: the recorder took its list of files from the engine's reusable copies, and the
engine keeps none for a file reached by `#include_next`, which is how clang's `stdint.h` and `limits.h` hand over
to glibc's. Every `#define` of such a file was missing from the log (66 of 331 macro events for a unit that
includes `stdint.h`), the file was not among the unit's inputs, and a body compiled alone had `UINT64_C`
unexpanded; inside a static initializer the engine takes `UINT64_C(1)` as two elements. The manifest of
unrecorded units had the same blind spot: a change in such a file left objects stale. Both are fixed (`f221a22e`,
`64b39af2`), with two fixtures that fail on the build before (27 of 60 edits; 7 of 81 batch builds) and a check
at the end of every recording that the logged directives agree with the engine's macro table.

### What the gates found in the engine (earlier in the work, fixed on the branch)

1. `60725cd1`: a struct's number was read as type flags, so a branch on a struct pointer compiled differently
   with the unit's structs numbered from another base.
2. `1e14ec1e`: a cached macro expansion plan stayed valid after a macro it depended on was redefined, when its
   dependency list had overflowed (a 24-entry X-macro list: wrong value from scratch).
3. `2e0e9f80`: a label's offset kept its value from an earlier tile, and a jump displacement depended on what
   was compiled before.
4. `12c79b4b`: a string literal copied into the source arena was read as prefixed by whatever byte lay before
   it, so `sizeof` of a macro-body string doubled or quadrupled in batch mode after certain units. This one
   reaches the production driver: `buster-wf-cc` at #4982's head gives a different `llex.o` for Lua compiled as
   a batch than alone, once `lgc.c` holds the edit in `raw/lua-batch-sizeof-repro.patch` (sources at
   `/dev/shm/graft-4991/lua/src`: the defect depends on arena offsets, hence on path lengths).

## What graft does not do

- It does not make a compile from scratch faster.
- A unit is patched by function only for edits inside function bodies of files it reads once. Text outside
  bodies, `-include`, aliases, and a few shapes of body (listed by `--graft-census`) mean a full compile.
  The census: sqlite3.c 2,605 of 2,605 bodies; RAD 7,459 of 7,493 (99.1% of body bytes).
- The object is trusted by what `stat` says of the output path (device, inode, size, both times) and, when inputs
  are read, by its hash. Remove the output and the unit is compiled again.
- Every build is one process and one thread. Nothing runs in the background.

## Reproducing

On `benchpress`, in `~/buster-fast-bench/4991-claude` (scripts in [scripts/](scripts); corpora copied by
`setup.sh` into `/dev/shm/graft-4991`):

```sh
EXCLUSIVE_OWNER=... ~/buster-fast-bench/exclusive.sh ./build2.sh src-64b39af2
EXCLUSIVE_OWNER=... ~/buster-fast-bench/exclusive.sh ./gates2.sh 307
EXCLUSIVE_OWNER=... ~/buster-fast-bench/exclusive.sh ./bench2.sh sqlite 15   # rad 11, lua 15, musl 11
EXCLUSIVE_OWNER=... ~/buster-fast-bench/exclusive.sh ./phases3.sh
```

`src-64b39af2` is `git archive 64b39af2 src/buster tools/wavefront tests/graft`; `base-7215790f` the same for
#4982's head. Builds: `clang -O3 -march=znver5 -fno-strict-aliasing -static` (clang 23.1.1), kernel 6.18.50,
transparent huge pages `always`, work directory on tmpfs. SHA-256 of the binaries timed (`raw/host.txt`):

```text
655ac44a29a99b95bff8cc1f0ab59e3fd4786b096af41f13c48bb7465a72f2cd  buster-wf-cc (the reference: wavefront at 64b39af2)
cdb632b5d77100fff4b52ccaea3d14aa1e7a9bf4e2c59a95092fea0d5bdce77a  buster-wf-cc-base (wavefront at 7215790f)
42e66d354d824445c8cde22620b785fc5ed2d55f3832c80d49765710662ec01f  buster-wf-graft
```

RAD expands `__DATE__`: its runs pin `SOURCE_DATE_EPOCH=1765584000`, and its objects are checked against graft's
driver with the cache off (the production driver does not pin the date); the time from scratch is the
production driver's.
