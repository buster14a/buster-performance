# The tape path's generator: where the work stands (2026-11-29)

Written for whoever continues it. Everything here was measured or done in the session
https://claude.ai/code/session_01TiDLnsTA9nwKtJoVKBJnmE; nothing of it is running or queued any more.

## Head

Branch `tape-gen`, worktree `/home/user/wt-gen`, head **a77db8f7**, tree clean. It contains `tape-int` as of
b8bd142b (merge 9126bbde). The generator's files: `src/buster/compiler/c_tape_{x86,types,values,expr,cc,elf}.c`,
the test front `c_tape_scalar_front.c`. Nothing was pushed.

## This round's commits (cycles only), fused on the 9700X

`int/prof.sh NAME`: 31 compiles of sqlite3.c in a process, the `median-counters codegen` line; the generator's cycles
are that total times the generator's share of the profile by symbol prefix.

| build | commit | change | cycles | instructions | mispredicted | generator share | generator cycles |
|---|---|---|---|---|---|---|---|
| g1 | 9126bbde | the merge (baseline) | 77,469,279 | 207,129,754 | 861,396 | 45.51% | 35.26 M |
| g2 | 246f72f6 | `( ( void ) ( N ) ) ;` passed by one 64-bit compare of kinds | 76,943,077 | 203,545,763 | 859,267 | 45.18% | 34.76 M |
| g3 | 7fde5ad5 | a one-token specifier list without the list's loop | 76,886,736 | 201,240,576 | 853,881 | 45.21% | 34.76 M |
| g4 | a77db8f7 | tape_x_rm's five jumps gathered into one; tape_cc_class a select | 75,442,172 | 201,077,008 | 833,974 | 43.77% | 33.02 M |

Whole process (perf stat, 30 runs): g1 78.26 M cycles:u, 15.08 ms task-clock; g4 76.10 M cycles:u.
The round's aim was 22 M for the generator; it is at 33.0 M.
Run-to-run and code-placement differences are about 0.5 M cycles: g3's "nothing" and g4's 1.44 M each carry that much.

Before the round (correctness): 54b68a82 fixed five miscompiles and a compile that never ended, found by `t/*.c`
and `fuzz/`; 2ed7dffa removed three call-graph cycles.

## What bounds the generator, as measured

1. **A fit over seven builds of the generator alone** (gen harness, r4 sources 2ed7dffa, 716,158 tokens):
   cycles = 0.27 x instructions + 30 x mispredicted branches, within about 1.5 M for each.

   | build | instructions | mispredicted | cycles |
   |---|---|---|---|
   | -O3 (r4) | 80.03 M | 460 K | 34.99 M |
   | -O2 | 80.49 M | 456 K | 35.16 M |
   | -O1 | 83.84 M | 452 K | 35.56 M |
   | -Os | 84.79 M | 459 K | 36.05 M |
   | -Oz | 103.71 M | 448 K | 41.31 M |
   | -O3, inline-threshold 100 | 80.31 M | 456 K | 34.92 M |
   | -O3 with a profile of this stream (PGO) | 69.00 M | 487-494 K | 34.5-35.0 M |

   So about 21 M of the 35 M is instructions at an IPC near 3.75 and about 14 M is mispredictions at about 30 cycles
   each. Reaching 22 M needs both: for instance 112 to 70 instructions a token and 0.64 to 0.40 misses a token.
2. **Top-down for the generator's samples in the fused run** (`gen/results/diag-g1.txt`; sampled counts are 16% under
   the true ones, the ratios hold): of its dispatch slots (8 a cycle) 54% had no op from the front end
   (`de_no_dispatch_per_slot.no_ops_from_frontend` 130.9 M of 8 x 30.29 M), 25% retired (`ex_ret_ops` 60.5 M), 4.8%
   were back-end stalls (11.6 M), the rest bad speculation. `de_op_queue_empty` 11.2 M cycles of 30.3 M.
3. **It is not the data side**: fills from L2 or beyond 152 K a compile (14 K from L3), L1 dTLB misses 34 K (1.9 K
   miss the L2 TLB too), store-forwarding failures (`ls_bad_status2.stli_other`) 218 K, ROB-full and load-queue stall
   cycles 0.5 K and 7.8 K. Loads 25.5 M, stores 13.4 M, forwarded loads (`ls_stlf`) 6.2 M.
