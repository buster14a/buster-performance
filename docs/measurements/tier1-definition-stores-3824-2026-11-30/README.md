# Tier 1: a dispatch loop's carried values stored once at their definitions (buster#3824)

[buster#3824](https://github.com/buster14a/buster/issues/3824) carries #2553's part still open: `sqlite3VdbeExec`'s
dispatch-loop edge traffic, 60.18 M of speedtest1's 113.59 M on main. This record holds:

1. the diagnosis of that traffic, and the allocator rules tried against it (`callgrind/variants.txt`,
   `patches/experiments.patch`);
2. the change, [buster#3847](https://github.com/buster14a/buster/pull/3847): a value that a dispatch loop carries unchanged
   is stored once where it is defined (`tier1_cfg_definition_stores`);
3. its callgrind counts with #1189's tags, its run time on the 9700X by #2553's method, and its `--tier1` compile time
   with same-executable controls and an exact count of where it went.

The base is main `cde94d26`; the head is the branch (`850ee7e1`, then `96502824` and `932b30a7`, which make the rule
cheaper and whose objects are byte-identical to `850ee7e1`'s; section 5's heads are those steps).

## 1. The dispatch loop's traffic

Method: `scripts/cloud/measure.sh` (#2553's inputs, `--tier1 -fno-asynchronous-unwind-tables`, callgrind, #1189's
`gap.c` and the tag patch `scripts/cloud/kinds-main-7764f117.patch`, which applies to `cde94d26` unchanged), and the
allocation dump of that patch (`BUSTER_TIER1_DUMP_BLOCKS=3000`, `dump/`, read by `scripts/cloud/dump.py`).

`sqlite3VdbeExec`'s loop: the header (block 3544) increments `nVmStep` and tests the opcode's bound; the dispatch (3545,
merged into it) jumps through the table to 155 handlers laid out before it; the handlers' `break`s meet at the latch
(3543, 156 predecessors), which increments `pOp` and goes back to the header. The bound's failure and the table's
`OP_Noop`/`OP_Explain` entries go to the default block (3542), laid out just before the latch.

On main every one of the 155 dispatch edges moves values (`dump/sqlite3VdbeExec-main.dump.gz`):

| value | moves on the dispatch's edges |
| --- | --- |
| `nVmStep + 1` | r15 to its slot, 155 edges |
| `encoding` | its slot to r15, 123 edges |
| `aOp` (a phi) | its slot to r13, 79 edges |
| phi v7997 | its slot to r12, 57 edges |
| `db` | r14 to its slot, 26 edges |

By slot, from the tags (`callgrind/main/st.tsv.gz`): `nVmStep`'s 12.48 M (a reload at the latch and a store on each
dispatch edge, every opcode), `db`'s 8.45 M (reloads 4.84 M, edge stores 2.21 M, evictions' stores 1.32 M), `pOp`'s
8.39 M, `encoding`'s 7.39 M (reloads into r15).

Where the latch and header take their places from: the default block continues its layout predecessor's ranges (a
cold handler's leftovers), the latch's phis take their operands' places at its nearest predecessor in layout (the
default block), and the header's values and phis take the default block's entry (its first successor, `joined`). The
handlers' entries follow their first one's (block 27). Each value's place at the handlers' exits into the latch and at
their entries, against the dispatch's exit on main:

| value | dispatch's exit | handlers' exits (156) | handlers' entries (155) |
| --- | --- | --- | --- |
| `encoding` | slot | r15 105, slot 46, r13 4 | r15 123, slot 26, r13 3 |
| `db` | r14 | r14 115, slot 27, r12 12 | r14 122, slot 26, r12 7 |
| `p` | rdi | rdi 155, slot 1 | rdi 154, slot 1 |
| `aOp` | slot | slot 106, r13 49, rbx 1 | r13 79, slot 76 |
| `pOp` | rbx | rbx 140, r14 8, slot 6 | rbx 146, r14 5, slot 3 |
| `aMem` | rbp | rbp 140, slot 9, rbx 4 | rbp 147, slot 3, r12 2 |
| phi v7997 | slot | slot 120, r12 36 | slot 96, r12 57, none 2 |
| `nVmStep + 1` | r15 | slot 155, r13 1 | slot 155 |

Main's latch and header already hold most values where most handlers do. `nVmStep` rests in its slot in every handler:
its load, increment and store each opcode are what clang -O2 does too (its header reloads `nVmStep`, increments it and
stores it back, with `pOp`). `encoding` is the exception, in r15 in most handlers and in its slot at the dispatch.

### Rules tried (`callgrind/variants.txt`, `patches/experiments.patch`)

`BUSTER_X3824`'s bits, each a switch in an experiment build on the tag patch (the patch's header lists them). Against
main's 456.31 M instructions in `sqlite3VdbeExec`:

