# Wavefront's working state as an allocation problem: registers, L1D and L2 (2026-12-21)

A study for [#4961](https://github.com/buster14a/buster/issues/4961), following the data-movement record
[`wavefront-5687-data-movement-2026-12-21`](../wavefront-5687-data-movement-2026-12-21/README.md)
([#5687](https://github.com/buster14a/buster/issues/5687)). It asks where each piece of the engine's working state
should live (a general-purpose register, a vector or mask register, the first-level data cache, the second-level
cache), measures where it lives today and why, and tests how much a placement chosen from measurements gains over the
one clang's register allocator makes.

No engine change. Nothing here was timed: every figure is an executed-instruction count from a cloud container
(Intel Xeon with AVX-512, running the `-march=znver5` binary), which is the same on any machine. Cycle figures are
either the 9700X's from the #5687 record or a model, and are marked.

## Revisions and what each thing is

- `buster` `da64b94016ebf1955bc159c2084f91431dac440a` (remote `main` on 2026-12-21T09:36Z), `buster-performance`
  `9b80529d49fc3c5da8efb0875787be2b600465cb`. Clang 23.1.8, the guide's `buster-wf-cc` line
  (`-O3 -g -march=znver5 -fno-strict-aliasing -static`, `tools/wavefront/wf_cc.c`).
- Units: `sqlite3.c`, `shell.c` and musl's `vfprintf.c` from the pinned corpus `preprocessor-391e729af658`, with the
  #5687 record's hermetic arguments. Objects: `sqlite3.o` `4d73bcce…`, `shell.o` `c61cd67c…`, `vfprintf.o`
  `a67f0403…` (`SHA256SUMS`). Every stepped compile and every variant below produced the same three objects.

| Status | What |
|---|---|
| Implemented on `main` | Section placement macros; `preserve_most` on about 300 cold helpers; no `preserve_none`, no interprocedural register allocation, no global register variables anywhere in the engine |
| Measured here | The census (tables below); the model's bound; six scratch builds traced for instruction counts |
| Scratch prototypes (not proposed for merge as they are) | `ipra`, `none`, `cut`, `cut-v1`, `callees-most`, `most` builds (`patches/`) |
| Proposed before, not built | #5687's design item 1 ("State in registers, not on the stack": one frame per stage loop, `preserve_none` for the warm middle); #5217's Path A |
| Tried and rejected before | `preserve_most` on warm helpers (#5098's follow-up: +288 B warm code, +24 K L1I misses); the `expr_io[]` path (#5217: 0.385 M cycles); a profile-guided build (#5248's census: instructions −0.6 to −3.3%, mispredicts up on every corpus, by 0.1 to 4.9% and 20.7% on `stdio_med`, cycles −0.6% held out and +0.6% on `sqlite3.c`); more mask-register spills in ENCODE (#5239 V3) |

## Method

`tools/step.c` single-steps a compile with ptrace and, for every instruction, counts executions and classifies its
memory operand by address (stack, the engine's static `WfEngine`, read-only data, other). It keeps for every stack
slot the function that last stored it and the number of calls executed since, so a stack load is one of: the pop of a
push, a reload with no call since the store, a reload across a call, or a read of what another function stored. It
runs a TAGE-style predictor (a bimodal table and twelve tagged ones) and a timing model: instructions dispatch four a
cycle, a load takes four cycles, a forwarded store six or one (both are kept, since whether Zen 5 renames a stack
slot here is not measured), and time restarts at each modelled mispredict. The model runs each instruction twice:
as it is, and in a world where scalar state (stack slots and engine fields addressed without an index) lives in
registers, so that its pushes, pops and pure moves do not exist and its values are ready when produced.
`tools/prep.py` makes the instruction table (llvm-objdump for boundaries, capstone for operands);
`tools/ipa.py` builds per-function liveness of the fifteen allocatable registers from the binary and the call graph.

Checks: the stepped compiles' objects equal the unstepped ones; `vfprintf.c`'s loads and stores are within 0.2% and
1.1% of the #5687 record's Pin trace; the modelled mispredicts are 617,477 on `sqlite3.c` against the 9700X's 596,829
in that record (+3.5%; it measured `611c174`), 172,966 against 161,972 on `shell.c` (+6.8%), 26,260 against 19,615 on
`vfprintf.c` (+34%, the smallest unit). Two runs of one build differ by at most 1,550 instructions (0.002%, on
`sqlite3.c`).

Cost of the information: a stepped compile takes 33 to 36 µs an instruction here (`vfprintf.c` 2.5 minutes,
`shell.c` 16 minutes, `sqlite3.c` 52 minutes on one CPU); the static analysis takes seconds; a candidate build takes
20 s. The Pin tool `main` now has ([buster#5716](https://github.com/buster14a/buster/pull/5716)) gives
the address classes in seconds; the provenance of stack loads, the liveness and the cut are what this record adds.

## Where the state is today

Executed instructions, baseline build:

| | `vfprintf.c` | `shell.c` | `sqlite3.c` |
|---|---:|---:|---:|
| Instructions | 4,137,406 | 30,089,658 | 95,965,054 |
| Loads / stores | 853,480 / 439,825 | 5,883,545 / 3,335,824 | 18,138,824 / 10,145,879 |
| Stack loads / stores | 342,513 / 314,719 | 2,535,888 / 2,236,594 | 7,593,120 / 6,505,556 |
| Engine loads / stores | 179,484 / 44,580 | 1,050,434 / 498,057 | 3,050,280 / 1,628,218 |
| Read-only data loads | 115,232 | 725,538 | 2,082,267 |
| Calls / pushes | 24,991 / 133,634 | 166,321 / 915,908 | 458,109 / 2,569,664 |
| Modelled mispredicts | 26,260 | 172,966 | 617,477 |

### Stack loads by cause

| | `vfprintf.c` | `shell.c` | `sqlite3.c` |
|---|---:|---:|---:|
| Pop of a pushed register | 128,839 (40.6%) | 888,535 (37.5%) | 2,493,011 (34.9%) |
| Same function, no call since the store | 98,282 (31.0%) | 825,278 (34.8%) | 2,708,466 (38.0%) |
| Same function, across a call | 61,981 (19.5%) | 544,055 (23.0%) | 1,605,903 (22.5%) |
| Another function stored it | 15,756 (5.0%) | 109,458 (4.6%) | 316,232 (4.4%) |

Returns' loads of their return address are left out; the rest of the stack loads (0.2 to 4.0%) read memory with no
store recorded. Saves and restores (35 to 41%) and reloads with no call since the store (31 to 38%) are the two large
classes. Reloads across a call, the class a calling convention can reach from the caller's side, are 20 to 23%. Of
the reloads in the same function, 72 to 73% are a move from the slot into a register and the rest are memory
operands of other instructions.

### Register saves: who needs them

For every call the analysis knows which registers the caller holds a value of its own in, live after the call, and
for every function which registers it saves and which it and everything below it write. A save at a function's
entry is dead when no frame above holds a live value in that register. Functions entered other than by a direct
call (the start; 2 executed) owe their callers the C convention's six; libc's functions are taken as they are.

| Engine functions | `vfprintf.c` | `shell.c` | `sqlite3.c` |
|---|---:|---:|---:|
| Saves executed at entries | 119,670 | 791,121 | 2,192,979 |
| Dead: no frame above holds a live value in the register | 57,608 (48.1%) | 365,135 (46.2%) | 960,692 (43.8%) |
| Minimum cut (below) | 59,226 (49.5%) | 414,388 (52.4%) | 1,203,776 (54.9%) |
| Instructions the cut's placement removes (a push and a pop each) | 120,888 (2.9%) | 753,466 (2.5%) | 1,978,406 (2.1%) |

The minimum cut is the least save traffic any placement reaches with today's register assignment inside each
function, in the model's costs (a save is a store and a load wherever it is placed). Buster's call graph has no recursion (CI's rule), so for each register it is one max-flow on a DAG: a
source feeds every call site where the caller holds a value of its own in the register, and every function entered
from outside; saving around a site costs the site's executions; saving at a function's entry costs its entries; a
function that writes the register connects to the sink; a function that does not passes the demand to its callees.
The cut picks, per register, the cheapest set of places that separates every live value from every writer. The C
convention is one fixed answer (the six callee-saved registers at the writer's entry); `preserve_most` is another
(fourteen); `preserve_none` moves everything to the sites. (A first version of the analysis took every function's
unsaved callee-saved registers to be live through it, as if each could be called from outside; it gave 41 to 47%
dead and a cut of 52 to 56%, and the selection it made is `cut-v1` below.)

Calls are over-subscribed: a caller holds four registers of its own live across a call on average, and those plus
the registers the callee and everything below it write fit in fifteen at 20.5% (`sqlite3.c`), 23.2% (`shell.c`)
and 31.3% (`vfprintf.c`) of executed calls; counting only the callee's own writes, at 49 to 52%. A fifth to a quarter
of calls have six of the caller's registers live across them.

### Reloads happen with registers free

At each executed reload of a stack slot into a general-purpose register, the liveness says how many of the fifteen
registers are busy: holding a value that is used later, or a callee-saved register the function does not save (it
could use one only by adding a save).

| Engine functions | `vfprintf.c` | `shell.c` | `sqlite3.c` |
|---|---:|---:|---:|
| Reloads executed | 113,753 | 984,749 | 3,087,290 |
| With at least two registers free | 89.8% | 93.4% | 93.4% |
| With at least four registers free | 69.5% | 76.4% | 76.0% |
| Registers busy on average in `wf_eval_expr`, everywhere / at its reloads | | 8.5 / 8.7 | 8.6 / 8.8 |

So the allocator does not run out of registers where it reloads: it has homed a value in memory because somewhere on
its live range no register was free (across a call, six survive), and it does not bring it back in the call-free
stretches. (The liveness can only overstate: every return is taken to return in `rax` and `rdx`, an indirect call to
read all six argument registers, and a jump table to reach every block nothing else reaches.)

`wf_eval_expr` is the largest case: 21.7% of `sqlite3.c`'s instructions and 20.6% of `shell.c`'s. Its slots off
`rsp`, on `sqlite3.c` (56,106 entries; names from DWARF):

| Slot | Variable | Loads | Stores | Loads with no call since / across a call |
|---|---|---:|---:|---:|
| `rsp+4` | `otop` (operator on top) | 280,347 | 235,767 | 237,065 / 43,282 |
| `rsp+32` | `sb` (stack base, set once) | 212,753 | 56,106 | 122,296 / 90,457 |
| `rsp+24`, `rsp+40` | `vsp`, `d_osp` | 183,187 | 281,975 | 147,450 / 35,737 |
| `rsp+76` | `thresh` | 136,669 | 81,396 | 112,793 / 23,876 |
| `rsp+8` | `kinds` (set once) | 131,165 | 56,106 | 66,259 / 64,906 |
| `rsp+48` | `p` (token cursor) | 81,396 | 82,787 | 61,617 / 19,779 |
| `rsp+56` | `mc` (the local copy of `mop_count`) | 44,935 | 134,579 | 44,827 / 108 |
| all slots | | 1,237,538 | 1,141,710 | |

None of these has its address taken in the engine's variant of the function. Its calls leave zero to five of its
registers live (its cold helpers already take their state through `expr_io[]`), and two of its four most frequent
callees are `preserve_most` already. Making its seven C-convention callees preserve every register (`callees-most`
below) did not move the cursors into registers: the function's own stack loads rose by 4,762 on `vfprintf.c`. So in
this function the calls are not the cause.

### Engine fields

`sqlite3.c`; fields of eight bytes or less take 2,283,537 loads and 686,012 stores (3.1% of instructions).

| Field | Loads | Stores | Per 1,000 instructions |
|---|---:|---:|---:|
| `mop_count` | 382,105 | 284,098 | 6.94 |
| `binds` (pointer, set once) | 173,931 | 1 | 1.81 |
| `tok_data` (pointer) | 128,700 | 6,869 | 1.41 |
| `tile` (pointer) | 127,199 | 1,069 | 1.34 |
| `expr_stk_top` | 88,394 | 31,746 | 1.25 |
| `undo_count` | 53,492 | 19,471 | 0.76 |
| `expr_cast_top` | 33,065 | 31,746 | 0.68 |
| `tok_kind` (pointer) | 56,106 | 6,869 | 0.66 |
| `label_count` | 30,430 | 27,892 | 0.61 |
| `expr_io[6]` (array) | 324,355 | 298,143 | 6.49 |
| `ctrl[512]` (array) | 116,427 | 102,310 | 2.28 |

`mop_count` is a counter carried through memory: each mop loads it, stores the mop and stores it back. The engine is
built with `-fno-strict-aliasing`, so any store through a pointer forces the fields to be read again.

### Vector and mask registers, and the caches

`sqlite3.c`: 15.0% of executed instructions are vector instructions, 5.1 M use a mask register. Vector registers go
to the stack 91,001 times and come back 75,466 times; mask registers 3,315 and 3,980. Read-only data is loaded
2,082,267 times: 753,100 vector constants into a register, 574,638 vector operands folded into an instruction,
754,529 scalar table reads. The engine's 423 KB static is touched in 1,454 lines (91 KiB); 3 lines carry half of its
accesses and 123 lines (7.9 KiB) carry 90%. The #5687 record has the L1 fills by buffer: state (stack, constants,
engine scalars) is 50 K of 1,006 K fills.

## How much register residency can be worth

The model's counterfactual removes 15.2% (`vfprintf.c`), 15.9% (`shell.c`) and 14.8% (`sqlite3.c`: 11,372,735 stack
and 2,857,885 engine) of executed instructions, and shortens the wait for a mispredicted branch to resolve.

| | `vfprintf.c` | `shell.c` | `sqlite3.c` |
|---|---:|---:|---:|
| 9700X user cycles (#5687 record, M) | 1.735 | 12.054 | 41.131 |
| Dispatch slots saved, at four a cycle (model, M cycles) | 0.158 | 1.195 | 3.558 |
| Branch resolution saved, forwarding 1 to 6 cycles (model, M cycles) | 0.017–0.025 | 0.103–0.177 | 0.335–0.628 |
| Bound, share of user cycles | 10.1–10.5% | 10.8–11.4% | 9.5–10.2% |

The two parts add without overlap: a removed instruction is charged once, as a slot; a branch that waits for a reload
is charged the extra wait only. Four a cycle is the 9700X's own rate once mispredicts are taken out:
`sqlite3.c` has 41.13 M cycles, 596,829 mispredicts at 25.6 to 35 cycles leave 20.2 to 25.9 M for 96.1 M
instructions, 3.7 to 4.75 a cycle. A token of `sqlite3.c` (633,396) costs 64.9 cycles: 24 to 33 are mispredicts, and
22.5 of its 151.5 instructions are removable state traffic, 5.6 cycles, plus 0.5 to 1.0 of resolution. The #5687
record's bound (6.6 M cycles, 16%, all stack instructions at 0.43 cycles) is the same pool priced at the average
cycle cost; this one prices it at the dispatch rate and adds the dependency part.

Nine tenths of the bound is dispatch slots. Whether a removed state instruction returns a quarter of a cycle on
Zen 5 is not known: #5217 measured the body stage with 92.3 M empty front-end slots and 0.7 M cycles of back-end
stall, and the profile-guided build removed up to 3.3% of instructions without a cycle gain while moving
mispredicts. The experiment below measures that rate.

## Which values belong where

| Level | Capacity | Residents that earn it | What stays out |
|---|---|---|---|
| General-purpose registers | 15 | In the expression loop: `otop`, `vsp`, `d_osp`, `p`, `mc`, `thresh` (six loop-carried cursors, 3 to 10 accesses an entry each, where six and a half registers sit free on average). In every lowering loop: `mop_count`. In a stage loop: the bases read more than once an iteration (`binds`, `tile`, `tok_data`) | Values set once and read a few times an entry (`sb`, `kinds`): a memory operand is as cheap as a reload and frees the choice |
| Vector registers | 32 | The kernels' constants, inside call-free loops only: no clang convention preserves a vector register across a call (checked for the C convention, `preserve_most` and `preserve_all`); `-enable-ipra` is the only way a caller keeps one across a call | Anything across a call. The pool is small: 753 K constant loads (0.8% of instructions) and 166 K stack moves on `sqlite3.c` |
| Mask registers | 7 | Transient results inside a kernel | Everything else; 7,295 stack moves on `sqlite3.c`. #5239 V3 showed what more cost |
| L1D | 48 KiB | The engine's hot head (3 lines for half its accesses), `expr_io[]`, `ctrl[]`, frames: state read less than about twice a loop iteration or wider than a register | Loop-carried counters (`mop_count`, `otop`): a counter in memory adds a store-to-load forward to its chain |
| L2 | 1 MiB | Streams and tables (token arrays, tiles, the 64 KiB mop ring, the intern tables): #5687's subject | State: it is already in L1D |

Permanent residency, one register given to one value for the whole compile, earns nothing here. clang has no
allocatable global register variable on x86-64, and no value is hot in every stage: `mop_count`, the most-touched
field (6.9 accesses per 1,000 instructions), lives in the lowering stages, and the expression cursors in
`wf_eval_expr` alone. Residency is per stage loop: the loop's frame holds the value in a register while the loop
runs, and a call inside the loop keeps it only if the callee's subtree leaves that register alone, which is what
`-enable-ipra`'s exact masks let clang see.

## The algorithm, and what running it gave

1. Census: a profile gives every call site's and function entry's executions; the binary gives each function's
   liveness, saves and writes, and the call graph. The cut needs nothing more, so any call-count profile will do;
   the stepped trace adds every value's loads and stores and the cause of each stack load, which steps 3 and 4 use.
2. Saves across calls: the per-register minimum cut above chooses, for each function, whether its saves stay at its
   entry or move to its callers' call sites. Round that to the conventions clang has (a function whose saves the cut
   mostly drops becomes `preserve_none`; the rest keep theirs) and build with `-mllvm -enable-ipra`, which gives each
   caller the exact set of registers a direct callee and everything below it write (vector and mask registers
   included).
3. Reloads with registers free: rank slots by executed traffic; these need the value's live range cut in the source
   (the allocator has the registers).
4. Engine fields: rank by accesses per entry of each loop's function; a field read often and written by nothing
   below the loop is cached in the loop's frame.
5. Verify by tracing the candidate on units the selection was not taken from: instructions by function, objects
   identical; keep what lowers the total, and revert where a caller loses more than its callees win.

Steps 1, 2 and 5 were run; steps 3 and 4 produced the tables above and no build. Executed instructions:

| Build | What differs from the baseline | `vfprintf.c` | `shell.c` | Pushes, `vfprintf.c` |
|---|---|---:|---:|---:|
| baseline | | 4,137,406 | 30,089,658 | 133,634 |
| `ipra` | `-mllvm -enable-ipra` and the trampoline's call made opaque | 4,110,637 (−0.65%) | 29,960,898 (−0.43%) | 129,320 |
| `none` | `ipra`, and `preserve_none` on the ten warm and hot section macros | 4,084,763 (−1.27%) | 29,774,550 (−1.05%) | 82,560 |
| `cut` | `ipra`, and `preserve_none` on the 197 functions the cut selects from `sqlite3.c`'s census | 4,081,010 (−1.36%) | 29,752,529 (−1.12%) | 79,565 |
| `cut-v1` | `ipra`, and `preserve_none` on 171 functions the analysis's first version selected from `shell.c` | 4,101,097 (−0.88%) | | 86,624 |
| `callees-most` | `ipra`, and `preserve_most` on `wf_eval_expr`'s seven C-convention callees | 4,124,190 (−0.32%) | | 134,998 |
| `most` | `ipra`, and `preserve_most` on the same ten macros | 4,265,322 (+3.09%) | 31,170,458 (+3.59%) | 215,758 |

`cut`'s list has 205 functions; the 8 left unmarked are the drivers' start and option functions, run once.
`cut-v1`'s list had 191, and 20 written `static __attribute__((noinline))` were missed by the marking script.
Modelled mispredicts differ by at most 0.9% between builds on `vfprintf.c` (25,799 to 26,021) and 0.3% on `shell.c`;
the predictor is indexed by address, so a different layout alone moves them that much.

What the runs say:

- `cut` is a better placement than the allocator's, and than `none`, on both units it was not selected from:
  −1.36% of instructions on `vfprintf.c` (`none` −1.27%) and −1.12% on `shell.c` (`none` −1.05%), with 40 to 42%
  fewer pushes than the baseline and the same objects. The margin over `none` is small (0.07 to 0.09% of
  instructions) and has the same sign on both. Against the baseline it reaches 1.12 to 1.36% where the cut's
  placement would remove 2.5 to 2.9%: the rounding to whole functions and the costs in the next point take the
  difference.
- Against `ipra`, the base all the selections share, the conventions alone remove 29,627 instructions on
  `vfprintf.c` with `cut` (winners −69,500, losers +39,873) and 25,874 with `none` (−73,016, +47,142); on `shell.c`,
  208,369 with `cut` (−476,013, +267,644) and 186,348 with `none` (−431,104, +244,756). The losers are the loop
  owners and their callers. Under `cut` on `vfprintf.c`: `wf_handle_directive` +6,116, `wf_pp_define_full_cold`
  +4,995, `wf_try_eval_if_flat` +3,025 (4,315 fewer pushes, more spills around calls to its now save-free
  callees), `wf_lower_tile` +2,954, `wf_register_define_ex` +2,847, `wf_lower_function_body_fast` +2,831. On
  `shell.c`: `wf_lower_function_body_fast` +70,141 (+71,974 under `none`), `wf_lex_tile_core` +23,752 (its loop's
  registers assigned differently: 31,555 more register-zeroing `xor`s, which Zen 5 drops at rename but still
  dispatches), `wf_stmt_local_decl_warm` +23,220 (it now saves registers its save-free callees no longer keep for
  it), `wf_handle_directive` +15,724. The cut charges a caller two instructions a call for each register it must
  protect; clang's spills around a call cost more where the value is reloaded at several uses (`wf_handle_directive`
  on `vfprintf.c`: 12,440 more stores and loads of 64-bit stack slots). `preserve_none` also passes arguments in `r12` to `r15` first, which costs register moves the cut
  does not count (`wf_pp_define_full_cold`: 3,790 more). Step 5's revert is for these.
- `-enable-ipra` alone has one loser of its own: `wf_try_eval_if_flat` +8,343, where clang loads three vector
  constants into registers (8,361 more loads) instead of folding them into the instructions that use them.
- In `none`, the functions entered often win (−575,640 instructions on `shell.c`) and the loop owners lose
  (+260,532; `wf_lower_function_body_fast` +70,161, `wf_eval_expr` +55,830), because everything below them now
  clobbers every register. `cut` draws the line elsewhere: like `none` it makes the fourteen functions of the hot
  front-end and back-end sections save-free (`wf_eval_expr` and five of its seven C-convention callees included), but it keeps the C convention on
  103 of the 206 warm and hot ones (90 of them in `.text.wf_warm_fe`) and makes 98 cold or unsectioned functions
  save-free.
- `-enable-ipra` miscompiles one thing in this tree: it takes the naked start trampoline `wf_cc_enter_glibc`, which
  runs all of glibc's start-up, to clobber nothing, and `strtod` then crashes. A call through a volatile pointer
  fixes it (`patches/ipra-trampoline.diff`). Any other naked or assembly function would need the same.
- Code size: the four hot back-end functions are 10,613 B in the baseline, 10,427 B with `ipra`, 10,923 B with `none`
  and 10,871 B with `cut` (+258 B, under #5217's 10.5 KB line only in `ipra`). `-enable-ipra` also changes the order
  functions are emitted in, and `.text.wf_hot_be` grows from 10,703 B to 14,191 B of mostly padding; a timed build
  has to restore the order. All text: 862,818 B, 854,045 B (`ipra`), 871,158 B (`none`), 868,644 B (`cut`).

## Experiment: the exchange rate between state instructions and cycles

Filed as [buster#5746](https://github.com/buster14a/buster/issues/5746).

The bound, #5687's design item 1 and every step of the algorithm rest on one unmeasured number: the cycles the 9700X
returns for a removed save, restore or reload. The builds above are an instrument for it: `none`, `ipra` and `most`
differ by 4.4 to 4.6% of executed instructions, all of them register saves, restores and reloads, with the same
objects and branches that differ only by layout. `cut` rides along as the candidate.

- Arms: today's build, `ipra`, `none`, `cut`, `most`, from one tree with one compile line (the attributes are the
  only difference), each at the three placements of #5237 with the function order restored. `wf_gates` on each
  first.
- Measure with `wf_bench --pair` (after-itself protocol, #5266) on `sqlite3.c`, `shell.c` and the musl batch: user
  cycles, instructions, mispredicts, L1I and Op-Cache misses. Take out each arm's mispredict difference at 30 cycles
  each, then fit cycles against instructions over `ipra`, `none` and `most`.
- Prediction: 0.21 to 0.27 cycles per instruction (one over 3.7 to 4.75). On `sqlite3.c`, taking `shell.c`'s
  instruction differences, that is about −0.15 M cycles for `none` against `ipra` (−0.35%) and +0.93 M for `most`
  (+2.3%): a span of about 1.1 M cycles, 2.6% of 41.1 M, six times the 0.4% that two copies of one build can differ
  by.
- Accept: the three arms are in the same order at all three placements, and the slope is at least 0.15 on two of the
  three inputs. Then the part of the pool this record can reach on `sqlite3.c` (what `cut` removed on the held-out
  units, 1.1 to 1.4%, about 1.2 M instructions; about 1.3 M of `wf_eval_expr`'s cursor traffic that is not across
  a call; `mop_count`'s 0.67 M: about 3 M) is worth at least 0.45 M cycles (1.1%), and the whole pool (14.2 M) at
  least 2.1 M (5%). Land `cut` with the
  trampoline fix and the function order restored if it holds its instructions on the 9700X, then step 3 on
  `wf_eval_expr`, then `mop_count`. The cursor share counted excludes loads across a call because there the two
  pools overlap: keeping a cursor in a register across a call needs the callee to preserve it, which is what the
  cut takes away.
- Abandon: a slope under 0.10 on two inputs, or arms out of order. State instructions then ride in front-end slack:
  the reachable 3 M are worth under 0.3 M cycles (0.7%), below what one A/B resolves, and the whole pool under 1.4 M
  plus its branch-resolution part (0.8 to 1.5%). Stop there, for this record's algorithm and #5687's item 1 alike.
  Between 0.10 and 0.15, time `cut` alone at five placements before deciding. If L1I or Op-Cache misses differ by
  more than 5% between arms the slope is confounded: repeat with the hot back-end functions left out of the
  attribute change before concluding either way.
- Cost: about a day. The patches are small (the macro change is 48 lines; `cut` adds the attribute to 197
  definitions and their declarations, by `mark.py`); a build option for the arms, the gates, and fifteen short lock
  holds (five builds, three placements), 20 to 25 minutes of the 9700X in all.

## Files

- `tools/`: `prep.py` (instruction table), `step.c` (tracer and model), `analyze.py` (totals and per-function
  table), `prov.py` (stack-load causes), `ipa.py` (liveness, saves, minimum cut, selection, occupancy; `ipa_v1.py`
  is the first version), `fields.py`, `levels.py`, `byfile.py`, `slots.py`, `mix.py`, `around.py`, `mark.py` (puts
  an attribute on named functions), the run scripts. One-off scripts for this record.
- `patches/`: the trampoline fix, the `none` build's macro change (`most` is the same with `preserve_most`), the
  function lists of `cut` and `cut-v1`.
- `results/`: per unit and build, the totals, per-function tables and analyses; `fn_file.tsv` and
  `engine_layout.txt` (gdb `ptype /o`).
- `SHA256SUMS`: the binaries, objects and raw censuses (the 113 MB censuses and the binaries are not committed;
  `reproduce.md` has the commands).