4. **It is not instruction-cache fills as such**: -Oz halves `ic_cache_fill_l2` for the whole gen-alone process
   (1,132 K to 563 K) and runs slower by its extra instructions; PGO raises them (1,741 K) and is no faster for its
   14% fewer instructions. In the fused run the generator's samples carry 1.06 M L1I fills from L2, 4.64 M op-cache
   misses, 12.4 M of 94.5 M ops from the decoder, 122 K L2-BTB corrections, 7.5 K decode redirects.
5. **Mispredictions** in the generator's samples, fused: 405.5 K sampled (about 480 K true), 177.7 K of them indirect
   (tape_cc_expr 50 K, tape_cc_function 20 K, tape_cc_call 13 K, tape_cc_reduce 10 K, tape_cc_binary 8 K).
6. The executed code (callgrind, `sim.sh`): 1,707 distinct 64-byte lines; 95% of the instructions in 503 lines
   (32 KB), 99% in 827 (53 KB).

## Mispredictions by line (the top 20 of the generator alone, r4)

`gen/results/r4-miss.data`, a compile's count, line numbers of **2ed7dffa**. The top 100 lines hold 243 K of 460 K:
the rest is flat.

| a compile | line | what is there |
|---|---|---|
| 16,880 | c_tape_expr.c:2498 | the operand state's pair dispatch (`switch`, a `jmp *`) |
| 13,742 | c_tape_types.c:0 | inlined declaration code without a line |
| 13,682 | c_tape_expr.c:2453 | the first instruction of the dispatch's targets (tape_expr_push_ident) |
| 11,149 + 3,814 + 2,078 | c_tape_types.c:85 | tape_cc_peek inlined at the statement and declaration dispatches |
| 5,922 + 3,642 + 1,735 | c_tape_expr.c:0 | no line |
| 5,206 | c_tape_expr.c:1618 | `while (cc->otop->prec != 0)` at a closing parenthesis |
| 5,125 | c_tape_x86.c:627 | the emitter (fixed by a77db8f7, with :676, :621, :628, :626, :620, :629, :631: 20 K together) |
| 5,095 | c_tape_expr.c:2467 | the dispatch's target for a constant (tape_expr_push_int) |
| 4,782 | c_tape_cc.c:1947 | the statement loop's `switch (kind)` |
| 4,641 | c_tape_types.c:151 | tape_cc_class (fixed by a77db8f7) |
| 4,136 + 1,473 | c_tape_values.c:262, :261 | `switch (v->kind)` |
| 3,612 + 1,594 | c_tape_types.c:419, :424 | the member table's probe |
| 3,178 | c_tape_types.c:842 | tape_cc_spec_token's switch (mostly passed by since 7fde5ad5) |
| 3,117 | c_tape_expr.c:2459 | whether a name's binding is pushed as it is |
| 2,946 + 2,623 + 1,594 | c_tape_expr.c:1339, :1337, :1336 | tape_cc_reduce's `switch (op.kind)` |
| 2,865 | c_tape_expr.c:2807 | the expression loop's end |
| 2,784 | c_tape_cc.c:1976 | an `if`'s condition |
| 2,653 | c_tape_expr.c:162 | tape_cc_push_op |
| 2,502 | c_tape_expr.c:2671 | the operator state's `switch (k0)` |
| 2,169 + 2,018 | c_tape_cc.c:1435, :1432 | tape_cc_statement_end's loop over the controls that close |

## Tried, gave nothing

- Optimization levels, inline thresholds, -fsplit-machine-functions, a profile-guided build (the table above).
- A local carrying rbp as its register so that the emitter has one path (r2 against r3: the same cycles, 1.3 M more
  instructions).
- 7fde5ad5 (the one-token specifier list): tape_cc_spec_type left the profile and tape_cc_spec_token halved, 2.2% of
  the samples, and the total didn't move; kept for its 2.3 M instructions and 5.4 K mispredictions.
- The instruction-cache hypothesis (see 4 above). Making tape_x_rr, tape_x_rb and tape_x_rm noinline: 8% fewer
  simulated L1I misses for 3% more instructions; by the fit that loses; not measured on the 9700X, not committed.