- **The default block takes its sibling's convention instead of merging (2):** 478.10 M. The latch and header then
  hold the handlers' first convention, which fills all six callee-saved registers; the header's `nVmStep` phi, allowed
  only callee-saved ones in the preferred problem (its web crosses calls), evicted `aOp` on every opcode.
- **A recipe a dispatch reads is hot, kept in r8 to r10 (4):** 472.36 M. Three switch tables in the function became
  resident, and every path after a call recomputed them into the handlers' convention.
- **A crossing value's call-free ranges may take a caller-saved register, avoided (8):** speedtest1 +104 M, Lua's five
  scripts +445 M: ranges took caller-saved registers where they had waited in their slots, and moved back after.
  Limited to recipes (16): +11.5 M in `sqlite3VdbeExec`, Lua +23 M. Limited to the dispatch's join (32) with bit 2:
  the header held the convention with `nVmStep` and the table in rax and rdx, but the handlers disagree among
  themselves (`aOp` and v7997 rest in their slots at more exits than they enter in registers): 476.18 M.
- **The header takes its dispatch's first successor's convention (64):** 475.27 M, for the same reason.
- **A join without an anchor votes its predecessors' exits per range (128):** the latch then holds `encoding` in r15
  (the majority), but the header, modeled on the default block, dropped it: 458.55 M. With bit 512 (a first successor
  that merges offers no convention), the header kept it in r15 and `encoding`'s reloads fell 3.56 M, but its slot was no
  longer stored once at the entry, and the handlers that evict it stored it again (S +1.82 M, t +1.69 M): 458.22 M.
- **A phi whose operand closed in memory waits in its slot (256):** 482.90 M (edge stores rose).
- **A value stored in a loop, defined outside every loop, is stored at its definition (1024):** `sqlite3VdbeExec`
  453.25 M, but speedtest1 as a whole +8.87 M: `yy_reduce` +7.7 M, whose entry runs on every call while the loop that
  evicts the value runs for one of its cases. Limited to values a dispatch carries (2048, the change): 453.25 M, and no
  other function in speedtest1 or Lua changes.
- With the vote and bit 512 on top (3712): `sqlite3VdbeExec` 451.65 M, speedtest1 −5.07 M and Lua −2.66 M, but 28 of
  speedtest1's functions and 5 of Lua's change, some with more spills or edge traffic (Lua's spill reloads +0.23 M):
  left out.

## 2. The change

`tier1_cfg_definition_stores`, in `tier1_cfg_finish` before the current-slot analysis: a general value, not a phi nor a
recipe, defined outside every loop (no backward edge in layout spans its block), live out of a dispatch (a block whose
multiway branch has a successor laid out no later than it), and held in its slot in some loop's block, has its defining
range stored just after the definition and reloaded at its next use there. `tier1_cfg_current_slots` then proves its
slot current on every path into the loop, and the loop's edges and evictions leave its stores out.

In `sqlite3VdbeExec` that is `p`, `db` and `encoding` (`dump/sqlite3VdbeExec-head.dump.gz`).

## 3. Callgrind (`callgrind/`)

`callgrind/main-head.txt` (`cum.py`), per function `main-head-speedtest1-functions.txt` (`fndiff.py`):

| | main | head |
| --- | ---: | ---: |
| `sqlite3VdbeExec`, all instructions | 456.31 M | 453.25 M |
| `sqlite3VdbeExec`, edge traffic (e+h+x+T+t+U+u) | 60.18 M | 57.97 M |
| `sqlite3VdbeExec`, spill stores and reloads (S+L) | 16.98 M | 16.05 M |
| speedtest1, all instructions | 2,225.99 M | 2,222.94 M |
| speedtest1, edge traffic | 113.46 M | 111.25 M |
| speedtest1, S+L | 40.54 M | 39.62 M |
| Lua's five scripts, all instructions | 3,975.56 M | 3,975.56 M |

- `sqlite3VdbeExec`: edge stores (t) −2.29 M, spill stores (S) −1.08 M; edge reloads (u) +0.08 M and spill reloads (L)
  +0.16 M, the definitions' reloads, once a call.
- The only other function that changes, `sqlite3_str_vappendf`, runs 17 more instructions over the run, one of them a
  spill store.
- Lua's five scripts run the same instructions. `ldebug.o` changes (`auxgetinfo`'s loop over its option string), which
  they don't run.
- speedtest1's `--verify` hash and Lua's outputs match (`callgrind/*/st.verify`, `lua.cmp.txt`).

## 4. Run time on the 9700X (`9700x/`)

#2553's method (`scripts/9700x/`: `setup.sh`, `link.sh`, `time.sh`, `round.sh`, `chain.sh`, `analyze.c`): Lua's objects
linked in 33 orders and speedtest1 after 8 paddings, 1,762 runs, none failed, 82 executables checked (`checks.txt`), each
run pinned to CPU 2 and counted by `perf stat`. The objects were built in the cloud by main's and the head's plain
compilers (`objects-*.sha256`). 100 ln(head / base), `analysis.txt`:

