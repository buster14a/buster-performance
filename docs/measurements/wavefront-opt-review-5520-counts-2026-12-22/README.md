# buster#5520: counts behind the 2026-12-22 review of the optimizing path

A review of the path from capture through B1 and SSA to B2 left comments on twelve issues. This record holds every figure
those comments call "counted", the programs that made them, and the arithmetic of the cycle budget on
[buster#5520](https://github.com/buster14a/buster/issues/5520#issuecomment-7936478295).

**Counts only.** Nothing here was timed, and nothing ran on the 9700X. Cycle figures come from the older records named below.

## What the counts say

- **Nothing reads most of what Cytron construction builds.** K-LiveDCE finds 44% of SQLite's phis and 80% of their arguments
  dead. Only 3,327 of the 11,010 variables read across blocks have more than one definition.
- **One home a variable allocates as well as ideally coalesced SSA, and no better.** Spill references plus edge moves fall to
  0.69× of today's on SQLite and 0.63× on `lvm.c`; ideal coalescing gives 0.66× and 0.63×. The case for homes is compile cost.
- **The parser's loop nesting can stand in for B2's exact loop depth.** With it, the real K-RA's weighted spills rise 0.32% on
  SQLite and 0.01% on `lvm.c`.
- **Three faults have to go before B2's output can ship,** and `--verify` accepts all three: B1 skips the constraint checks,
  some types don't follow the SysV convention, and K-Match emits BMI for a baseline target.
- **93.3% of B2's operations on SQLite, and 89.7% on `lvm.c`, have an `-O0` micro-op already.**
- **The optimizing driver uses none of B1, SSA construction or B2 yet.** All 2,544 functions of `sqlite3.c` fall back to
  `-O0`, and `-O1` and `-O2` write the same object.

## Inputs

- buster `bff26432e2cdd62d0bebcccbd75b203559647011` (`main`, 2026-12-22).
- `sqlite3.c` 3.53.2 and Lua 5.4.8's `lvm.c`, as `tools/ci/fetch-wavefront.sh` pins them, with `wf_gates`' flags.
- `dumps.sha256`: their `WFIRBIN1` dumps, the same as buster#5798's. Not committed: `run.sh` makes them.
- A cloud container (Xeon with AVX-512, clang 23.1.8). The counts don't depend on the host.

## Results

### Phis and variables (`out/ir_counts.txt`, `out/variables.txt`)

| | `sqlite3.c` | `sqlite3VdbeExec` | `lvm.c` |
| --- | ---: | ---: | ---: |
| phis, dead of all | 8,708 of 19,650 (44.3%) | 1,587 of 2,015 (78.8%) | 402 of 1,045 (38.5%) |
| arguments of dead phis | 104,665 of 130,357 (80.3%) | 69,968 of 73,392 (95.3%) | 9,309 of 13,135 (70.9%) |
| variables read in another block | 11,010 | | 275 |
| ... with several definitions | 3,327 | | 89 |
| variable phis Cytron places, arguments | 15,686, 122,429 | | 840, 12,725 |
| ... a demand-driven builder would keep | 7,018, 19,591 | | 440, 3,420 |
| rows a function, median and mean | 41, 111 | | 47, 535 |

Phis of `&&`, `||` and `?:` are in the first two rows but aren't variable phis.

### Ways to name what lives across blocks (`out/alloc_model.txt`)

| Weighted spill references + moves | `sqlite3.c` | | `lvm.c` | |
| --- | ---: | ---: | ---: | ---: |
| SSA values, as today | 729,259 + 968,064 | 1.00× | 619,287 + 759,838 | 1.00× |
| phi webs, ideally coalesced | 886,749 + 236,681 | 0.66× | 694,577 + 167,970 | 0.63× |
| one home for each variable with several definitions | 857,650 + 310,984 | 0.69× | 596,120 + 274,450 | 0.63× |
| ... worst case | 857,841 + 311,417 | 0.69× | 596,120 + 274,450 | 0.63× |

Names live across blocks go from 47,763 to 44,076 on SQLite and from 1,329 to 1,245 on `lvm.c`, so homes don't shrink
liveness much.

### The parser's loop depth in the real K-RA (`out/parser_depth.txt`)

Changes against B2's exact depth. The statistics weigh blocks by the exact depth in every row.

| Parser depth used in | `w_spills` | `w_edge` | `w_mops` |
| --- | ---: | ---: | ---: |
| `sqlite3.c`, functions without labels | +0.32% | +0.07% | +0.03% |
| `sqlite3.c`, every function | +0.45% | +0.06% | +0.04% |
| `lvm.c`, every function | +0.01% | 0.00% | 0.00% |

### What B2 can't yet emit correctly

- **Invalid C (`out/invalid_c.txt`, `cases/1.c` to `4.c`).** Too few arguments, an undeclared name, a duplicate `case` and a
  false `_Static_assert`: clang and `buster-wf-cc` reject each, B1 and B2's `--verify` accept each.
- **Calling convention (`out/abi.txt`, `cases/abi.c`).** Structs of 16 bytes go through one `rdi`, `long double` and `__int128`
  through one xmm register each. Seven SQLite functions take or pass structs by value; `yy_reduce` passes 15, all of 16 bytes.
- **BMI at baseline (`out/op_map.txt`, `out/abi.txt`).** 522 operations in 203 SQLite functions, 303 in 8 of `lvm.c`'s. K-Match
  takes no target.

### B2's operations against `-O0`'s micro-ops (`out/op_map.txt`)

| | `sqlite3.c` | `lvm.c` |
| --- | ---: | ---: |
| operations that emit code | 246,280 | 13,386 |
| one existing `WfMop` says the same | 229,786 (93.3%) | 12,008 (89.7%) |

The rest are mostly indexed or RIP-relative memory operands, `test` of 8 or 16 bits, three-operand `imul`, stores of a constant
and, in `lvm.c`, BMI shifts and floating spills.

## Method and limits

- **`alloc_model` is a simplified linear scan, so only its ratios mean anything.** It has no two-address ties, fixed registers
  or live-range holes, and leaves floating values out. Its SSA row has 968 K weighted moves on SQLite where the real K-RA has
  944 K, but 729 K spill references where K-RA has 1,122 K.
- **Homes are charged for more than a coalesced web:** registers held by constants, a move for each constant or copied write,
  and one for each write that would destroy a value still read later in the block. "Worst case" also gives every value read in
  another block other than through its home a register and a copy of its own.
- **"Ideally coalesced" ignores interference inside a web,** so a real coalescer would do a little worse.
- **`op_map` is strict** about operand ties, widths and addressing forms. Its header has the rules.
- **The demand-driven count** places a phi at each join a variable is live into, and drops those whose arguments all name one
  value, to a fixed point.
- **Not covered:** homes in the real B2, whose passes assume one definition a value; block order from the builder; RAD; and
  what any of this costs or saves in cycles.

## The budget on buster#5520

Its "today" column adds rows measured in separate 9700X runs on `sqlite3.c`. No single run has them all.

| M cycles | Today | Source | Suggested | Why (estimates) |
| --- | ---: | --- | ---: | --- |
| Front end and ELF | 21.32 | buster#5520's table | 21.3 | shared with `-O0` |
| Capture and side tables | 4.22 | [B1 record](../wavefront-opt-b1-5523-2026-12-20/README.md) | 1 | side tables only, bodies not captured |
| B1 lowering | 42.21 | same | 38 | no draft SSA records; no experiment shows it |
| SSA | 31.97 | same | 6 | no renaming, dominators, frontiers or loops (16.2), rows written once |
| Row-to-column conversion | 4.44 | [B2 record](../wavefront-opt-b2-5523-2026-12-20/README.md) | 0 | rows written straight into columns |
| B2 | 48.16 | same | 43 | less order and depth (3.44) and up to 1.90 of phi-edge copies |
| Encode | not built | | 2.8 | buster#5520's own row |
| Kernel | 19.59 | below | 5 | one arena, reused for each function |
| **Total** | **171.91** | | **117.1** | |

Kernel today is `-O0`'s 2.87, capture's 1.96 ([M1a record](../wavefront-opt-m1a-5522-2026-12-19/README.md)), B1's 11.38 and
B2's 3.38. Wall time is cycles / 5.55 GHz + 0.13 ms, as buster#5520 computes it: 31.1 ms and 21.2 ms, against `-O0`'s 8.53 ms.
The issues' own targets give 113.8 M and 20.6 ms.

## Reproduce

```sh
BUSTER=~/buster W=/tmp/counts ./run.sh
```

It exports the pinned commit, builds the tools with and without `ir_census.patch`, remakes both dumps, checks them against
`dumps.sha256`, and compares every output with `out/`. It takes under a minute on four cores, plus the download of the inputs.

- `ir_census.patch`, `ir_census.h`: hooks that write out B1's variables and loop nesting, and that let K-RA use the latter.
  Measurement only; the dumps come out the same with them.
- `ir_counts.c`, `alloc_model.c`, `op_map.c`, `print_mops.c`, `census.h`: the programs, over a dump.

## Where the counts are cited

[#5601](https://github.com/buster14a/buster/issues/5601#issuecomment-7936477402),
[#5620](https://github.com/buster14a/buster/issues/5620#issuecomment-7936476485),
[#5677](https://github.com/buster14a/buster/issues/5677#issuecomment-7936479266),
[#5678](https://github.com/buster14a/buster/issues/5678#issuecomment-7936480150),
[#5692](https://github.com/buster14a/buster/issues/5692#issuecomment-7936483875) and
[#5829](https://github.com/buster14a/buster/issues/5829#issuecomment-7936475530).
