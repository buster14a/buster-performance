# Placement-window census (buster#5686)

The census [buster#5686](https://github.com/buster14a/buster/issues/5686) asks for before anything is built: on
`sqlite3.wfir`, `lvm.wfir` and `raddbg.wfir`, how many pure rows Click's global code motion would sink into a
colder block or hoist out of a loop, what that is worth when weighted by frequency, and what it changes in live
ranges. Counts from a standalone tool over the frozen `WFIRBIN1` dumps; no engine change, no timing. 2026-12-21.

## Result

Sinking pure ALU rows and loads, weighted by frequency, is **0.07% (sqlite3) and 0.19% (lvm)** of the weighted
live rows, and **0.018% and 0%** of `w_mops` with B2's depth weights. Both are far under the issue's 1% kill line,
so the sinking half is dropped (finding 1). Hoisting is larger, but most of it is constant expressions B1 leaves
unfolded or address arithmetic K-Match already folds into memory operands (finding 3).

| | `sqlite3.wfir` | `lvm.wfir` | `raddbg.wfir` |
|---|---:|---:|---:|
| Functions / blocks / rows / live rows | 2,544 / 42,113 / 282,115 / 268,460 | 32 / 1,413 / 17,121 / 16,557 | 3,359 / 87,550 / 939,445 / 887,302 |
| `w_mops` (`wf_opt_b2_test --verify`, current main) | 9,897,210 | 13,925,693 | 2,012,333,412 |
| Pure live rows: ALU / load / remat (const, symbol and frame address) | 86,788 / 26,083 / 73,891 | 6,744 / 1,432 / 5,339 | 258,136 / 108,992 / 296,653 |
| **1. Sinks, ALU + load** (Click's choice strictly below the definition block) | 1,931 | 111 | 8,222 |
| ... into a colder block (they stop running on some paths) | 732 | 57 | 637 |
| ... saved, static frequency, share of the weighted live rows | **0.066%** | **0.187%** | 0.017% |
| ... saved, B2's `10^min(depth,4)`, share of `w_mops` | **0.018%** | **0.000%** | -0.002% |
| ... upper bound: rows whose late block is colder, before load barriers and the choice | 0.086% | 0.283% | 0.031% |
| Loads whose sink a store, call or atomic on the way blocks | 469 | 12 | 673 |
| Remat rows that move to their late block (rule 3) | 1,881 | 170 | 13,110 |
| ... of which into a more deeply nested block | 233 | 130 | 4,954 |
| **2. Live range removed** by the ALU + load sinks, rows (layout) | 97,857 | 596,545 | 503,430 |
| ... sunk rows whose removed segment holds a call (live across a call today, not after) | 744 | 92 | 1,166 |
| ... the same for remat rows: rows / crossing a call | 922,410 / 1,165 | 669,668 / 92 | 132,985,462 / 9,448 |
| **3. Hoisting candidates**, early outside the innermost loop, operands where they are today: ALU / load | 255 / 1,187 | 1 / 475 | 443 / 16,672 |
| ... with pure operands at their own early (transitive; loads allowed to move): ALU / load | 9,949 / 4,080 | 3,177 / 665 | 131,817 / 74,405 |
| ALU rows Click hoists (loads kept in place) | 5,580 | 2,660 | 60,100 |
| ... all-constant subtrees (constant folding deletes them) | 2,174 (1.75% of `w_mops`) | 2,579 (18.18%) | 29,374 (3.70%) |
| ... address-only (every user is a load or store address: K-Match folds them) | 2,276 (2.07%) | 74 (0.50%) | 18,470 (5.25%) |
| ... **other** (what LICM proper would move) | **1,130 (2.95%)** | **7 (0.002%)** | 12,256 (2.81%) |
| ... other, then live across a call | 620 | 6 | 7,937 |
| Loads Click would hoist if aliasing and speculation allowed | 3,299 | 497 | 70,519 |
| **4.** Moves in functions with no irreducible region, indirect branch or address-taken block (proxy for #5677's valid regions): sinks / hoists | 93.8% / 97.7% | 12.8% / 2.4% | 91.0% / 83.0% |

The `w_mops` shares compare a count of moved IR rows with a count of machine ops, both depth-weighted: an order of
magnitude, not an exact share.

1. **Sinking does not pay on today's IR.** B1's source-order IR has few partially dead pure values: 1.7% of
   sqlite3's pure ALU rows and loads move down at all, and 38% of those move into a colder block; the rest move
   to a block of the same frequency (only their live ranges change). The kill criterion, frequency-weighted sinks
   under 1% of `w_mops` on `sqlite3.wfir` and `lvm.wfir`, holds under both weightings. The upper bound (every row
   whose late block is colder, ignoring load barriers and Click's choice) is under 0.3% on all three. Inlining in
   `M3` can add sinkable rows; this census measures none of that.
2. **What sinking does change is live ranges**, mostly of rematerializable values: constants and addresses that
   B1 puts in a dominating block and uses far below. K-RA rematerializes those already, so this is a pressure
   question for K-RA's remat, not a reason for a placement pass. ALU and load sinks remove 97,857 rows of live
   range on sqlite3, and 744 of them stop being live across a call.
3. **Hoisting: fold first, then pressure.** On `lvm.wfir` 97% of the rows Click hoists (2,579 of 2,660) are
   unfolded constant expressions, mainly Lua's `MASK1`/`GETARG` macros (`shl`, `not`, `or` and `add` over
   constants); folding deletes them and leaves 7 real invariants. On `sqlite3.wfir` the real invariants (`ptradd`
   with other users, `icmp`, extends) are 1,130 rows and 2.95% of `w_mops`, and 620 of them would then be live
   across a call: #2618's loss, which is why `M3`'s LICM needs the pressure rule and the window bound (rule 2).
   Address-only arithmetic (2,276 rows on sqlite3) costs nothing where K-Match folds it and should not be hoisted.
   On `raddbg.wfir` loop depth overstates hoisting: its scope macros are run-once `for` loops (nesting to 36 deep,
   see the #5692 record), and most of its "other" hoists are `ptradd`s off frame slots inside them.
4. **Regions.** #5677 has not landed, so the share inside valid regions was not measured. The proxy (functions
   with no irreducible region, indirect branch or address-taken block) covers most moves on sqlite3 and raddbg;
   `luaV_execute` uses computed `goto` (`LUA_USE_JUMPTABLE`), so almost none of lvm's moves are in such functions.

## Method

`scripts/place_census.c` loads a dump with the engine's own loader (`wf_opt_load_bin`) and, per function:

- **Liveness** from roots, with B2's opcode tables (`wf_b2_soa_op_props`, `wf_b2_soa_op_uses`): its live-row
  counts equal the B2 and #5692 records' (268,460, 16,557, 887,302). Dead rows are DCE's and are not counted.
- **Pure rows:** remat (`iconst`, `fconst`, `symaddr`, `blockaddr`, static `alloca`); non-volatile `load`; ALU
  (integer and FP arithmetic, compares, `select`, casts, `ptradd`, lane ops) without FP-environment access.
  Division and remainder are left out as trapping, as are atomics, aggregate loads and calls.
- **Dominators** from `wf_opt_compute_doms`, **loop depth** from B2's `wf_b2_compute_exact_loop_depth` (the depth
  `w_mops` uses).
- **Early**, as Click's early pass: the deepest block on the dominator tree among the operands' own early blocks
  (a load's early is its own block, since loads are not hoisted here). "Direct early" in item 3 takes the
  operands where they are today instead.
- **Late**, as Click's late pass, users before definitions (reverse RPO, rows backwards): the dominator LCA of the
  blocks the users were given, a phi's use counted at the end of its predecessor.
- **Choice:** the least frequent block on the dominator path late -> early, ties keeping the later block (Cuik's
  `gcm.h` rule); remat rows go to late (rule 3). A load sinks only if no store, call, atomic, fence or volatile
  access lies after it in its block, before its new position, or in any block on a path between (a backward walk
  from the target, stopping at the definition block); otherwise it stays.
- **Static frequency** (#5685's column has not landed): `f(b) = 10^min(depth,4) * g(b)`. `g` is 1 at entry,
  split equally over a block's successor edges, except that an edge leaving the block's innermost natural loop
  weighs 0.1 against 1 for an edge staying in it; back edges drop out, and a loop's exit edges share the mass that
  entered its header in proportion to their within-iteration mass. Irreducible cycles get no loop factor. A switch
  splits equally over its cases, so a dispatch loop's cases read about `10/cases`.
- **Live range removed:** layout rows between the row and its new position (the first user placed in the target
  block, else the target's terminator). A few hundred moves land earlier in layout than the row (`lr_neg`); they
  are not counted.
- **Kinds of ALU moves:** all-constant subtree (every operand transitively an `iconst`/`fconst`), address-only
  (every live user is a `load` or `store` taking it as the address), other.

`out/t1_*.txt` is the tool on `scripts/t1.c`: `x = p[1]*3+7; if (c) return use(x);` sinks its load, multiply and
add into the arm together; a load followed by a store to a global stays; `a*b+1` in a loop hoists to the entry.

## Inputs

The dumps were regenerated in the container from buster `61e506226c9f` (the B2 record's base) with the B1
record's flags. `sqlite3.wfir` and `lvm.wfir` are byte-identical to the #5692 record's; `raddbg.wfir` has the
same functions and rows but compiles against this host's X11 and freetype headers rather than the 9700X's frozen
ones, so its size and hash differ (`meta/env.txt`). The census tool and `wf_opt_b2_test` were built at buster
`e5323c4bbd6e`. The dumps are not stored.

## Reproduce

```bash
bash tools/ci/fetch-wavefront.sh /tmp/wf-inputs       # in a buster checkout
./scripts/run.sh /path/to/buster /tmp/wf-inputs /tmp/5686
```

`PC_DEBUG=FUNCTION ./place_census DUMP` prints each candidate row of one function with its blocks, frequencies
and choice.

## Not measured

- Compile cost of a placement pass (the issue charges it to Sweep 2's budget; with the sinking half dropped there
  is nothing to price here).
- Runtime: this is a static count. `w_spills` and paired 9700X runs belong to an implementation, which the
  kill criterion rules out for sinking.
- The share inside #5677's valid regions (item 4 above gives a proxy).

## Files

- `scripts/place_census.c`: the census tool (one-off, not for merging into buster).
- `scripts/run.sh`: dumps, `w_mops` and the census, from a buster checkout and `fetch-wavefront.sh`'s inputs.
- `scripts/t1.c`, `out/t1_*.txt`: the hand-written check.
- `out/census_*.txt`: the tool's output per dump; `out/b2_verify_*.txt`: `wf_opt_b2_test --verify` (live rows,
  `w_mops`); `out/*_b1.log`: the dump runs.
- `meta/env.txt`: hashes of the dumps and tools, machine.
