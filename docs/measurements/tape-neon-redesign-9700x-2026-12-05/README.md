# Neon's tape-path redesign: the 9700X comparison and the 2026-12-06 rescue

The Gemini Neon session "High-Yield Redesign And SIMD Speedup" (2026-12-05/06) left a
tape-path prototype uncommitted on `antigravity/3743-redesign`, based on main
`3b71c5d9bb50d3206d58bfd1616505200e0cb77a`. This record keeps two states of that work:

- the **reviewed patch**, `a7055a3fc9fef65f7cf0aea8ee54736a96b66eb2fc5a41b53b7a5fcdfeb5080c`,
  seven files, 4,225 insertions and 1,638 deletions. Its 9700X comparison was measured
  on 2026-12-05 and is the `raw/primary/` data below;
- the **latest patch**, `55f7e0b544966b4840a49ebfc10b12ff09964b5ba3ce78b48ea0454dd661a1b6`,
  eleven files, 5,944 insertions and 862 deletions. It was rescued on 2026-12-06 as
  `antigravity/3743-redesign` commit `11c979b210d9e27751cdf0574081bfbbbfea8615`
  on [buster#3743](https://github.com/buster14a/buster/issues/3743). Its measurements
  below are local Zen 4 numbers; **it has not been measured on the 9700X yet**.

Neither state is mergeable as one change. The latest still miscompiles three
system-header deferral fixtures, and Lua reads 2.3% more instructions. The bulk
hex-initializer fast path is the part that clearly pays.

## Hosts and builds

- **9700X.** AMD Ryzen 7 9700X, Linux 6.18.50-2-lts, clang 23.1.4
  (`.../llvm-23.1.4/bin/clang`), Release `znver5-g0`, `BUSTER_HOST_ARCH=znver5`,
  `BUSTER_DEBUG_INFO=0`. Both binaries were built from `3b71c5d9b`: the baseline
  without the patch, the prototype with the reviewed patch. The run pinned CPU 2
  (`taskset -c 2` outside `perf stat`) and took the shared lock for each run.
  [The build logs](raw/build/) show the two units that hold the tape sources.
- **Local rescue.** David's Zen 4 laptop, clang 23.1.5, Release `native-g0`,
  `BUSTER_DEBUG_INFO=0`, built from a clean worktree at `3b71c5d9b` with the latest
  patch applied. The A/B uses the session's `/dev/shm/ab_local.sh` with
  `/dev/shm/compiler-main` as the baseline. These are not target-machine numbers.

## 9700X: reviewed patch `a7055a3f`

Thirteen samples per unit and build, alternating the builds, `perf stat` around one
compiler process. The full rows, commands, lock waits and host snapshots are in
[`raw/primary/`](raw/primary/); the medians are in
[`9700x-summary.tsv`](9700x-summary.tsv). Times are milliseconds; cycles and
instructions are millions.

| unit | base ms | new ms | wall | base cyc:u | new cyc:u | cyc:u | insns |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 13.914 | 13.936 | +0.16% | 67.252 | 66.993 | -0.39% | +1.63% |
| `raddbg_main.c` | 55.257 | 51.432 | -6.92% | 266.351 | 244.953 | -8.03% | -9.90% |
| `metagen_main.c` | 9.772 | 9.113 | -6.74% | 43.444 | 40.033 | -7.85% | -19.65% |
| `raddbg_server_main.c` | 11.041 | 10.431 | -5.52% | 49.140 | 45.266 | -7.88% | -17.25% |
| `radbin_main.c` | 16.752 | 16.054 | -4.17% | 77.201 | 72.636 | -5.91% | -10.44% |
| `lnk.c` | 20.172 | 19.282 | -4.41% | 94.830 | 89.092 | -6.05% | -8.96% |
| RAD assets (6.33 MB hex) | 3.716 | 2.190 | -41.06% | 15.601 | 6.849 | -56.10% | -82.97% |
| synthetic hex (7.76 MB) | 4.082 | 2.675 | -34.47% | 16.926 | 8.468 | -49.97% | -81.00% |
| intrinsic header fixture | 3.645 | 2.724 | -25.27% | 13.928 | 8.510 | -38.90% | -60.70% |

`sqlite3.c` is 9,507,037 bytes: 0.683 GB/s at the baseline and 0.682 GB/s with the
prototype, so the whole-unit goal moved nowhere on the target. The hex fixtures are
the exception: 6.33 MB / 2.190 ms is 2.89 GB/s (1.70 at the baseline) and the 7.76 MB
synthetic file is 2.90 GB/s (1.90). Those are synthetic byte tables, not whole C
units. RAD's denominator is each unit's distinct entered bytes from `units.tsv`, so
its GB/s figures are only comparable within the same column.

The reviewed patch's retained objects: the three fixtures (`assets`, `synthetic`,
`intrinsic`) were byte-identical; `sqlite3.c` and all five full RAD units differed.
[`latest/objects/sqlite-text-diff.txt`](latest/objects/sqlite-text-diff.txt) is the
latest patch's comparison; in the reviewed patch's retained pair, `sqlite3.c`'s
`.text` was identical and `.rodata.str1.1` differed. The latest patch's
`sqlite3.c` `.text` differs too; see
[`latest/objects/sqlite-text-diff.txt`](latest/objects/sqlite-text-diff.txt): 153
functions change size, and the example's only change is the scratch register used
for three stores. That is not automatically a semantic difference, but it means the
prototype does not preserve object bytes, and object identity must be checked per
workload. The measured object files themselves were not retained; their SHA-256s are
in `raw/primary/objects.sha256`, and the public base plus the patch regenerates them.

