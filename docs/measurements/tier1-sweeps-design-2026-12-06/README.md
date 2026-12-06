# What a redesign of Tier 1's spine would read and replace: censuses for the design issues (2026-12-06)

Counts taken while writing the design issues for Tier 1 as three sweeps over the typed stream (the issues link
here). **Nothing in this record is a timing.** Every figure is a count of the compiler's input or of the
instructions it executes, taken on the owner's desktop, not on the 9700X; the design issues cite the 9700X's
records for every millisecond and cycle.

- buster `16319d6023668d233a8157d59a89675bdfbcddb4` (main, 2026-12-06), `./build.sh --config Release`, the
  default host (`-march=native`); the executable's SHA-256 is `404cf2ba951c099125d072bf9fb2bc4cc75e08e566d7a8fd81a4fa7a0c2b0c80`.
- Host: `minipc`, AMD Ryzen 9 7940HS (Zen 4), Linux 7.3.7, clang 23.1.5. Each run pinned with `taskset -c 2`, one
  lane. Other sessions were using the machine.
- Inputs: the frozen `sqlite3.c` (9,507,037 bytes, SHA-256
  `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d`), compiled with no options but those shown;
  and Lua 5.4.8's 34 `src/*.c` with `-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX`.

## 1. Typed streams, as the lowering writes them

```sh
build/compiler test-tape-stream -w --lowered sqlite3.c > sqlite.streams.txt        # 453,206 lines, 17.6 MB, not kept
for f in lua-5.4.8/src/*.c; do build/compiler test-tape-stream -w --lowered -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $f > lua/$(basename $f).txt; done
python3 census.py sqlite.streams.txt > census-sqlite.txt;  python3 census.py lua/*.c.txt > census-lua.txt
python3 shapes.py sqlite.streams.txt > shapes-sqlite.txt;  python3 shapes.py lua/*.c.txt > shapes-lua.txt
python3 irregular.py sqlite.streams.txt; for f in lua/*.c.txt; do python3 irregular.py $f; done   # irregular.txt
build/compiler benchmark-ir-source sqlite3.c | head -6                                           # ir-source-sqlite.txt
```

The scripts read `--lowered`'s text: every entry's kind, class and value, the locals and the calls. They are
throwaway tools; what each line counts is in the script that prints it.

| | `sqlite3.c` | Lua, 34 files |
| --- | ---: | ---: |
| functions | 2,602 | 1,104 |
| typed entries | 371,515 | 88,183 |
| `CONST` and `LOCAL`, of the entries | 22.5% and 18.8% | 20.8% and 21.2% |
| `PTR_ADD`, `LOAD`, `CALL`, of the entries | 8.7%, 6.7%, 3.6% | 7.5%, 5.9%, 5.2% |
| functions below 64 entries, and their entries | 55.2%, 10.4% | 64.3%, 24.2% |
| the largest function | 18,143 entries (`sqlite3VdbeExec`) | 12,260 (`luaV_execute`) |
| blocks, and entries a block | 35,921, 10.3 | 8,600, 10.3 |
| blocks with two predecessors or more | 27.3% | 25.2% |
| loop headers; functions with a loop | 1,551; 30.4% | 311; 22.2% |
| loops entered other than at their header from outside their layout interval | 8, in 4 functions | 2, in 1 function |
| block starts with an empty stack | 34,542 of 35,921 | 7,937 of 8,600 |
| locals; a function's median, 99th percentile, most | 17,070; 4, 45, 437 | 6,156; 4, 21, 636 |
| locals whose address is taken; that are objects | 6.1%; 2.4% | 5.2%; 2.4% |
| promotable locals with one definition | 77.0% of 16,026 | 88.3% of 5,837 |
| a promotable local stored inside a loop's layout interval, per loop | 6,552 | 2,653 |
| conditional branches that test a comparison's truth value against zero | 66.5% of 16,475 | 59.4% of 3,068 |
| ... a plain value against zero | 31.4% | 32.1% |
| calls; entries a call | 13,465; 27.6 | 4,611; 19.1 |
| calls of a function the input defines; indirect | 94.0%; 2.0% | 88.0%; 0.4% |
| a `PTR_ADD` whose second operand is a constant | 87.9% of 32,341 | 82.8% of 6,580 |
| a `PTR_ADD`'s result read as a load's or a store's address | 79.8% | 74.9% |
| loads and stores through a pointer held in a local | 81.9% of 33,412 | 80.7% of 7,173 |
| ... through a frame object's address | 6.7% | 3.6% |
| functions of scalar kinds and classes alone, without labels | 98.0%, with 81.6% of the entries | 95.8%, with 73.5% |