| | instructions | cycles, mean (95% interval) | slower at |
| --- | --- | --- | --- |
| speedtest1, 8 paddings | −0.13 at every padding | −0.37 (−0.88 to +0.14) | 2 of 8 |
| Lua, 33 orders | −0.01 (−0.03 to +0.01) | +0.01 (−0.36 to +0.38) | 15 of 33 |

The removed stores take no measurable time; speedtest1's mean leans faster, inside its interval.

## 5. Compile time (`9700x/compile*`, `singlestep/`)

`measure-compile`, `--tier1 --lanes 1`, pinned to CPU 2, `BUSTER_HOST_ARCH=vector` Release builds
(`BUSTER_DEBUG_INFO=0`), user instructions and cycles, medians. The final head is `932b30a7`:

| compile | sqlite3.c (21 runs) | lvm.c (41 runs) |
| --- | --- | --- |
| **final head against main (`compile6`, `-head4`)** | **+1.2 M instructions (+0.02%), cycles +0.04%** | +0.1 M |
| **control: the final code, rule on against off (`compile6`, `-toggle4`)** | **+1.6 M (+0.02%), cycles +0.04%** | 0.0 M |
| first head against main (`compile1`) | +4.69 M (+0.07%), cycles +0.17% | +0.16 M |
| second head against main (`compile2`) | +7.37 M (+0.11%), cycles +0.15% | +0.1 M |
| third head against main (`compile4`, `-head3`) | +6.6 M (+0.10%), cycles +0.05% | +0.1 M |
| control: the third's code, rule on against off (`compile4`, `-toggle2`) | +7.0 M (+0.11%), cycles +0.02% | 0.0 M |
| control: the third's code, on against dry (`compile5`) | +5.7 M (+0.09%), cycles +0.01% | −0.1 M |
| control: the third's code, dry against off (`compile5`) | +1.3 M (+0.02%), cycles +0.08% | +0.1 M |

The heads' builds differ from main's in more than the rule: the build's IR splitter partitions the backend unit around
the changed code, which moves a few million instructions between builds by itself (the second head, which does less
work than the first, read 2.7 M more). The controls are one executable (`BUSTER_TIER1_DEFINITION_STORES_TOGGLE`) with
the rule switched off (`BUSTER_DEFINITION_STORES_OFF`), or, for the third's code, finding its values without changing
any fragment (`BUSTER_DEFINITION_STORES_DRY`), through a small launcher (`scripts/9700x/launch.c`; `compile3`'s `sh`
wrapper cost 1.6 M of its own, which `lvm.c` shows).

Where the third's 7.0 M went (`singlestep/`): `scripts/cloud/count.c` single-steps every call of `tier1_cfg_finish`
whose input has 3,000 blocks or more (its `block_count`, at offset 260), callees included, in the cloud. Only
`sqlite3VdbeExec`'s qualifies: 37.31 M instructions with the rule off, 44.09 M with it on. A debug-info build of the
same control and `scripts/cloud/hist.c` (the counter with a histogram of addresses), symbolized by `attribute.py`, put
the 6.78 M in the rule itself, not in the stages after it as the dry control had suggested: its rebuild of the fragments
went over all 43,826 intervals (3.03 M) and made four copies for each, empty for all but three (3.07 M in `memmove`, 0.18
M in `memcpy`). The dry mode skipped that rebuild along with the cuts. The final code visits only the intervals it cuts
and shifts the others' offsets in plain loops; its objects are the same.

Cycles move within the 9700X's spread for these compiles (about 0.5% between builds, #3781's record). Per-symbol samples
(`profile3.tgz`, twenty compiles each way at `-c 20011`) don't resolve a 0.1% difference: functions the rule can't reach,
in the front end, moved by ±20 M between the two settings.

## Files

- `callgrind/main`, `callgrind/head`: the tag counts (`gap.c`'s TSVs), speedtest1's verification hash, Lua's outputs'
  comparison; `callgrind/variants.txt`: section 1's rules.
- `dump/`: `sqlite3VdbeExec`'s blocks, intervals, fragments and edge moves on main and the head.
- `patches/experiments.patch`: the switches of section 1, on the tag patch.
- `scripts/cloud/`: `measure.sh` and its readers; `count.c` and `hist.c`, ptrace counters of one function's calls (by
  single steps), and `attribute.py`, which symbolizes `hist.c`'s addresses.
- `singlestep/`: the counts and histograms of `sqlite3VdbeExec`'s `tier1_cfg_finish` with the rule on and off.
- `scripts/9700x/`, `9700x/`: the runs, analysis, checks, and compile times.