## Latest patch `55f7e0b5`: build and gates

The rescue worktree built in 142.5 s on four local cores (`./build.sh --config
Release`, `BUSTER_DEBUG_INFO=0`) with no warnings.

- [`latest/test-tape.log`](latest/test-tape.log): 130 programs at four window sizes
  with their frozen results, 236 refusals, 3 size-order pairs, 2 generated 1,500-
  function units, 2 table-growth units, the driver's fallback routing, and 138 `-g`
  programs. Pass.
- [`latest/call-graph.log`](latest/call-graph.log): 46 translation units, 49,017
  functions, 320,848 calls, 0 cycles, 0 split variables. Pass.
- The `BUSTER_HOST_ARCH=vector` build was not run for this rescue.

## Latest patch: correctness

The fixtures are the review's, in [`latest/correctness/`](latest/correctness/). Each
was compiled with the latest compiler by `--tape`, linked by clang, and run; the
`.comment` was checked so a fallback cannot count as a tape result.

| fixture | clang / baseline | reviewed `a7055a3f` | latest `55f7e0b5` |
| --- | ---: | ---: | ---: |
| long identifiers, same first 32 bytes and length | 23 | **7 (wrong global)** | 23 (fixed) |
| `__COUNTER__` in an unused `nodebug` inline | 1 | 0 (wrong) | 0 (wrong) |
| `#line 94` in a called `nodebug` inline | 94 | 1 (wrong) | 1 (wrong) |
| `__DEFAULT_FN_ATTRS` expanding to a constructor | 7 | 0 (dropped effect) | 0 (dropped effect) |
| `static inline` prototype then definition | 17 | safe fallback | safe fallback (`buster-fast`, bails) |

The long-identifier collision is fixed by the latest identifier-table work. The
three remaining failures are all in the deferred raw system-header function path.
The design boundary the review recommended still holds: preprocess at the definition,
bind the declaration and its expanded attributes there, then defer body code
generation. The current capture/replay path does not preserve the counter, the
`#line`, or the constructor.

## Latest patch: local four-corpus A/B

[`latest/ab-local-zen4.log`](latest/ab-local-zen4.log), one `perf stat` per row over
the listed repetitions, main `3b71c5d9b` against the latest patch. The last column
is the change of the median row as the harness prints it; negative is better.

| workload | reps | base ms | new ms | wall | user cycles | instructions | minor faults |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 5 | 136.00 | 118.00 | -13.2% | -8.8% | -3.2% | -16.4% |
| Lua 5.4.8, 33 units | 99 | 284.00 | 276.00 | -2.8% | -0.02% | **+2.3%** | -10.8% |
| RAD `raddbg_main` | 3 | 289.00 | 264.00 | -8.7% | -10.4% | -21.9% | +8.0% |
| RAD `metagen_main` | 5 | 87.00 | 82.00 | -5.7% | -8.0% | -19.8% | -3.1% |
| musl, 1,355 units | 1 | 2,509.00 | 2,388.00 | -4.8% | -4.6% | -1.9% | -16.1% |