- The functions with a loop entered away from its header are `sqlite3VdbeExec`, `sqlite3AtoF`, `instrFunc`,
  `sqlite3BeginTrigger` and `luaV_execute` ([irregular.txt](irregular.txt)): five of 3,706, among them both
  programs' interpreter loops.
- `benchmark-ir-source` on the same `sqlite3.c`: 706,216 source tokens, 371,515 typed entries, 559,501 lowered IR
  instructions (1.506 an entry), 448,120 after promotion, 6,673 phis.
- Direct calls of functions the unit defines, by the callee's stream size, one level and with no policy
  ([shapes-sqlite.txt](shapes-sqlite.txt)): a callee of at most 64 entries has 64.8% of `sqlite3.c`'s sites and
  replaying each once would read 202,946 entries (54.6% of the unit's); at most 256 entries, 92.6% and 638,991
  (172%). Today's inliner expands 7,108 of them (below).

## 2. What `--tier1` executes

```sh
perf stat -x, -e instructions:u,cycles:u taskset -c 2 build/compiler MODE --lanes 1 -c sqlite3.c -o x.o     # counts.txt
build/compiler --tier1 --tier1-report --lanes 1 -c sqlite3.c                                               # tier1-report-inline.txt
build/compiler --tier1 --tier1-passes=-inline --tier1-report --lanes 1 -c sqlite3.c                        # tier1-report-noinline.txt
perf record -q -e instructions:u -c 100003 ... ; perf report --stdio --sort symbol                         # sym.*.txt
python3 groups.py inline 6762.7; python3 groups.py noinline 3892.3                                         # groups.txt
```

User instructions of one compile of `sqlite3.c`, three runs each ([counts.txt](counts.txt); the runs agree to
five digits):

| compile | instructions | records Tier 1 wrote |
| --- | ---: | ---: |
| the default (the tape path) | 174.1 M | |
| `--no-tape` (the full pipeline, Tier 0) | 1,231.4 M | |
| `--tier1 --tier1-passes=-inline` | 3,892.2 M | 211,429 |
| `--tier1` | 6,762.7 M | 331,883 (7,108 calls expanded, 1,249 functions left without code) |

The same compiles' instructions by the function they were sampled in, grouped by the symbol's prefix
([groups.txt](groups.txt); every symbol is in [sym.inline.txt](sym.inline.txt) and
[sym.noinline.txt](sym.noinline.txt)):

| group | `--tier1` | without the inlining |
| --- | ---: | ---: |
| `tier1_*`: selection, liveness, allocation, emission, frames | 3,158 M | 1,529 M |
| `ir_*`, `ssa_*`, `dominators_*`, `dataflow_*`: lowering to the IR, promotion, the passes, verification | 1,971 M | 846 M |
| `check_tier1_*`: the unit stage and the driver | 76 M | 28 M |
| `x86_*`, branch sizing, unwind, the object: the tail both tiers share, with its checks | 152 M | 105 M |
| libc's `memset`, `memcpy`, `memcmp` | 68 M | 54 M |
| the front end, the checker, the lowering to the typed stream, the rest | 1,311 M | 1,335 M |

So the pipeline's two halves cost, for each of the unit's 371,515 typed entries, 8,500 and 5,300 instructions
with the inlining and 4,100 and 2,300 without; and for each record written, 9,500 and 5,900, or 7,200 and 4,000.
Within `tier1_*` with the inlining, the allocation (`tier1_cfg*`, `tier1_allocat*`, the moves) is 19.0% of the
whole compile's instructions, the emission (`tier1_emit*`) 14.7% and the selection (`tier1_select*`,
`tier1_burs*`) 12.5%.

## What this record does not have

- No time and no cycle count that a design may cite: the cycles in [counts.txt](counts.txt) are a Zen 4 desktop's
  beside other work. The 9700X's figures for the same compiles are in
  [tape-stream-handover-4191-2026-12-05](../tape-stream-handover-4191-2026-12-05) (561.9 ms and 3,051 M user
  cycles for `--tier1` on one lane) and [tape-parity-design-2026-11-30](../tape-parity-design-2026-11-30).
- No musl, no compiler-itself census: two corpora.
- The scripts model the typed stream's stack from its documented kinds; six of `sqlite3.c`'s functions have a kind
  whose depth the first script does not follow (`X86`, `FENCE`), counted in its output.