- The front's window, tried only as an experiment on a copy (`int/src-g1w`, 16,384 tokens for
  BUSTER_FRONT_WINDOW_TOKENS's 1,024): fused 77.47 M to 76.71 M cycles. It is the front's constant, not changed here.

## Next, by size

1. **Instructions a token (about 21 M cycles today).** Per callgrind on the stream (79 M): tape_cc_expr's own 15.0 M;
   tape_x_rm 9.5 M (about 45 instructions for each of 190 K emitted instructions: precompute a local's ModRM and
   displacement bytes at its binding); tape_cc_function 7.6 M; tape_cc_call 5.4 M with tape_cc_load_into 1.8 M;
   declarations 4.8 M, declarators 4.1 M + 3.2 M. The largest single cut I see: file-scope prototypes are 104,640 of
   the 716,157 tokens and most are never called; copying a prototype's tokens aside by name and reading them at the
   first use would remove most of 8 M instructions and their mispredictions. Keeping `vtop`, `otop` and the code
   cursor in registers inside tape_cc_expr is the other.
2. **Mispredictions (about 14 M cycles).** What paid was gathering conditions that follow no pattern into one test
   (a77db8f7: 20 K fewer). The same shape remains at `switch (v->kind)` in c_tape_values.c (tape_cc_to_reg,
   tape_cc_decay, tape_cc_load_into), tape_cc_reduce's `switch (op.kind)`, the reduce-until loops at `)`, `,`, `?`,
   tape_cc_statement_end's loop, the member table's probe (a sparser table). For the dispatches themselves: compute the
   next dispatch's index at the start of a case, so that a mispredicted `jmp *` resolves a load chain sooner.
3. **Statement shapes** beyond the assert (the coordinator's census: 25 shapes are 24% of the tokens). The assert's
   6.8% of tokens was 1.4% of the cycles, because such statements are already predicted: expect the same of the other
   common shapes unless a shape's handler also removes the helpers' instructions.

## Gates and harnesses

On this machine, scratch directory `/home/user/work/gen/` (the harness `gen_main.c` includes the generator with the
scalar front; `gen_main_cg.c` is the same without AVX-512 for valgrind):

```bash
/home/user/work/gen/gates.sh
```

runs all of these and prints one line each; they can be run alone:

```bash
cd /home/user/work/int && clang -O1 -g -march=native -I/home/user/wt-gen/src -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror tt_main.c /home/user/wt-gen/src/buster/compiler/c_tape.c -o tt-gen && ./tt-gen
```

```bash
clang -O1 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -I/home/user/wt-gen/src -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror -c /home/user/wt-gen/src/buster/compiler/c_tape.c -o /dev/null
```

```bash
cd /home/user/work/gen && ./build.sh release && ./build.sh debug
```

```bash
cd /home/user/work/gen && ./ttest.sh ./gen-release
```

```bash
cd /home/user/work/gen && ./ctest.sh ./gen-release
```

```bash
cd /home/user/work/gen && ./sqtest.sh bench ./gen-release && ./sqtest.sh shell ./gen-release
```

```bash
cd /home/user/work/gen/fuzz && ./run.sh 1 500
```

- `ttest.sh`: `t/t1.c` to `t/t6.c` against clang -O0 (t4, t5, t6 are written by scripts: records of 1 to 24 bytes by
  value, every integer conversion, the conditional operator between every two types).
- `ctest.sh [GEN] [WINDOW]`: c-testsuite single-exec; expect `total 220 pass 212 bail 8 link 0 run 0`.
- `sqtest.sh bench|shell [GEN] [WINDOW]`: sqlite3.c by the generator, linked with a clang-built shell, the
  repository's four scripts compared byte for byte with an all-clang shell.
- Tiny windows: `./gen-release sq-bench/sqlite3.i -o X.o --window N` for N in 1, 7, 100 must equal
  `sq-bench/sqlite3-tape.o` (gates.sh does it).
- `callgraph.py FILE.ll` on IR captured with `-O3 -Xclang -disable-llvm-passes -S -emit-llvm`: expect `cycles []`.
- `fuzz/run.sh FIRST COUNT [GEN] [small]`: random programs without undefined behaviour (screened by the sanitizer)
  against clang -O0 -fwrapv; `fuzz/reduce.py FILE.c` reduces one that differs. Seeds 1 to 1000 were all the same
  at 54b68a82.
- `sim.sh [TAG]`: the generator's instructions, simulated L1I misses and executed-code footprint under valgrind
  (`footprint.py`). `cg.sh`'s "generator instructions" line is stale since 2ed7dffa (function bodies are no longer
  under tape_cc_declaration): use sim.sh's.
