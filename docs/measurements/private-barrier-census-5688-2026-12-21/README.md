# buster#5688: census of a private barrier class for locals whose address never leaves the function

[buster#5688](https://github.com/buster14a/buster/issues/5688) (part of #5520's Sweep 1, "last-barrier memory
forwarding") proposes Cuik's middle tier, `RENAME_MEMORY`: a stack-homed local whose address never leaves the function
gets its own barrier class, so calls and stores through other pointers stop ending forwarding from it. This record is
the census the issue asks for first. Nothing in the engine changed.

**Verdict.** The middle tier proper forwards almost nothing: loads from *addressed* private objects (pointer arithmetic,
partial or block access) that only the tier forwards are **0.00%** of `sqlite3.wfir`'s loop-weighted loads, **0.40%**
of `raddbg.wfir`'s and **0** in `lvm.wfir`, against the issue's 2% kill line. Read literally, the issue's criterion
(every private object) is 0.16% on sqlite3 but **4.39%** on raddbg; 3.99 points of those are loads from objects only
ever loaded and stored whole at the `ALLOCA` itself. Those need no memory tier at all: SSA promotion (`mem2reg`) turns
them into values. And that class is large: loads from whole-object private **scalars** are **6.89%** (sqlite3),
**31.24%** (lvm) and **9.54%** (raddbg) of all loop-weighted loads. B1 leaves them in memory because its address-taken
test is keyed by identifier per function, not by declaration (probe below), and because `*(T*)&x` punning keeps a
scalar stack-homed. Recommendation: drop the middle tier; promote whole-object private locals instead ([buster#5759](https://github.com/buster14a/buster/issues/5759)).

## Inputs

- buster `e5323c4bb` (`main`, 2026-12-21); dumps made by `wf_opt_b1_test --dump-bin` with wf_gates' lines, in a cloud
  container (Xeon with AVX-512, Ubuntu 24.04, glibc 2.39, clang 23.1.8). `run.sh` has every command.
- `dumps.sha256`: the three dumps (12.2, 0.68, 39.1 MB; not committed). sqlite3 (282,115 rows, 42,113 blocks) and lvm
  match the sizes and row counts of the [B1 record](../wavefront-opt-b1-5523-2026-12-20/README.md)'s `arm2_*.wfir`
  of `0f1215396` but not its hashes. raddbg (939,207 rows, 3,359/3,416 functions, as there) used this host's headers,
  with two departures written in `run.sh`: clang 23's `_mm*_set1_pch` take `float` instead of `_Float16 _Complex`, which
  the wavefront refuses, and `--no-verify`, because this glibc trips the #5568 call-signature check in
  `str8_cstring_capped`.
- Static counts only, so the host does not matter and no 9700X time was spent.

## Method (`wf_private_mem_census.c`)

- **Provenance.** Each value carries the `ALLOCA` it derives from (through `PTRADD`, and through phis and selects whose
  every pointer operand has the same object; a merge with another pointer escapes both), its root pointer after
  stripping constant `PTRADD`s, and its constant offset.
- **Escape test** (the issue's rule): every use of a derived value is the address of a non-volatile `LOAD`/`STORE`/
  `AGG_*`, either pointer of `MEMCPY`/`MEMMOVE`, the destination of `MEMSET`, a `PTRADD` base or a matching phi/select.
  Anything else escapes: call argument, stored value, `RET`, `PTRTOINT`, `ICMP`, atomic or volatile access, offset or
  size operand. Dynamic `ALLOCA`s count as escaping (there are none). With `ICMP` allowed the counts are identical.
- **Private split.** *Whole-object*: every access is a load or store of the object's full size at the `ALLOCA` itself
  (SSA-promotable; Cuik's `RENAME_VALUE`), scalar or aggregate. *Addressed*: anything else (Cuik's `RENAME_MEMORY`).
- **Forwarding.** A must-available-stores dataflow (intersection over predecessors, to a fixpoint in RPO), keyed by
  exact (root, offset, size), counted twice:
  - **A, the plan as written** (one barrier stream): calls, `CALL_IND`, helpers, inline asm, fences, atomics, `va_*`
    and volatile accesses kill every store; any other write kills every store except those to the same root at a
    provably disjoint constant range. No TBAA (`alias_id` is 0 without `-fstrict-aliasing`).
  - **B, with the tier**, for private objects: only the object's own overlapping writes kill (all of its stores when
    the write's offset is unknown).
  - "Only with the tier" is B and not A. A load forwards only from one store available on every path with the same
    offset and size: no phi insertion, no partial overlap, so these are lower bounds for a pass that builds phis.
- **Dead stores.** Backward object liveness (reads gen; nothing kills): a write to a private object that no later read of
  the object can follow.
- **Loop weight.** `10^min(depth, 4)` with B2's exact depth (`wf_b2_compute_rpo` + `wf_b2_compute_exact_loop_depth`,
  `wf_b2_loop_weight`), as B2's quality metrics use.

## Results

Shares of all loads (`LOAD`, `AGG_LOAD`), loop-weighted unless counts are given. `census.md` has every row, by module.

| | `sqlite3.wfir` | `lvm.wfir` | `raddbg.wfir` |
| --- | ---: | ---: | ---: |
| Functions / with an `ALLOCA` | 2,544 / 536 | 32 / 14 | 3,359 / 2,103 |
| `ALLOCA`s | 1,040 | 153 | 13,247 |
| private (strict rule) | 82 (7.9%) | 121 (79.1%) | 9,596 (72.4%) |
| &nbsp;&nbsp;whole-object (scalar + aggregate) | 50 + 0 | 120 + 0 | 2,309 + 1,977 |
| &nbsp;&nbsp;addressed | 32 | 1 | 5,310 |
| first escaping use: call argument | 897 | 31 | 3,475 |
| private objects per function: max | 14 (`sqlite3Pragma`) | 113 (`luaV_execute`) | 1,515 (`rd_frame`) |
| addressed private per function: max; functions over 64 | 6; 0 | 1; 0 | 324 (`rd_frame`); 10 (1,391 objects) |
| loads (count) | 26,128 | 1,432 | 119,538 |
| loads from private objects | 7.28% | 38.07% | 15.63% |
| &nbsp;&nbsp;from whole-object scalars (removed by `mem2reg`) | **6.89%** | **31.24%** | **9.54%** |
| &nbsp;&nbsp;from addressed objects | 0.38% | 6.83% | 5.58% |
| private, forwarded by the plan as written (A) | 0.20% | 9.36% | 1.35% |
| **private, forwarded only with the tier (B, not A)** | **0.16%** | **8.76%** | **4.39%** |
| &nbsp;&nbsp;store in the same block, a call between | 0.03% | 0.18% | 0.91% |
| &nbsp;&nbsp;store in the same block, only a foreign store between | 0.01% | 1.95% | 0.42% |
| &nbsp;&nbsp;**from addressed objects (the tier proper)** | **0.00%** (18 loads) | **0** | **0.40%** (2,003 loads) |
| any load, forwarded by the plan as written (A) | 1.76% | 9.36% | 1.39% |
| private writes never read afterwards (share of stores) | 0 | 0 | 0.42% (224, all but 1 to objects never read) |

The issue's four questions:

1. **Tiers and sizes.** Private is 7.9% of sqlite3's `ALLOCA`s and 72–79% of lvm's and raddbg's, but most of lvm's and
   45% of raddbg's private objects are whole-object, not addressed. A 64-bit mask of addressed private objects per
   function suffices everywhere but ten raddbg functions (the UI builders `rd_frame`, `rd_window_frame`, ...), which
   hold 1,391 of its 5,310.
2. **Forwardable loads.** Above. Unweighted, the tier proper is 0.07% (sqlite3) and 1.68% (raddbg) of loads.
3. **Dead private stores.** None in sqlite3 or lvm; 0.42% of raddbg's weighted stores, nearly all to locals never read.
4. **Loop weighting** shrinks sqlite3's and raddbg's tier-only share for addressed objects (0.07% to 0.00%, 1.68% to
   0.40%) and raises the whole-object share (lvm's `luaV_execute` loop).

## Why scalars stay in memory

`probes/scope.c`: `f` declares `int x` in two branches; one passes `&x` to a call, the other only loops on its `x`.
B1 gives both an `ALLOCA` (`probes/f.ir`); `g`, with the second branch alone, has none. B1's `wf_opt_ssa_decl_local`
stack-homes a scalar when `wf_is_addr_taken_fast(eng, v_id)` (`c_wavefront_lower.c`) says the identifier's address is
taken anywhere in the function. sqlite3's `vdbeRecordCompareInt` shows the second cause: `lhs = (i64)*(int*)&y;` takes
`y`'s address only to reload it at its own size. Both leave a whole-object private `ALLOCA` an IR-level promotion
handles; only the first has a front-end fix (address-taken per declaration).

## Checks

`probes/fwd.c`'s six functions land where expected (`probes/census_probes.md`): a call between a local array's store and
load (tier-only, call), a store through a parameter between (tier-only, foreign store), nothing between (plan as
written), a call on one branch (tier-only, across blocks, `probes/d.ir`), a store never read (dead), and an array passed
to a call (escaping).

## Not measured

Compile cost (the issue leaves it unpriced; with the tier proper at 0.00–0.40% of weighted loads there is little to
price) and runtime. The census reproduces from scratch: `BUSTER=... W=... ./run.sh` gives these dump hashes and an
identical `census.md`.
