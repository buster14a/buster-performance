# Tier 1: a dispatch's fetch after a loaded or jumped pc (buster#2553)

[buster#3785](https://github.com/buster14a/buster/pull/3785) makes three rules. Its first commit, `e73234a7`, holds
all the code. Its base is main `df6b139e`.

- **The operand sink's origin walk** (`tier1_sink_ir_origin`). An address with an index goes on through its base.
  It takes that base's origin where the origin is a dispatch's join, a phi of at least three values.
- **The operand sink's family** (`tier1_sink_ir_family`). A value that comes from a load that no phi takes is of a
  dispatch's join's family.
- **The allocation's ties** (`tier1_cfg_ties`). Where a tied result's hint names a phi with a register before the
  result, the hint goes back to the tied operand. This applies where the operand dies at the result, is defined
  before it, and has no hint of its own.

This record holds:

- `callgrind/`: the counts by origin tag;
- the experiments behind each rule's conditions;
- `repro/`: the two reproductions;
- `scripts/9700x/` and `9700x/`: the 9700X's runtime and compile time.

## 1. What was left in `luaV_execute`

Method: `scripts/cloud/measure.sh`.

- #1189's `gap.c` and the measurement-tags patch:
  [tier1-folded-next-value-2553-2026-11-29](../tier1-folded-next-value-2553-2026-11-29/scripts/kinds-main-c1a22346.patch),
  which applies to `df6b139e` unchanged, built with `BUSTER_BUILD_DEFINES=-DBUSTER_TIER1_MEASURE_KINDS=1`.
- #2553's inputs: SQLite 3.53.2's amalgamation with `speedtest1.c` as one unit, and Lua 5.4.8 with its hash seed
  fixed.
- The flags: `--tier1 -fno-asynchronous-unwind-tables`.
- Each program run under `valgrind --tool=callgrind --dump-instr=yes`.
- `scripts/cloud/fn.py` sums the edge tags by function, `fndiff.py` diffs two runs by function and tag, and
  `fdiff.py` diffs one function's code with its counts. The tags are #1189's: e, h and x are edge moves (a phi's, a
  live value's, through the scratch register), T and t edge stores, U and u edge reloads, S and L spills, C and R
  call saves.

On main (`callgrind/main`), Lua's tagged edge traffic is 94.46 M of 4,010.21 M instructions. `luaV_execute` runs
53.44 M of it:

| tag | count |
| --- | ---: |
| e (phi moves) | 20.09 M |
| x (moves through r11) | 19.77 M |
| u (edge reloads) | 11.79 M |

Four sites run 39.8 M of the e and x moves (`callgrind/main/*.tsv.gz`'s `#ins` lines with `m-main/lua.dis`):

| site | runs | moves |
| --- | ---: | ---: |
| `startfunc`'s first fetch: `i`, `base` and `pc` rotated through r11 | 6.37 M | 4 each |
| `OP_JMP`'s fetch: `pc` and `i` swapped through r11 | 3.51 M | 3 each |
| `OP_CALL`'s path into `startfunc`: `mov %rbx,%rbp` (the new `ci`) | 2.41 M | 1 |
| the entry: `mov %rsi,%rbp` (the parameter `ci`) | 1.36 M | 1 |

At both fetches, `pc + 4` is defined before the load of `i`:

```
mov    0x20(%rbp),%r14      ; startfunc: pc = ci->u.l.savedpc
lea    0x10(%rax),%r15      ; base = ci->func + 1
mov    %r12,0x30(%rsp)      ; cl, which the loop keeps in its slot
lea    0x4(%r14),%r12       ; pc + 4 while pc is live
mov    (%r14),%r14d         ; i = *pc
...
mov    %r14,%r11            ; i, base and pc into the dispatch's r12, r14 and r15
mov    %r15,%r14
mov    %r12,%r15
mov    %r11,%r12
jmp    *%rax
```

#2592's operand sink moves such an increment past the load where `pc` is of the phi's family. Neither fetch's `pc`
was:

- **`startfunc`'s:** it is loaded from the call's frame.
- **`OP_JMP`'s:** it is `pc + 4 * sJ`, an address with an index, where the origin walk stopped.

## 2. The rules' conditions, from what the looser forms did

Each stage is a tagged build of the stage's source. `scripts/cloud/experiment-switches.patch` is the last stage's
experiment tree: the tags patch, the rules, and environment switches that turn each rule or condition off.

- `XNOBASE`: no origin walk through an indexed base.
- `XALLBASE`: the walk through any base.
- `XNOPHI`: no load rule.
- `XNOJOINS`: the load rule for any phi.
- `XNOPASSED`: the load rule without its test of the phis taking the load.
- `XNOTIE`: no ties' rule.
- `XNOBEFORE`: the ties' rule without the definition's order.
- `XNOAPART`: a liveness test the final rule doesn't have.

Each directory under `callgrind/` holds one run. All counts are against `callgrind/main`.

| run | what it was | speedtest1 | Lua |
| --- | --- | ---: | ---: |
| `head1` | the first form: the walk through any indexed base, the family for any value no phi takes, the ties' rule without conditions | +177 K | −36.03 M |
| `v-base`, `v-nophi`, `v-notie` | head1's rules one at a time off (speedtest1 alone) | see below | |
| `head3` | the walk only for a dispatch's join, the family only for a load and a dispatch's join | +1.1 K | −36.03 M |
| `w-notie`, `w-nophi`, `w-nobase` | a later stage's rules one at a time off (speedtest1 alone) | see below | |
| `head5` | the ties' rule with the definition's order (and a liveness test) | −150 | −36.03 M |
| `w-noapart` | head5 without the liveness test: the committed rules | −136 | −36.03 M |
| `final` | the committed source, `e73234a7` | −121 | −36.03 M |

What each looser form did on speedtest1:

- **The walk through any indexed base** (`v-base`, head1's walk alone). Loops' pointers advanced by a variable amount
  sank: `zHdr` in `OP_MakeRecord` and `bufpt` in `sqlite3_str_vappendf`.
  - `sqlite3VdbeExec`: −178 K edge moves, +35 K spill stores, +35 K reloads.
  - `sqlite3_str_vappendf`: +175 K instructions, +28 K spill stores.
- **The family for any value no phi takes** (`v-notie`, head1's walk and family, against `v-base`, its walk alone).
  `sqlite3GenerateColumnNames` doubled a count in place: +84 K instructions, +54 K moves through r11, +47 K edge
  stores. Its loop's phi has two values and is laid out after the count.
- **The ties' rule without the definition's order** (head3, `w-*`). `sqlite3CreateIndex` ran +1,230 edge moves.
  Its list walk's header, laid out after its latch, loads the next entry, and the rule hinted the load to a register
  another value of the list's phis still held. `repro/sqlite3CreateIndex-walk.c` reproduces it, with its allocation
  dump in `repro/sqlite3CreateIndex-walk-dump-without-guard.txt`. A test of the phi's liveness at the operand's
  definition didn't catch it: the register's holder is another value of the same phi web. With the definition's order
  required, that test changes only `sqlite3GetToken` by 14 instructions (`w-noapart` against `head5`), so it was
  dropped.

The IR's order where the sink runs isn't the layout: `startfunc`'s fetch is instruction 133 of `luaV_execute`'s
17,239, and the dispatch's join's `pc` phi is 17,233. So no condition here asks which comes first.

## 3. The committed head (`callgrind/final` against `callgrind/main`)

Every Lua output matches clang's, and speedtest1's verification hash is `1248168 a7fa3957...`.

| | main | head | change |
| --- | ---: | ---: | ---: |
| `calls.lua` | 495.12 M | 479.87 M | −15.25 M |
| `tables.lua` | 853.75 M | 849.52 M | −4.23 M |
| `strings.lua` | 719.16 M | 719.13 M | −0.03 M |
| `arithmetic.lua` | 891.45 M | 880.94 M | −10.51 M |
| `closures.lua` | 1,052.11 M | 1,046.11 M | −6.00 M |
| Lua's five scripts | 4,010.21 M | 3,974.18 M | −36.03 M (−0.90%) |
| Lua's tagged edge traffic | 94.46 M | 58.43 M | −36.03 M |
| speedtest1 | 2,226,321,513 | 2,226,321,392 | −121 |

- **Lua:** only `lvm.o` changes, and of its functions only `luaV_execute`'s count: x −19.77 M and e −16.26 M. Its
  remaining e moves are 3.83 M: `OP_CALL`'s 2.41 M and the entry's 1.36 M.
- **speedtest1:** 22 functions' code changes, and one runs fewer instructions: `sqlite3LocateTable`, −135. Its binary
  search's sum is defined in the register its shift reads: `add %ecx,%edx` for `add %edx,%ecx; mov %ecx,%edx`.
  `sqlite3_str_vappendf` formats the timings speedtest1 prints, so it runs 17 instructions apart between two runs of
  the same code (`final` against `w-noapart`; its code is identical in both).
- **Spills and edge traffic:** no function runs more of them.

## 4. The 9700X

Method: `scripts/9700x/`, #2553's (#3761's round-2 scripts), with fewer, longer holds of the lock.

- The objects were built in the cloud container by the base and head compilers (Tier 1's output is the same on any
  host; its default target is baseline x86-64). `objects-*.sha256` checks them, and only `lvm.o` and `speedtest1.o`
  differ.
- `link.sh` links Lua's 33 objects in 33 orders and speedtest1 after 8 paddings, then checks every executable in one
  hold: each Lua script's output against clang's, and speedtest1's verification hash. All 82 are `ok`
  (`9700x/checks.txt`).
- `time.sh` and `round.sh` (#3761's) take one hold per round: a warm-up, then 5 rounds of Lua and 7 of speedtest1.
  Each run is `perf stat` on CPU 2.
- 1,762 runs, none failed (`9700x/runs/runs.txt`). `analyze.c` takes 100 ln(head / base) of each layout's medians,
  with the layouts as samples (`9700x/analysis.txt`).

| | user cycles, mean (95% t interval) | head slower at | instructions |
| --- | ---: | ---: | ---: |
| Lua's five scripts (33 orders) | +0.07 (−0.32 to +0.45) | 16 of 33 | −0.80% at 33 of 33 |
| `arithmetic.lua` | −0.38 (−0.65 to −0.11) | 11 of 33 | |
| `calls.lua` | +0.04 (−0.85 to +0.93) | 11 of 33 | |
| `tables.lua` | −0.05 (−0.54 to +0.43) | 17 of 33 | |
| `strings.lua` | +0.00 (−0.89 to +0.89) | 19 of 33 | |
| `closures.lua` | +0.46 (−0.50 to +1.42) | 16 of 33 | |
| speedtest1 (8 paddings) | −0.34 (−0.98 to +0.30) | 2 of 8 | −0.00% |

Lua retires 0.80% fewer instructions at every order, but its cycles don't move, except `arithmetic.lua`'s −0.38%.
Zen 5 eliminates register-to-register moves at rename, as #2592's, #3761's and #3764's records found. The four moves
before `startfunc`'s indirect jump and the three before `OP_JMP`'s are off the dispatch's critical path (the load of
`i`, its opcode and the table's load). Lua's per-order cycles spread by an sd of 1.09, against 0.64% run to run within a
cell: the link order moves `luaV_execute`'s handlers, and orders 4 and 7 (+3.0, +3.4) and 12 (−2.3) are such outliers.

**Compile time** (`compile.sh`): `--tier1 --lanes 1 -c` by head's `measure-compile`, base as its reference, on CPU 2,
both inputs in one hold. The compilers are `BUSTER_HOST_ARCH=vector` Release builds made in the cloud container
(`9700x/compilers.sha256`). A `znver5` build bakes its tables by running itself, which that container can't.

| input | base | head | change |
| --- | ---: | ---: | ---: |
| `sqlite3.c` instructions (21 runs) | 6,725.9 M | 6,729.7 M | +3.8 M (+0.056%) |
| `sqlite3.c` user cycles | 3,012.2 M | 3,023.8 M | +0.39% |
| `lvm.c` instructions (41 runs) | 292.1 M | 292.7 M | +0.54 M (+0.19%) |
| `lvm.c` user cycles | 115.0 M | 115.3 M | +0.26% |

The instructions are the change's cost: the sink's bits of the values phis take, its longer origin walks, and the
ties' rule's searches. Two builds' cycles differ by up to about 0.4% from their layouts alone, which these cycle deltas
don't exceed.

`--tier1-report`'s static counts (`9700x/obj-*/*.report`):

| | records | edge moves | spill loads | sunk |
| --- | ---: | ---: | ---: | ---: |
| `lvm.o`, base / head | 8,738 / 8,731 | 418 / 411 | 255 / 255 | 78 / 80 |
| `speedtest1.o`, base / head | 356,470 / 356,467 | 20,941 / 20,946 | 10,841 / 10,844 | 73 / 73 |

speedtest1's three static spill loads and five edge moves more never run (section 3).

## 5. Tests

See the pull request. Each rule or condition left out fails its fixture:

| left out | fails |
| --- | --- |
| the origin walk | sink `jump`, `patterns_frame` |
| the walk's dispatch condition | sink `stride` |
| the load rule | sink `frame`, `patterns_frame` |
| the load rule's three-join test | sink `later` |
| the load rule's test of the phis taking the load | sink `passed` |
| the ties' rule | `test-tier1-cfg`'s tie sources |
| the ties' definition's order | `patterns_relink` |

`repro/patterns-subjects.c` holds the two pattern subjects as first written. Built by main, `patterns_frame` has two
increments right before a load through the pointer they increment.

Agent session: [private session](https://claude.ai/code/session_01NNmNQt6imSsUYEJsSsnh9S)
Model: Anthropic / claude-opus-5-5