- `BAIL_CONTEXT=1 ./gen-debug FILE.i -o X.o` prints the tokens around a bail; `TABLE_SIZES=1` the tables' sizes.

On benchpress (`tailscale ssh david@benchpress`), `~/buster-fast-bench/3743-claude/gen/` is this work's, and the
integration's fused harness is in `~/buster-fast-bench/3743-claude/int/`. Every run goes through `gen/lock.sh NAME
COMMAND...` (the shared lock, owner `claude-3743-gen`), one run a hold. From this machine:

```bash
cd /home/user/work/gen/bp && ./gpush.sh NAME
```

copies the worktree's tape sources to `int/src-NAME`, and there `gen/fused.sh NAME` builds `int/bin/tape-NAME`
(`int/mk.sh`) and writes `gen/results/fused-NAME.log` (`int/prof.sh`), then `gen/results/fused-NAME.done`.
`./gpush.sh NAME diag` also runs `gen/diag.sh NAME`: five perf records of six events each, split by stage and by
function into `gen/results/diag-NAME.txt`. Other scripts there: `fe.sh` (front-end events of the gen-alone
binaries), `flags.sh`, `flags2.sh` (optimization levels), `run.sh TAG` (gen-alone counters and profiles, results
`rN-*`), `pgo.sh`. `miss.sh` is broken: its awk reads the wrong column of perf's report and wrote nothing useful
(`miss-g4.txt`); r4's by-line data came from `perf report --sort symbol,srcline -n` on `results/r4-miss.data`.
`gen/src` and `gen/gen_main.c` there hold the 2ed7dffa sources (the gen-alone experiments); the fused harness is the
measure.

## Not to get wrong

- Edit and commit only in `/home/user/wt-gen` (sign-off is enabled there; messages end with the Co-Authored-By and
  Claude-Session trailers, the hook adds the sign-off last). Don't edit the front's files, `c_tape.c` or
  `c_tape_test.c`.
- **The object must not depend on the window.** A look past the current token goes through `tape_cc_peek(cc, n)`
  (it refills) before `cc->data[cc->pos + n]` is read, in a statement of its own (an argument list evaluated a
  refill and a read in no order once); or it reads the kinds' 64 bytes of TAPE_END padding and falls back to a path
  that gives the same bytes (246f72f6 does this).
- **Code that isn't kept** (`cc->dead`: a constant condition's other arm, sizeof's operand): a spill there only lends
  the registers and leaves the value as it was. A loop that waits for a spill to change a value never ends there
  (tape_cc_call's placement did).
- A FLAGS value (a comparison with jumps waiting) is made a register before any other code is emitted.
- A register holding a narrow type is extended as that type, or carries BUSTER_TAPE_VALUE_DIRTY; every conversion
  between narrow types must keep that (54b68a82's two fixes).
- A conditional's type is the two arms' common type whatever the condition; constants of mixed signedness are
  folded at the common type (tape_const_binary).
- No recursion: the repository's check reads IR without any pass, so a bounded cycle counts.
- Judge a change by fused cycles, not by instructions or by a function's share of the profile; under about 0.5 M
  a difference needs several placements. perf's sample rate limit there is 63,300 a second: with six events in a
  record keep the total under it (diag.sh's periods do).
- Open, known: an operand is read after a later call in the same expression (`g - f()` where f writes g; clang
  reads it before; C leaves it unspecified); some invalid programs compile; a NaN's sign differs from clang's where
  clang forms a fused multiply-add; eight c-testsuite tests bail (compound literals, statement expressions, a VLA,
  long double, a wide multibyte literal in the scalar front); unreferenced static functions are emitted.