Per compile, SQLite is 27.2 ms at the baseline and 23.6 ms with the latest patch
(0.349 to 0.403 GB/s on this laptop). The Lua instruction regression is the one the
session had already diagnosed: `front_intern_id` + `tape_ident_kind` replaced one
returned `TapeSlot*` lookup in the conditional/directive paths. The latest edits did
not remove it.

## Value

**Worth keeping, isolated:**

- the bulk raw-hex path (`front_try_raw_hex_bytes`): the only part with a clear,
  large, whole-fixture win (RAD assets -41% wall, synthetic hex -34%, both with
  identical objects in the reviewed patch), and the natural route toward the
  several-GB/s goal for byte-table-heavy units;
- the identifier-table work: the latest fixes the collision reproducer and the
  AESENC/VAESENC hashing and tiled `front_lex_names_text` are visible in the RAD and
  musl gains;
- the fast statement/condition/return emitters, which pass `test-tape`'s
  bit-identical check and account for part of SQLite's local -13%;
- the lazy predefines and the small-unit fault reductions (-16% minor faults on
  SQLite and musl locally).

**Do not ship as is:**

- the deferred raw system-header function path, which still drops constructors and
  moves `__COUNTER__`/`#line`; fix it with the review's design boundary or drop it;
- the Lua instruction regression; and
- the whole change as one commit. It is 5,944 insertions over eleven files and has
  three known semantic failures that `test-tape` does not cover. Split the hex path
  and the identifier/front-end work first, then decide the deferral separately.

**Magnitude.** On the reviewed patch's 9700X run, RAD's units gained 4 to 7% wall and
SQLite did not move; the latest patch's local gains are larger (SQLite -13%, RAD
-6 to -9%, musl -5%, Lua -3%), but they are Zen 4 numbers and the latest patch has
not been run on the 9700X. The several-GB/s goal is not met for whole C units:
SQLite stays at about 0.68 GB/s on the 9700X with the reviewed patch.

## Reproduction

```sh
# The two source states, each from a clean checkout of 3b71c5d9b
git checkout 3b71c5d9b
git apply source/neon-reviewed-2026-12-05.patch   # reviewed 9700X state
# or
git checkout 3b71c5d9b
git apply source/neon-latest.patch                # latest rescue state

# Build, test, call graph
BUSTER_DEBUG_INFO=0 ./build.sh --config Release
./build/compiler test-tape
./build.sh check-call-graph --config Release

# The correctness fixtures
cd latest/correctness
for c in idents counter line ctor proto; do
    /path/to/compiler --tape -c -isystem sys "$c.c" -o "$c.o"
    clang "$c.o" -o "$c"
    "./$c"; echo "$c: $?"
done

# The 9700X rows
bash measure.sh ...        # see raw/primary/commands.txt for the exact arguments
```

## Files

- [`source/`](source/): the two patches, the base commit, the file list and the
  source hashes. `neon-latest.patch` is the exact 2026-12-06 tree; it is also the
  commit `11c979b21` on `antigravity/3743-redesign`.
- [`raw/primary/`](raw/primary/): the 9700X `perf stat` text, the commands, routes,
  object hashes, lock log and host snapshots. [`raw/build/`](raw/build/) has the two
  build logs.
- [`latest/`](latest/): the rescue's build, `test-tape` and call-graph logs, the four-
  corpus A/B, the correctness fixtures and the SQLite object note.
- [`9700x-summary.tsv`](9700x-summary.tsv): the medians and deltas above.
- [`outcomes.tsv`](outcomes.tsv): the reviewed patch's 9700X correctness outcomes;
  [`latest/correctness/latest-outcomes.tsv`](latest/correctness/latest-outcomes.tsv)
  is the latest state's.

The 9700X data was collected by OpenCode session
`ses_db936b239ffeGQglVnVNsB8nOE` (OpenAI / gpt-6.2-astra-pro) on 2026-12-05. The
rescue, the latest build and its local measurements were done by session
`ses_db4eac71fffec5s3H3hJ7EeC3E` (opencode-go / deepseek-v4.1-flash) on 2026-12-06.
The prototype and the original measurements are the Gemini Neon session's work;
this record does not certify it for merging.
