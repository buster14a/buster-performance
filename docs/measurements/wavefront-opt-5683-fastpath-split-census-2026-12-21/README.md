# Fastpath split census: a frameless call-free half plus a tail-called rest (buster#5683)

Census for [buster14a/buster#5683](https://github.com/buster14a/buster/issues/5683) (part of #5520, `M2` Sweep 3
frames): would splitting a function into a frameless half that calls nothing and a tail-called rest (Forge's
`fastpath`) pay, beyond what #1625 measured for shrink-wrapping? Nothing in the compiler was built. 2026-12-21.

## Verdict: go, narrowly, and not with Forge's cost rule

The go threshold was posted on the issue before anything was measured
([comment](https://github.com/buster14a/buster/issues/5683#issuecomment-7912051596)). It required the geomean of the
dynamic lower bound over #5521's Suite 1 to be at least 1.0% of executed instructions on both builds.

| Geomean over Suite 1, % of all instructions | Wavefront `-O0` | clang `-O2` |
| --- | ---: | ---: |
| **Lower bound, any split (the pre-registered metric)** | **2.794%** | **1.003%** |
| ... only splits within Forge's cost rule (shared + 3 x entered <= 8) | 0.465% | 0.091% |
| ... cost <= 32 | 2.354% | 0.164% |
| ... cost <= 128 | 2.727% | 0.942% |
| Upper bound (every frame op of functions with a call-free path) | 4.662% | 1.881% |

1. **The pre-registered criterion is met, but only just on clang `-O2`.** Wavefront `-O0` clears it by a wide
   margin. clang `-O2` clears it by 0.003 points, and only because one of the six benchmarks (`arithmetic.lua`,
   0.001%) pulls its geomean down; the other five are 1.96% to 5.71%. The criterion was fixed before measuring, so
   the verdict is **go**.
2. **Forge's split with its cost rule is not where the gain is.** The cost rule allows at most 8 duplicated
   instructions. Under it the clang `-O2` bound falls to 0.09%. The hot functions are those whose rare call
   rejoins the fast path, so their split would duplicate the rest of the fast path:
   - `luaD_precall`, the function #1625 named: cost 81 on machine code;
   - `singlematch`: 29;
   - `lua_geti` and `lua_seti`: 27 and 34;
   - `luaD_poscall` and `luaD_pretailcall`: 122 and 93.
3. **The removed ops cost real cycles on Zen 5 (9700X probe below).** Splitting `luaD_precall` by hand in Lua's
   source removed 6.52% of `calls.lua`'s instructions and 4.47% of its cycles (95% CI 3.89% to 4.96%). That is 16
   instructions and 2.35 cycles per call. Forge saw no change in cycles; on this hot path the 7 pushes and 7 pops
   are not free.
4. **Frame pointer (part 3): the call-free half may go frameless before `M4`.** The ceiling is therefore not only the
   callee-saved pushes and pops; see [below](#part-3-the-frame-pointer-question).

**What the go means for #5520.** Removing frame ops from call-free invocations is worth an `M2` Sweep 3
implementation issue, placed after `M3`'s inlining, as the issue assumed. That issue should compare two ways of
doing it, measured on Suite 1 cycles:
- **(a)** Forge's split with a cost limit large enough for the hot cases (they cost 27 to 122);
- **(b)** no duplication at all: values whose only crossing call is on a rare path get caller-saved registers, are
  saved around that call, and the frame (pushes, `rsp`) sinks into that path. This is shrink-wrapping without
  #1625's entry-run limit: registers used in the entry run are no longer callee-saved, so they no longer force a
  save at entry.

## Part 1: dynamic ceiling (callgrind)

**Programs.** #5521's Suite 1, built with the compile lines of `tools/wavefront/wf_opt_bench.c` (`scripts/build.sh`):
- `speedtest1`, `--testset mix1` with the M0 command line, WAL on `/dev/shm`; verify hash
  `1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739`, as in M0;
- Lua 5.4.8's 33 units in alphabetical link order, running the five scripts of `tests/wavefront/lua`. The outputs
  are byte-equal across builds.

**Builds.**
- Wavefront `-O0` (`buster-wf-cc` at buster `52cba961`).
- clang `-O2 -march=x86-64`: the stand-in for code after inlining, with shrink-wrapping already applied.

**Profiles.** callgrind 3.22 with `--dump-instr=yes`, which gives an exact execution count per instruction
(`scripts/run.sh`).

**Analysis.** `scripts/analyze_dyn.py` maps the counts onto `objdump -d` of each executable.
- **Frame ops:** any push or pop of a register, `mov rbp,rsp`, `sub`/`add rsp,imm`, `lea rsp,[..]`, `leave`, and
  Wavefront `-O0`'s callee-saved restores (`mov rbx|r12..r15,[rbp-N]` just before `leave`). Not `ret`, which the
  kept half keeps.
- **Per function:**
  - `E`: invocations that ran the frame setup;
  - `C`: executed `call` instructions;
  - `F`: frame ops per such invocation.
- **Lower bound:** `max(0, E - C) x F`, summed over the functions that contain a call (leaves need no split;
  their frames are shown apart).
- **Upper bound:** every executed frame op of the functions with a static entry-to-exit path that passes no call.
- **Cost rule on machine code (`split_cost`):**
  - kept half: the instructions on call-free entry-to-exit paths that pass no indirect `jmp` and no `lea` of a stack
    slot;
  - entered: the successors of the kept half outside it;
  - shared: the kept instructions reachable from those, frame ops not counted.

  On the Wavefront `-O0` builds, where IR and machine functions are one to one, the IR's own verdicts
  (`out/dynamic/join_ir.tsv`) agree to within 0.3 points per benchmark.

`out/dynamic/summary.tsv`, as % of all instructions callgrind counted in the process. The first two value columns
are frame ops; the rest are split bounds.

| Build | Benchmark | Frame ops, all | Frame ops, functions with a call | Upper | **Lower** | Lower, cost <= 8 | Lower, keep `rbp` |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| wf `-O0` | speedtest1 | 11.38 | 8.39 | 5.07 | **2.64** | 1.62 | 2.09 |
| wf `-O0` | arithmetic | 4.82 | 4.82 | 4.79 | **3.51** | 3.51 | 2.87 |
| wf `-O0` | calls | 4.70 | 4.70 | 2.15 | **2.15** | 0.00 | 1.76 |
| wf `-O0` | closures | 15.24 | 12.29 | 5.97 | **2.89** | 0.69 | 2.37 |
| wf `-O0` | strings | 16.88 | 15.63 | 9.63 | **3.47** | 1.64 | 2.75 |
| wf `-O0` | tables | 15.28 | 11.01 | 3.42 | **2.38** | 1.57 | 1.99 |
| clang `-O2` | speedtest1 | 7.52 | 7.27 | 5.39 | **1.96** | 0.76 | 1.96 |
| clang `-O2` | arithmetic | 0.01 | 0.01 | 0.00 | **0.00** | 0.00 | 0.00 |
| clang `-O2` | calls | 5.72 | 5.72 | 5.71 | **5.71** | 0.00 | 5.71 |
| clang `-O2` | closures | 11.52 | 11.52 | 6.48 | **3.37** | 0.72 | 3.37 |
| clang `-O2` | strings | 14.71 | 14.67 | 11.78 | **5.46** | 1.13 | 5.46 |
| clang `-O2` | tables | 9.89 | 9.89 | 6.28 | **4.95** | 0.45 | 4.95 |

**Where the clang `-O2` bound comes from** (share of all instructions; machine cost in brackets):

| Benchmark | Functions |
| --- | --- |
| calls | `luaD_precall` 5.71% (81) |
| strings | `singlematch` 3.74% (29), `prepbuffsize` 1.08% (4) |
| tables | `luaD_precall` 1.92% (81), `lua_geti` 1.20% (27), `luaV_execute` 0.75% (no kept half without its dispatch jump), `lua_seti` 0.53% (34), `lua_settop` 0.44% (5) |
| closures | `luaD_poscall` 0.89% (122), `luaD_precall` 0.83% (81), `luaD_pretailcall` 0.75% (93), `mainpositionTV` 0.43% (3) |
| speedtest1 | spread out: `yy_reduce` 0.27% (3), `sqlite3BtreeNext` 0.19% (9), `sqlite3VdbeRecordCompareWithSkip` 0.15% (385); 74 of 221 contributing functions pass the cost rule |

**What the bounds include and leave out.**
- **Wavefront `-O0` overstates the optimizing path.** It inlines nothing, and every frame saves `4 + 2k` ops.
  `arithmetic.lua`'s 3.5% there is `luaV_mod` and `luaV_idiv`, which clang `-O2` already shrink-wraps (0.00%).
- **The lower bound counts splits of any size, and only the ops removed.** A split also adds a jump and argument
  moves on the invocations that take the rest. Forge reported these as a loss when the rest is the common way.
- **The Lua profiles are single runs, and Lua's runs are not identical.** Lua seeds its string hash from an address
  and the time, so a run's instruction count varies: `closures.lua` read 1,120 M and 1,131 M instructions in two
  callgrind runs of the same executable. The 9700X probe takes medians over rounds for this reason.

## Part 2: static candidates (`WFIRBIN1`)

`scripts/split_static.c` reads `WFIRBIN1` dumps (`scripts/dumps.sh`, with the flags of the #5692 record) and makes
one backward bitset pass per function, then two forward passes:
- **Frame need:** a block needs a frame if it holds a call (`wf_ir_inst_is_nonleaf_call`: calls, helpers, inline
  asm, i128 division), a `va_*` op, or a value operand that is an `ALLOCA` (a stack slot's address). The strict mode
  also counts `memcpy`/`memmove`/`memset`, as Forge does.
- **Kept half:** the blocks from which a frameless `RET` can be reached through frameless blocks, restricted to
  those reachable from the entry.
- **Cost:** the non-phi instructions of kept blocks reachable from the entered blocks, plus 3 per entered block.
- **Cold blocks:** a dump marks no block cold, so none was treated as cold.

| Dump (strict) | Functions | With a call | Frameless entry-to-return path | Passing cost <= 8 | Entered blocks: 1 / 2 / 3 / 4+ |
| --- | ---: | ---: | ---: | ---: | --- |
| `sqlite3.wfir` | 2,544 | 2,088 | 801 (38%) | 509 (24%) | 581 / 125 / 43 / 52 |
| `lvm.wfir` | 32 | 30 | 15 | 13 | 10 / 3 / 0 / 2 |
| `raddbg.wfir` | 3,359 | 2,458 | 297 (12%) | 106 (4%) | 203 / 24 / 15 / 55 |
| Lua's 33 units | 1,092 | 973 | 194 (20%) | 102 (10%) | 136 / 27 / 8 / 23 |

The lenient mode (memory ops inline, inline asm frameless) adds one to four candidates per dump
(`out/static/*_lenient.txt`).

**Pre-inlining IR hides the hottest case.** Before inlining, `luaD_precall` is not a candidate: its Lua path calls
`prepCallInfo` first, and `prepCallInfo` itself costs 19. After clang's inlining it is the single largest
contributor. This is why the go is conditional on `M3`'s inlining coming first.

**Dump provenance.**
- `sqlite3.wfir` has the 2,544 functions and 282,115 IR rows of the #5692 record.
- `raddbg.wfir` comes from `wf_opt_b1_test` at `c177a7a8` (just before #5562, which now refuses the `_Complex` in
  clang 23's fp16 intrinsic headers), with this container's system headers and `--no-verify`. One call-signature
  mismatch (`str8_cstring_capped`) fails verification under these headers, and 57 functions are refused. Its
  3,359 functions and 87,550 blocks match the #5692 record's frozen-header dump.
- `wf_opt_b1_test` was built with `-march=native`: the container's Intel CPU stops the `znver5` build with SIGILL.

## Part 3: the frame-pointer question

#5520 and #5525 keep `%rbp` frames in optimized code until `M4`'s `.eh_frame`. Since #5615, Wavefront `-O0` objects
already carry an FDE per function, for call-site unwinding only.

**A call-free half may go frameless before `M4`**, because it is a leaf:
- **Call-site unwinding never meets it.** C++ exceptions and `backtrace()` unwind through frames that are suspended
  in a call. A function that calls nothing is never such a frame, so it needs no FDE and no `%rbp` frame. With
  `.eh_frame` it would get the CIE's default rule (CFA = `rsp+8`) at no cost.
- **The frame-pointer chain stays intact.** The kept half never writes `%rbp`, so the chain through its caller is
  unchanged.
- **The tail-called rest is an ordinary frame.** `f.slow` is entered by `jmp` with the caller's return address on
  top. It sets up the usual template frame and FDE, and `f` drops out of backtraces as any tail call does.
- **Only asynchronous unwinders lose.** A frame-pointer profiler (`perf --call-graph fp`) or a signal-time backtrace
  sampled inside the kept half skips the caller's frame. That is the same trade as GCC's and clang's
  `-momit-leaf-frame-pointer`.

So the ceiling is all the frame ops, not only the callee-saved pushes and pops. Under the strict reading, where the
kept half keeps `push rbp; mov rbp,rsp; ...; leave`, the Wavefront `-O0` lower bound drops from 2.79% to 2.27%
("keep `rbp`" column). clang `-O2` has no `rbp` frames, so its bound is unchanged.

## 9700X probe: do these ops cost cycles?

**The arms.** `scripts/lua-precall-split.patch` splits `luaD_precall` by hand in Lua 5.4.8's `ldo.c`:
- the Lua-function path that needs neither a new `CallInfo` nor a larger stack stays in `luaD_precall`;
- everything else tail-calls the original body, now `precall_slow` (noinline).

clang `-O2` compiles the kept half as a leaf with no push, `sub rsp` or spill, and tail `jmp`s to `precall_slow`.
Outputs are byte-equal to base on all five scripts.

**The runs.** `scripts/probe_build.sh` links base and split in three orders, as code-placement variants, plus a
second copy of base as an A/A control. `scripts/probe_run.sh` ran in two holds of `exclusive.sh` on benchpress, with
no busy processes listed:
- runs interleaved, arm order rotated each round;
- CPU 2, `perf stat -e cycles:u,instructions:u`, every exit status 0.

`scripts/probe_stats.py` gives medians of paired ratios with 95% bootstrap intervals (`out/probe-9700x/`). 31 rounds
(the 11-round replicate agrees):

| Script | Split instructions | Split cycles, 3 orders pooled [95% CI] | Per order (alpha / reverse / shuffled) | A/A cycles, pooled |
| --- | ---: | ---: | --- | ---: |
| calls | -6.52% | **-4.47%** [-4.96, -3.89] | -1.05 / -5.07 / -5.12 | +0.08% |
| tables | -1.93% | -0.28% [-0.43, -0.03] | +0.49 / -0.70 / -0.30 | +0.43% |
| closures | -0.86% | +0.43% [-0.07, +0.75] | -0.25 / -0.19 / +1.54 | -0.10% |
| arithmetic (control) | 0.00% | +0.22% [+0.08, +0.43] | +1.94 / +0.01 / +0.02 | +0.01% |

- **Placement alone moves ±2%.** The A/A copy of base reads +2.42% on `tables` in the shuffled order, and did so in
  both replicates. `arithmetic` reads +1.94% in alphabetical order with identical instructions.
- **`calls.lua`'s gain is larger than that.** -4.5% pooled, -5.1% in two orders, -1.0% in the third.
- **`tables` and `closures` barely move.** The precall share is smaller there (1.9% and 0.8% of instructions).

## Files

- `scripts/`: every script named above; build and run commands are in each script's header.
- `out/dynamic/`: per-profile analyses, with the top functions and a `row` line for every contributing function;
  `summary.tsv`; `join_ir.tsv`.
- `out/static/`: `split_static` output per dump and mode, with a `CAND` line per candidate; the dump logs.
- `out/probe-9700x/`: raw `probe-r11.tsv` and `probe-r31.tsv`, the runs' logs, and the ratio tables.
- `meta/env.txt`: tool and input versions, and SHA-256 of the executables. The callgrind profiles and `WFIRBIN1`
  dumps are not kept (0.3 to 39 MB each); the scripts remake them.
