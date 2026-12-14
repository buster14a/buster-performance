# -S: the tape writer's branch targets by one sort and merge a section (#4429), 2026-12-07

[buster#4429](https://github.com/buster14a/buster/issues/4429): `c_tape_assembly.c`'s `-S` writer (the tape path's
`-S`, which prints the object the path made back as assembly) looked each branch's target up among the section's records
by a binary search per branch, and per switch-table entry (`tape_assembly_record_at`), and each target's symbol by
another (`tape_assembly_symbol_at`), from the printer. #4277's profile
(`../tape-s-forms-4277-2026-12-07/results/annotate-baked-tape_assembly_print.txt`) had the first at 28% of
`tape_assembly_print`'s samples, about 4.3% of `sqlite3.c`'s tape `-S` cycles.

The change finds every target of a code section at once in the decode:

- a 64-bit key per resolved branch that the writer spells (a new `BUSTER_TAPE_ASSEMBLY_RELATIVE` state bit, which the
  relocation loop clears for a branch whose displacement is relocated; the branches come from a mask over 64 records'
  states at a time) and per switch-table entry (eight at a time, bounds-checked and compressed), the place it reaches
  above its source (the branch's record, or the record count plus the entry's index among the tables' entries);
- an LSD radix sort of the keys over the place bytes that vary, eight bits a pass, the counts' prefix sum in registers,
  the counting and the scatter a key at a time for the reason `c_bindings_sort` gives (#2924: `vpconflictd`);
- a merge of the sorted keys with the records' offsets, copied flat during the decode with 16 `UINT32_MAX` past the
  last: four cursors over four parts of the keys, interleaved, each starting at a binary search for its part's first
  place and stepping 16 offsets at a time with one unsigned compare and a count of trailing ones;
- `BUSTER_TAPE_ASSEMBLY_TARGETED` set on each record a branch reaches, and each branch's and entry's record stored for
  the printer, which reads it; a table's entries mark theirs once the table is known to be labels. The first symbol at
  a record's start is found once, in the decode's symbol loop.

The flat offsets live under the decode's scratch mark beside the check's records and bytes, and the keys only during
the merge, so the scratch peaks no higher: the lean `--tape` arenas (#3743) leave no more units than before.

Trees:

- **base:** `4f365a0c` (main when the work began).
- **head:** `7c40ca60`, the branch's first commit: `patches/head.patch` (`git diff 4f365a0c 7c40ca60 -- src`), SHA-256
  `81465510e961554084ba48376c80626fecaeb58585f87e2f6e431de026335674`.
- **stack-base:** `4d15708f`, base merged with #4411's head `d9f6728d` (#4277's baked table of what each form prints,
  the tree #4277's profile came from), which was open when this began and merged into main during it:
  `patches/stacked-base.patch` (`git diff 4f365a0c 4d15708f -- src`),
  `06c9fa7719444a7ef472488a21ed5a56c1ea41471d0a6a5faf79b467ea66ffee`.
- **stack-head:** `c4bb3f64`, stack-base merged with the head, the two changes' conflicts in `c_tape_assembly.c`
  resolved (#4411's form facts and literals, the head's state bit, offsets and per-entry targets):
  `patches/stacked-head.patch` (`git diff 4d15708f c4bb3f64 -- src`),
  `e5a179579f2652ed81c83bc31241aef4c7d1fa663fb75bceef8d777bcad9784e`. The pull request's merge of main (`6cf2b93f`, with
  #4411) into the branch takes this file as its `c_tape_assembly.c`.

## G1: identical

`scripts/g1.sh` (cloud session, Release builds of base and head, `scripts/lists.tar.xz`'s `g1-lists`), as #4277's: each
list run by the base and then the head, the tape path's way and `--no-tape`'s, each way in one directory both compilers
use in turn, then every text and exit status compared (`results/g1.txt`):

| list | compiles | tape path | `--no-tape` |
|---|---|---|---|
| `tests/` (every `.c`, no options: 2,665 texts, the other 2,690 exit non-zero at both) | 5,355 | identical | identical |
| `tests/` with `--tape` (lean arenas) | 5,355 | identical | identical |
| c-testsuite `single-exec` | 220 | identical | identical |
| c-testsuite `-g --tape` | 220 | identical | identical |
| musl's units | 1,355 | identical | identical |
| musl's units with `--tape` | 1,355 | identical | identical |
| `sqlite3.c` | 1 | identical | identical |
| Lua 5.4.8's units | 33 | identical | identical |
| Lua's units with `--tape` | 33 | identical | identical |

A unit the head left to the full pipeline under the lean arenas would print the full pipeline's text there, unlike the
base's tape text; none differs.

CI's tape check (`scripts/tapecheck.sh`, `tools/ci/correctness.tests`'s commands, at the head;
`results/tape-check.txt`): clang assembles every tape `-S` text into its `-c` object on `tests/` (602, one left to the
full pipeline as before: two symbols of one name), c-testsuite (198), c-testsuite `-g --tape` (198), musl (1,141) and
`sqlite3.c` (1), 0 failures. `test-assembly-output --cross-check` passes at the base and the head
(`results/test-assembly-output-{base,head}.txt`: 452 checks, 4,474 forms, 8,948 records against GNU as) and its
c-testsuite run at the head (440 of 440: `results/test-assembly-output-c-testsuite-head.txt`). The `vector` host target
builds (CI's `BUSTER_HOST_ARCH=vector`), and its `sqlite3.c` tape `-S` text is the native head's
(`results/plants.txt`).

**The pull request's tree.** #4411 merged into main during this work, and the branch then took main (`6cf2b93f`) in a
merge, `0f933d30`, whose `c_tape_assembly.c` is the stack-head's. G1 again, main `6cf2b93f` against `0f933d30`, the
same nine lists both ways (`results/g1-merged.txt`): identical, the same 2,665 texts and 2,690 failures of `tests/`.
CI's tape check on it (`results/tape-check-merged.txt`): 602, 198, 198, 1,141 and 1, 0 failures.
`test-assembly-output --cross-check` (`results/test-assembly-output-merged.txt`: 321 checks, as #4411's tree) and its
c-testsuite run (440 of 440, `results/test-assembly-output-c-testsuite-merged.txt`) pass, so do `test-baked-tables`
and `./build.sh check-call-graph` (`results/call-graph-merged.txt`: 0 cycles).

**The gates catch a fault in the new code** (`results/plants.txt`), each planted in the head and built alone:

- plant 1, the relocation loop leaving `RELATIVE` on a branch whose displacement is relocated (each `call` to a named
  function, resolved by the linker, then also keyed, at its displacement's zero): 1,956 lines of `sqlite3.c`'s text
  differ, spare `.Lbuster.` labels at the record after each such call. CI's tape check passes it
  (`results/tape-check-plant1.txt`): an unreferenced local label changes no section, relocation or named symbol of the
  object. Only the byte comparison of G1 sees it.
- plant 2, a switch table's entries printed with the next entry's record: 72 lines differ, and CI's tape check fails on
  all five corpora (`results/tape-check-plant2.txt`: 10 of `tests/`' units, 2 and 2 of c-testsuite's, 11 of musl's,
  `sqlite3.c`).

## G2: on the 9700X

The four trees each built with `./build.sh --config Release` under the lock (`scripts/build.sh`;
`results/build-*.log`, about 101 s each; the executables' SHA-256 in `results/compilers.sha256` and
`results/compilers-stack.sha256`). `scripts/g2.sh` (base against head) and `scripts/g2s.sh` (stack-base against
stack-head) run #4277's `abrun2` once under the lock per corpus, pinned to CPU 2, with
`EXCLUSIVE_OWNER=claude-4429-ym2wzx`: each round runs the list with both compilers in turn, the first alternating by
round, after a warm-up round that isn't counted; each side writes its own texts on tmpfs, which are compared after the
last round (`results/g2-identity.txt`, `results/g2s-identity.txt`: identical, the same sizes in `g2*-sizes.txt`). The
lists (`lists.tar.xz`'s `lists`) are #4277's tape-path lists with their paths moved here. Each run waited for another
session's run to release the lock and then held it alone (`results/*.err`). Medians, base / head, and the median of
the rounds' head/base ratios (min-max in brackets):

| run | rounds | base | head | head/base | rounds head faster |
|---|---|---|---|---|---|
| `sqlite3.c`, on main | 21 | 59.05 ms | 57.56 ms | 0.9750 (**-2.5%**; 0.962-1.544) | 19 of 21 |
| `sqlite3.c`, with #4411 | 21 | 35.44 ms | 33.53 ms | 0.9452 (**-5.5%**; 0.942-23.7) | 19 of 21 |
| Lua (33 units), on main | 21 | 54.32 ms | 53.91 ms | 0.9949 (-0.5%; 0.984-1.007) | 17 of 21 |
| Lua (33), with #4411 | 21 | 42.63 ms | 42.14 ms | 0.9878 (-1.2%; 0.962-1.006) | 17 of 21 |
| musl (1,355 units), on main | 9 | 1,140.4 ms | 1,140.1 ms | 1.0019 (0.990-1.011) | 4 of 9 |
| musl (1,355), with #4411 | 9 | 990.6 ms | 987.3 ms | 0.9994 (0.991-1.004) | 5 of 9 |

The two `sqlite3.c` rounds the head lost in each run are its outliers: round 1, the head's first run after the warm-up
(92.3 ms on main, 71.4 ms with #4411), and one run of 63.8 ms on main and one of 836 ms with #4411. The same tree runs
33.4-34.1 ms in every other round, and #4277's runs show the same (`../tape-s-forms-4277-2026-12-07/results/`: round 1's
first run slow on whichever side goes first, and a 372 ms round of a head in `g2c-sqlite-tape.txt`); they are the host's,
not the change's (`kcompactd0` sat on CPU 2 in the hold's busiest processes, `results/g2s-sqlite-tape.before`; #2042's pilots
traced such tails on short compiles here to direct compaction, `../integration-canary-2042-2026-12-07/pilots/`), and
the medians stand apart from them. These runs keep the default `BUSTER_EXIT_HELPER`, as #4277's did. musl's units are small (few branches a section, where a
binary search is a few steps) and don't move either way.

`perf stat` of 15 tape `-S` compiles of `sqlite3.c` (`scripts/profile.sh`, `scripts/profile-stack.sh`;
`results/stat-*.txt`):

| tree | instructions | cycles | task-clock |
|---|---|---|---|
| base | 956.6 M | 307.8 M | 58.41 ms |
| head | 946.2 M (-1.1%) | 300.7 M (**-2.3%**) | 57.16 ms (-2.1%) |
| stack-base | 542.1 M | 176.3 M | 34.70 ms |
| stack-head | 533.5 M (-1.6%) | 166.1 M (**-5.8%**) | 32.90 ms (-5.2%) |

The cycles fall twice as far as the instructions: the searches' loads each waited on the one before, and their
branches mispredicted. The stack-head's instructions vary between runs by 0.06% where the others don't; one compile at
a time (`scripts/counts-stack.sh`, `results/counts-stack.txt`, 15 of each side in turn) shows that both sides do now and
then (the stack-base three times, by up to 4.15 M; the stack-head once, by 0.28 M), and that the stack-head otherwise
runs 533,229,46x-51x instructions to the stack-base's 542,075,5xx: 8.85 M fewer, -1.63%.

## Where the time went

`perf record -F 20000` of 20 tape `-S` compiles of `sqlite3.c` under the lock on CPU 2, by symbol
(`results/profile-{base,head,stack-base,stack-head}.txt`), `perf annotate`'s per-line summary of the printer
(`results/annotate-*.txt`), and every line's share of all the cycles for the stacked trees (`results/srcline-*.txt`):

- **On main**, `tape_assembly_print` (the printer, `tape_assembly_code` inlined) falls from 8.64% to 5.53% of the
  cycles. At the base its searches are a third of its samples: the records' (`c_tape_assembly.c:496-508`) 27.2%, the
  symbols' (`:853-856`) 5.8%, about 2.9% of the cycles; the head runs 2.3% fewer. The head's new lines are each under
  the summary's cut (about 0.5% of the printer's samples).
- **With #4411**, the stack-base's search over the records (`c_tape_assembly.c:493-509`, `tape_assembly_record_at`) is
  **4.65%** of the cycles and the one over the symbols (`:850-868`, `tape_assembly_symbol_at`) 0.58%: 5.23%. The
  stack-head's compiler keeps `tape_assembly_code` out of `tape_assembly_print`, so `scripts/profile-stack-code.sh`
  profiles it again by that symbol (`results/profile-code-stack-head.txt`,
  `results/srcline-stack-head-tape_assembly_code.txt`): the code section's printing is 10.1% of the cycles, the base's
  15.1%, and the new work in it **0.89%**: the sort 0.37% (most of it the scatter, `:609`), the merge's steps
  (`tape_assembly_reach`) 0.30%, the keys 0.17%, the cursors' setup 0.05%.

What stays scalar, and why: the sort's counting and scatter are a key at a time, as every radix sort here is (#2924:
`vpconflictd`'s cost on Zen 5 is more than the scalar loop's); they are 0.37% of the compile. Each merge step is one
16-wide compare, and the four cursors' chains overlap. A key's record is a load of `offsets` the merge has just
compared, and its writes are scattered stores, one per key, which `vpscatterdd` would not make cheaper on Zen 5.

## G3: no move

`results/compile-count.txt`: `tools/ci/compile-count.sh check` of base against head in the cloud session: 22,162,625 at
both, **+0.000%**. A plain `-c` prints no text.

## Files

- `patches/`: the trees' patches, named above.
- `scripts/`: `g1.sh`, `tapecheck.sh`, `abrun2.c` (#4277's A/B runner), `build.sh` (a tree's 9700X build), `g2.sh`,
  `g2s.sh`, `profile.sh`, `profile-stack.sh`, `profile-stack-code.sh`, `counts-stack.sh`, and `lists.tar.xz` (the G2
  lists and G1's `g1-lists`).
- `results/`: the outputs named above; `*.err` are the runs' standard error (the lock's waits), `*.before` and `*.after`
  the busiest processes and the load inside each hold, and `*.log` the runs' exit statuses.
