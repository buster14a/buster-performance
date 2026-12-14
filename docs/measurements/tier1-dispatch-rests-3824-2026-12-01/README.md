# Tier 1: a crowded dispatch loop's rarely used values rest in their slots (#3824), 2026-12-01

The second change for [buster14a/buster#3824](https://github.com/buster14a/buster/issues/3824), after
`tier1_cfg_definition_stores` ([first record](../tier1-definition-stores-3824-2026-11-30/README.md), PR #3847). Base is
main `d1993a4b`; the head is branch `claude/modest-clarke-l1iihp`. The measurement builds are `6b4138cd` with the tag
patch (`patches/kinds-6b4138cd.patch`, #1189's tags as in the first record): `d1993a4b` changes none of Tier 1's files.

## 1. What was left, and the change

On main, `sqlite3VdbeExec`'s opcode loop carries twelve general values without a recipe out of its dispatch, which
their allowed sets let take seven registers (the six callee-saved ones and `p`'s rdi). At the handlers' entries
(`dump/entries.txt`, from `dump/sqlite3VdbeExec-head.dump.gz` and the first record's head dump):

| value | uses | main: dispatch end, latch, handlers' entries | head |
| --- | --- | --- | --- |
| `nVmStep` (v7998) | 2 | r15, slot, slot at 155 | r13, r13, r13 at 105 (slot 41) |
| `encoding` (v20) | 36 | slot, slot, r15 at 123 (slot 26) | slot, slot, slot at 132 (r15 17) |
| `aOp` (v7989) | 21 | slot, -, r13 at 79 (slot 76) | slot, -, slot at 153 |
| v7997 | 3 | slot, -, r12 at 57 (slot 96) | slot, -, slot at 153 |
| `pOp`, `aMem`, v18, `p` | 520, 219, 348, 299 | rbx, rbp, r14, rdi | the same |

The handlers' entries gave `encoding` its first register (the allocator's "settled" rule) and loaded it on every
dispatch edge; the step counter, read only by the loop's own blocks, went to its slot: a store on every dispatch edge
and a reload at the latch. Three rules, `tier1_cfg_dispatches`:

1. **Rest.** Where a dispatch carries more such values than the registers its problem lets them take together, a value
   defined before the loop, or a phi, with fewer uses than half the dispatch's successors (its definition's among them),
   rests in its slot at the successors' entries (`Tier1AllocationInput.resting`), loaded where a handler reads it. The
   preparation marks the candidates for every dispatch; each assignment decides from its own problem's allowed sets
   (`tier1_cfg_resting`, the verdict's too), since one preparation serves the plain and the preferred problems (#2538).
2. **Counter.** At any dispatch loop, a value the loop defines that is not a phi, as rarely used, takes at its definition
   and at every range before it the place of its first range at a successor's entry, which the other successors' entries
   take theirs from (`tier1_cfg_body_hints`). The body-hint chain led `nVmStep`'s ranges to a dead phi's range in its slot
   before the loop.
3. **Slot webs of 64** (were 32): with the counter in a register, `sqlite3VdbeExec`'s largest phi web holds 43 values
   (`scripts/cloud/webstat.sh`), and at 32 a 32-bit loop phi and the latch's phi passing it took two slots: the back edge
   copied one into the other each opcode (+11.3 M stores, +5.8 M reloads, run `r3-126976` below).

## 2. Callgrind, speedtest1 and Lua (cloud, `callgrind/`)

#1189's tags (`scripts/cloud/measure.sh`, as the first record's), speedtest1 `--size 5` and Lua's five scripts:

| | main | head | head - main |
| --- | --- | --- | --- |
| speedtest1, all instructions | 2222.94 M | 2214.65 M | -8.29 M (-0.37%) |
| `sqlite3VdbeExec` | 453.25 M | 444.96 M | -8.29 M |
| its edge moves (e h x) | 9.64 M | 10.57 M | +0.93 M |
| its edge stores (T t) and spills (S) | 23.32 M | 22.04 M | -1.28 M |
| its edge reloads (U u) and reloads (L) | 41.07 M | 33.35 M | -7.72 M |
| its edge tags (e h x T t U u) | 57.97 M | 47.76 M | -10.21 M |
| its spills and reloads (S L) | 16.05 M | 18.21 M | +2.16 M |
| Lua, five scripts | 3975.56 M | the same, to the instruction | 0 |

- By slot (`callgrind/*/sqlite3VdbeExec.ins.gz`, per instruction): the counter's slot 12.48 to 9.53 M (main: a store on
  each dispatch edge and the latch's reload; head: stores and reloads in the 41 handlers whose entries hold it in its
  slot, OP_Column's 1.37 M among them, whose cursor needs r13 on its cache-miss path, laid out before the handler's join:
  the scan evicts in layout order), `encoding`'s 7.30 to 4.91 M, `aOp`'s 4.84 to 2.25 M.
- The code of every other function is the same in both speedtest1 binaries, and the Lua binaries are byte-identical
  (`scripts/cloud/fncode.py`): `sqlite3VdbeExec` goes from 17,813 instructions to 17,659, 1,285 stack stores to 1,219 and
  2,092 stack loads to 1,924. speedtest1's `--verify` hash and Lua's outputs match (`callgrind/*/st.verify`,
  `lua.cmp.txt`). `sqlite3GetToken` and `sqlite3_str_vappendf` move by tens of instructions from run to run on either build.

### Variants (`callgrind/variants.md`, `patches/experiments-rest.patch`'s BUSTER_X3824 bits)

- Resting only where a range's hint is already memory changes nothing: the handlers' entries follow the first handler's,
  whose hint is the value's own first register. Forced, for values defined before the loop only, it makes things worse
  (+4.3 M in `sqlite3VdbeExec`): `encoding` and `aOp` then fight over the freed register. With the loop's phis too: -5.19 M in
  `sqlite3VdbeExec`, but ungated it made `resolveP2Values` +3.1 M (seven values in a call-free switch loop, registers
  to spare), hence rule 1's crowding test.
- The counter's hints alone: -0.66 M. With the rest at a 32-value web: +16.8 M (the split web above); joining each phi's
  most frequent operand first recovers most (-6.84 M), a web of 64 or more all (-8.29 M).
- The rest bound: 10 uses +4.16 M, 25 -1.09 M, 40 and 100 -8.29 M, 250 -7.86 M (aMem rests too), 1000 -0.57 M; the
  rule's bound, half the successors, is 77 here.
- Counters at every dispatch without the use bound changed luaV_execute (its instruction word, read by most handlers;
  Lua's counts moved by a few thousand either way, its code grew by 57 instructions); with the bound, nothing outside
  `sqlite3VdbeExec` changes.

## 3. Run time on the 9700X (`9700x/`)

The first record's method (`scripts/9700x/`), speedtest1 alone since Lua's executables are the same bytes: its objects
built in the cloud by main's and the head's plain compilers (`objects-*.sha256`), linked after paddings, each executable's
`--verify` hash checked (`checks.txt`), each run pinned to CPU 2 and counted by `perf stat`, the revisions alternated.
100 ln(head / base), `analysis.txt` (32 paddings of 528 bytes, 15 rounds, 960 runs, none failed) and `first/analysis.txt`
(8 paddings, 7 rounds, 112 runs):

| | instructions | cycles, mean (95% interval) | task-clock | slower at |
| --- | --- | --- | --- | --- |
| 32 paddings | -0.36 at every padding | -0.67 (-0.92 to -0.43) | -0.57 (-0.79 to -0.35) | 4 of 32 |
| 8 paddings | -0.36 at every padding | -0.27 (-0.79 to +0.25) | -0.20 (-0.64 to +0.25) | 4 of 8 |

## 4. Compile time on the 9700X (`9700x/compile/`)

znver5 Release builds of main, the head and the head with `BUSTER_TIER1_DISPATCH_RESTS_TOGGLE` (`patches/toggle.patch`:
`BUSTER_DISPATCH_RESTS_OFF` turns the rules and the 64-value webs off in that executable), built in the cloud with CI's
LLVM 23.1.4 and baked on the 9700X (`links.sha256`, `compilers.sha256`); `measure-compile` of sqlite3.c (21 runs) and
lvm.c (41), `--tier1 --lanes 1`, pinned to CPU 2, one hold (`scripts/9700x/compile.sh`). Medians:

| | instructions | user cycles | wall |
| --- | --- | --- | --- |
| sqlite3.c, head against main | 6646.3 / 6629.5 M (+0.25%) | 2888.0 / 2884.7 M (+0.11%) | 539.19 / 538.52 ms |
| sqlite3.c, toggle on against off | 6654.1 / 6651.5 M (+0.04%) | 2893.9 / 2893.3 M (+0.02%) | 540.92 / 541.00 ms |
| lvm.c, head against main | 290.2 / 289.5 M (+0.24%) | 106.4 / 106.3 M | 23.96 / 23.94 ms |
| lvm.c, toggle on against off | 290.4 / 290.2 M (+0.07%) | 106.5 / 106.8 M | 24.21 / 24.32 ms |

The same executable puts the rules' cost at 2.6 M instructions of sqlite3.c's compile (0.04%); the toggle build with
them off is itself 22 M instructions from main's, the build-to-build variation the first record met.
`compile-first/` is the same comparison before the allocator's scan for resting classes left the loop every function
runs (+3.0 M then, the same objects).

## 5. Correctness

`test-tier1-cfg` (0 failures; the dispatch-rests fixture and its control; seed 7 keeps main's two mutant failures),
`test-tier1-allocation`, `test-tier1-pipeline --cross-check`, `test-tier1-frame`, `test-tier1-frame-execution`,
`test-tier1-schedule`, `test-tier1-emit`, `test-ir-optimize`, and `test-tier1-cfg-source` over sqlite3.c (2,668
functions, every allocation certified, the two problems agreeing in all 5,332 cases) and Lua's lvm.c, lstrlib.c and
lparser.c. The toggle's objects equal the head's with the rules on and main's with them off.

## Files

- `callgrind/main`, `callgrind/head`: the tag counts (`gap.c`'s TSVs), per-instruction counts of `sqlite3VdbeExec`
  (`scripts/cloud/cgaddr.py`: address, count, tag, instruction), speedtest1's hash and Lua's output checks;
  `variants.md`: every variant.
- `dump/`: head's allocation dump of `sqlite3VdbeExec` (the first record's `sqlite3VdbeExec-head.dump.gz` is main's) and
  the places table.
- `patches/`: the tag patch on `6b4138cd`, the experiments (on the tag patch, with the first record's dump code) and the
  compile-cost toggle.
- `scripts/cloud/`: callgrind runs and analyses; `scripts/9700x/`: the 9700X runs; `9700x/`: their outputs.
