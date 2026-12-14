# Wavefront body stage: can statement shapes be remembered, sorted or dispatched? (buster#4961, 2026-12-14)

The owner asked what it would take to bring `wavefront-engine` to 5 to 10 GB/s on one Zen 5 thread, and to try
redesigns on the 9700X. This record covers the body stage (`FUNC_BODY`, half of `sqlite3.c`'s compile):
[claim](https://github.com/buster14a/buster/issues/4961#issuecomment-7704758814). Five ideas were measured; none
landed. The numbers say why, and what a faster body would have to be.

- **Host:** `benchpress`, AMD Ryzen 7 9700X, Linux 6.18.50-2-lts, CPU 2, every run under `exclusive.sh`.
- **Toolchain:** clang 23.1.4, `-O3 -g -march=znver5 -fno-strict-aliasing` (`scripts/build.sh`).
- **Base:** `wavefront-engine` at `05b17d7e847c837cc717873a853509b14d57e257`; the counter runs of experiment 5
  (`9700x/sort-keys/`) at `ff439ad1f`, after #5113.
- **Instrumentation:** `patch/experiments-on-05b17d7e8.patch` (three census headers, their hooks, and the flat path of
  experiment 3) and `patch/experiments-on-ff439ad1f.patch` (the same with the sorted-order census's pass selection,
  second sort key and in-pass counters). Every census build wrote the same `sqlite3.o` as its base (`cmp.txt` files).
- **Ticks** are TSC ticks (3.8 GHz; the counter steps by 38, so one unit's time is quantized to 10 ns and only sums
  and medians over many units mean anything). A core cycle at 5.5 GHz is 0.69 ticks.
- **A unit** is one iteration of the statement loop (`wf_lower_function_body_impl`) at depth 1: an expression
  statement, an `if` or `while` head, a `return`, a declaration, a `}`.

## The baseline, per token

`sqlite3.c` at the base (`9700x/ab-base-flat1/stages_base.txt`): 49.81 M cycles, 106.4 M instructions and 753 K
mispredicts for 681,548 tokens. The body stage is 25.60 M cycles, 44.47 M instructions and 450 K mispredicts for
549,647 body tokens in 74,243 units.

| | cycles a token | instructions a token | mispredicts a token |
|---|---:|---:|---:|
| `sqlite3.c`, whole compile | 73.1 | 156 | 1.10 |
| `sqlite3.c`, body stage | 46.6 | 80.9 | 0.82 |
| synthetic file sorted by shape, whole compile (experiment 4) | 16.1 | 83.8 | 0.054 |
| synthetic file sorted by shape, body stage | 9.7 | 52.7 | 0.044 |

The engine's own code runs at an IPC of 5.2 to 5.4 when its input is predictable. On real code it runs at 1.7 to 2.1.

## Results

| # | idea | measured | verdict |
|---|---|---|---|
| 1 | Remember each unit's micro-ops by its shape and replay them | 19.5 to 21.2% of body ticks repeat an exact key with the same micro-ops; 29 to 36% with coarser keys; 39.5% with expression slices as a second level | refuted as a redesign: under half |
| 2 | Bound: run each unit twice in a row | the second run costs 0.52 of the first | the misprediction tax on the body is about half |
| 3 | A straight-line path for flat expressions inside `wf_lower_expr_complex` | body +0.39 M cycles, +0.44 M instructions, +5.4 K mispredicts; cold 0.7 to 1.6% slower | refuted |
| 4 | Lower same-shaped units together (synthetic file) | sorted 3.89 M, grouped 4.43 M, shuffled 6.75 M body cycles on identical instruction counts | ordering alone is worth 1.74x when shapes repeat |
| 5 | Lower same-shaped units together (real units) | by counters, sorted costs 0.85 to 0.89 of source order in cycles and 0.78 to 0.84 in mispredicts, on the 24 to 61% of unit ticks that can move | refuted as a big lever: real shapes are too diverse (tracked in buster#5132) |
| 6 | Make mispredicts cheaper by resolving branches sooner | 25.6 cycles with the condition in a register, about 5 more for each dependent L1 load | the engine's 28 to 35 is near the floor |

### 1. Remembering units by shape (`9700x/census1/memo_sqlite.txt`, `9700x/memo2/`, `9700x/rad-lua/`)

The census keys every unit by its token kinds, each identifier's binding class (register or frame, type, symbol
kind; the full function binding), each member's identity and each literal's value, plus the context the unit's
lowering reads. A unit counts as **seen** when its key occurred before, and **pure** when the micro-ops then agree
once frame displacements, symbol indices and labels are replaced by what explains them and the same state changed.

| input | units | seen, ticks | pure, ticks | K2 | K4 | K5 | unit K2 plus slices |
|---|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3.c` | 74,243 | 23.1% | 19.6% | 29.4% | 34.6% | 36.3% | 39.5% |
| `shell.c` | 16,858 | 16.7% | 13.8% | 20.1% | | 34.1% | 25.4% |
| RAD `raddbg_main.c` | 136,803 | 22.5% | 16.4% | 39.0% | 58.3% | 59.7% | 44.0% |
| Lua, 33 units in one process | 16,463 | 17.5% | 14.2% | 24.7% | 28.7% | 30.0% | 35.6% |

- The rows are one build of the census (`9700x/memo2/`, `9700x/rad-lua/`). The earlier build without the slice level
  read 25.0% seen and 21.2% pure on `sqlite3.c` (`9700x/census1/memo_sqlite.txt`); its per-class and per-length
  shares are the ones quoted below.
- K2 drops member identities and struct ids from the key, K4 also literal values, K5 keeps only kinds, storage class
  and size. These are upper bounds: a real key needs member types and holes that a second run would have to prove.
- "Unit K2 plus slices" adds, inside units that miss, every call of `wf_lower_expr_short`, `wf_lower_expr_complex`,
  `wf_emit_call_expr`, `wf_emit_branch_clause` and `wf_emit_branch_if_false` whose coarse key (with destination
  register and live set) was seen, counted once at the outermost seen slice.
- By length, exact repeats hold 66% of the ticks of 3-to-4-token units, 33% at 5 to 8, 16% at 9 to 16 and under 5%
  above 16 tokens. Units over 8 tokens hold two thirds of the ticks.
- The trivial classes (`}`, `;`, `{`, `break`, no-op casts) repeat almost always, but a memo cannot serve them
  cheaper than the loop does, and declarations change bindings. Expression statements, conditions, loop heads and
  returns alone repeat with the same micro-ops for 12% of body ticks.
- A sighting is not a saving, since every unit of the memoized classes pays for its key. As an estimate: 12% of
  25.6 M cycles served at 85% saved is 2.6 M, and about 45,000 keys at 40 cycles are 1.8 M, so exact keys net about
  1 M (2% of the compile). Coarse keys with holes proven by a second, perturbed run could at most double the hits:
  about 3.4 M (7%).

### 2. The replay bound (`9700x/census1/replay_sqlite_*.txt`)

Each unit that changed only micro-ops, labels and its own control frame was lowered twice in a row, the second time
over the first's output. 37,971 units (370,267 tokens) qualified. The second run wrote the same micro-ops every time.

| | first run | second run | ratio |
|---|---:|---:|---:|
| all replayed units, ticks | 9.438 M | 4.931 M | 0.522 |
| a token | 25.5 | 13.3 | |
| expression statements | 5.546 M | 2.885 M | 0.520 |
| `if` heads | 2.999 M | 1.534 M | 0.512 |

The ratio is 0.47 to 0.60 in every length bucket. With the predictor and the caches fresh from the same unit the
engine's code still takes half: its inherent work is about 19 cycles a body token.

### 3. A straight-line path for flat expressions (`9700x/ab-base-flat1/`)

One 16-token compare classified a slice as `operand (operator operand){0,2}` with member chains, and the general
loop's work was unrolled for it, with the same registers and emit helpers. `sqlite3.o` and `shell.o` came out
identical. The path took 5,659 of `sqlite3.c`'s 20,545 calls of `wf_lower_expr_complex`; of the 12,513 it tried and
left, 4,681 hold an index, 2,263 parentheses, 1,724 a call, 1,553 a unary or `++`, 1,169 a keyword.

| `sqlite3.c` | base | flat path |
|---|---:|---:|
| `FUNC_BODY` cycles | 25.602 M | 25.995 M |
| `FUNC_BODY` instructions | 44.472 M | 44.910 M |
| `FUNC_BODY` mispredicts | 450.4 K | 455.9 K |
| cold, flat over base, per-round median at p0, p1040, p2096 (15 rounds) | | 1.0128, 1.0066, 1.0160 |

The general loop is already short on these inputs. The new path added a test to every call and removed no
unpredictable branch, so it lost. It is not in any branch.

### 4. Order alone, on a synthetic file (`9700x/synth-order/`, `scripts/synth_gen.py`)

400 functions of 120 simple statements in 20 shapes (member stores and loads, small arithmetic, calls with one to
three arguments, `if` heads). The three files hold the same statements; only their order differs.

| order | body cycles | instructions | IPC | mispredicts | L1I misses | op-cache misses |
|---|---:|---:|---:|---:|---:|---:|
| one shape a function | 3.888 M | 21.169 M | 5.44 | 17.7 K | 5.7 K | 0.207 M |
| runs of six a shape | 4.429 M | 21.168 M | 4.78 | 23.5 K | 36.9 K | 0.397 M |
| shuffled | 6.754 M | 21.163 M | 3.13 | 100.3 K | 46.3 K | 0.606 M |

82.5 K more mispredicts cost 2.87 M cycles: 34.7 cycles each, with the wrong-path fetches they cause.

### 5. Order alone, on real units (`9700x/sort-keys/`, `9700x/sortc/`, `9700x/rad-lua/sort_*.txt`, `9700x/memo2/sort_shell.txt`)

While a tile was lowered as usual, each unit that changed only micro-ops and labels was recorded with its
identifiers' bindings and its function's context. At the tile's end the recorded units were lowered again with their
output thrown away, in a chosen order. Same engine code, same units.

**By counters, one order a process** (`9700x/sort-keys/`, `analysis/sort_orders_by_counters.txt`; `ff439ad1f`). User
cycles, instructions and mispredicts were read inside the re-lowering pass alone (one `perf_event_open` group of four,
never multiplexed); the sort itself and the recording are outside the count. Medians of 5 runs (`sqlite3.c`) or 3;
each pass's cycles stayed within 1.5% across runs.

| input | units recorded (share of unit ticks) | source order | shuffled | sorted by kinds | sorted by kinds, then binding classes | sorted by length, then kinds |
|---|---:|---:|---:|---:|---:|---:|
| `sqlite3.c`, cycles | 39,885 (61%) | 15.210 M | 18.210 M (1.197) | 13.186 M (0.867) | 12.987 M (0.854) | 13.904 M (0.914) |
| `sqlite3.c`, mispredicts | | 253.2 K | 281.7 K | 203.2 K (0.803) | 198.2 K (0.783) | 213.0 K |
| `shell.c`, cycles | 7,272 (44%) | 2.991 M | 3.683 M (1.231) | 2.678 M (0.895) | 2.656 M (0.888) | 2.809 M (0.939) |
| `shell.c`, mispredicts | | 43.9 K | 52.0 K | 36.4 K (0.829) | 35.3 K (0.804) | 38.0 K |
| RAD `raddbg_main.c`, cycles | 39,502 (24.5%) | 16.266 M | 20.599 M (1.266) | 14.553 M (0.895) | 14.465 M (0.889) | 15.133 M (0.930) |
| RAD `raddbg_main.c`, mispredicts | | 202.1 K | 261.3 K | 172.8 K (0.855) | 169.6 K (0.839) | 180.5 K |

- Sorting by kinds and then by binding classes saves 2.22 M cycles on `sqlite3.c` (4.5% of its 49.0 M), 0.34 M on
  `shell.c` and 1.80 M on `raddbg_main.c` (1.0% of its 179 M). The instructions are the same within 1.5%; a
  mispredict avoided saved 40 to 58 cycles.
- Source order is itself worth 20 to 27% against a shuffled order: a function's neighbouring statements already share
  identifiers, types and shapes. Anything that hands units or functions out as jobs should keep source-order runs.
- A real version would also test each candidate unit before lowering it, record the ones that can move (their
  identifiers' bindings and their place in the micro-op stream), sort them, and stitch the outputs back in source
  order. As an estimate, not a measurement: 10 cycles to test a candidate, 10 to record a unit, 3 to sort it and 0.3 a
  micro-op to stitch come to about 1 M cycles on `sqlite3.c` and 1.4 M on `raddbg_main.c`, which leaves about 1.2 M
  (2.4%) on `sqlite3.c` and under 0.5 M on `raddbg_main.c`.

**By ticks, five passes in one process** (`9700x/sortc/` and the other files above; `05b17d7e8`). This was the first
measurement: source order, shuffled, sorted by the first 16 token kinds, then source order and sorted once more. The
first source-order pass ran coldest, which flatters the first comparison; the second pair agrees with the counters.

| input | recorded, share of unit ticks | source order | shuffled | sorted | sorted over source | second pair |
|---|---:|---:|---:|---:|---:|---:|
| `sqlite3.c` (3 runs) | 59 to 60% | 9.94 to 10.01 M | 11.07 to 11.49 M | 8.04 to 8.05 M | 0.81 | 0.84 |
| `shell.c` | 40.5% | 1.965 M | 2.201 M | 1.536 M | 0.78 | 0.86 |
| RAD `raddbg_main.c` | 23.9% | 10.83 M | 12.20 M | 8.39 M | 0.78 | 0.83 |
| Lua, 33 units | 42.0% | 2.218 M | 2.074 M | 1.603 M | 0.72 | 0.83 |

- By ticks sorting gains 19 to 28% in the first pair of passes and 14 to 17% in the second, against 42% on the
  synthetic file: `sqlite3.c` has 9,728 distinct kind sequences among its 74,243 units.
- Lua's passes report 124 units that did not replay cleanly; that was not looked into, and Lua was not rerun with
  counters.

### 6. What a mispredict costs (`9700x/mispredict/`, `scripts/mispredict.c`)

A loop branches on a random bit that is ready at once or only after a chain of dependent L1 loads.

| dependent loads before the branch | 0 | 1 | 2 | 3 | 4 | 6 | 8 |
|---|---:|---:|---:|---:|---:|---:|---:|
| cycles a mispredict | 25.6 | 30.5 | 35.1 | 40.5 | 49.5 | 64.6 | 79.2 |

The engine's branches test token kinds and bindings one or two loads away, which is the 28 to 35 cycles the stage
counters show. There is nothing to win by resolving them sooner.

## Where the body's ticks are (`analysis/`, from `9700x/census1/units_sqlite.txt.xz`)

- **Regular forms** hold 64.5% of unit ticks (`analysis/families_sqlite.txt`): flat assignments 14.4%, call
  statements with flat arguments 10.9%, `if` heads with flat or `&&`/`||` conditions 12.7%, assignments from calls
  6.5%, declarations 8.2%, returns 2.4%, and the trivial units 8.4%.
- **No shape is heavy.** The costliest non-trivial shape, a member store through a frame-homed pointer, is 0.9% of
  body ticks. By the container's ticks, 9,728 kind sequences, of which the top 64 hold 30% and the top 256 45%
  (`analysis/kind_sequences_sqlite_container.txt`); grouping operators into classes leaves 8,815 signatures.
- **Simple units are slow one by one** (`analysis/shape_costs_sqlite.txt`,
  `analysis/stack_vs_register_bases_sqlite.txt`): medians of 342 ticks for `P->m = k;` through a frame-homed pointer
  and 113 through a register-homed one, 151 for `f(p);`, 76 for `return k;`. A unit averages 599 instructions and 6.1
  mispredicts.
- **By function** (`9700x/prof2/`, samples of three events), no function holds more than 9.4% of the cycles. The
  statement loop, the expression parser and the call and branch lowering read an IPC of about 1.6 to 2.0 by their
  sample counts; the vector kernels (interning batches, the encoder, the structure pass) read 3.5 to 4.8.

## What follows

- **Mispredicts are the currency.** 753 K a compile at 25 to 35 cycles is 19 to 26 M of 49.8 M cycles. In the body,
  450 K are 11 to 16 M of 25.6 M, which matches the replay bound.
- **Shape-keyed schemes cannot remove them on real code.** A memo serves 20% (exact) to about 40% (coarse, two
  levels) of body ticks; sorting saves 11 to 15% of the cycles of the units that can move; dispatching on exact kind
  sequences reaches about 30% of ticks with 64 handlers. Each is worth 2 to 7% of the compile at best. Unrolling the same logic
  (experiment 3) is worth nothing.
- **The bound for today's instructions** is `sqlite3.c`'s 106.4 M at the synthetic file's IPC of 5.2: 20.4 M cycles,
  2.4 times faster than now, about 2.1 GB/s cold with today's kernel time. No reordering of real code reaches it.
- **What 5 GB/s means for `sqlite3.c`:** 1.90 ms is 10.5 M cycles for everything, the kernel's 4.2 M included, so
  about 10 user cycles a token against 73. With a mispredict at 25 cycles that allows at most one in ten tokens
  (now 1.1 a token) and about 35 instructions a token at an IPC of 5 (now 156). Both at once: 11 times fewer hard
  branches and 4.5 times fewer instructions.
- **So the body needs a different lowering**, not a faster dispatch: one whose per-token decisions are data (table
  rows, masks), at well under the 203 operations a token that M1's five passes cost. Nothing measured here shows that
  such a lowering exists at 35 instructions a token.

## Files

- `9700x/`: raw outputs by experiment, each with `before.txt` and `after.txt` (load and busiest processes).
  `census1/units_sqlite.txt.xz` has one line a unit: class, ticks, tokens, micro-ops, single-statement flag, top
  control kind, and a string with one character a token (`analysis/*.py` read it).
- `analysis/`: the scripts and the tables they printed. The two `*_container.txt` tables rank shapes with ticks from
  the cloud container (an Intel Xeon), where the dump with micro-ops was taken; use them for ranks, not for times.
- `patch/experiments-on-05b17d7e8.patch`: the censuses (`-DBUSTER_WF_MEMO_CENSUS=1`, `-DBUSTER_WF_REPLAY_CENSUS=1`,
  `-DBUSTER_WF_SORT_CENSUS=1`, each with `-D_exit=exit` so the report prints) and the flat path (`BUSTER_WF_FLAT`,
  on by default in the patch; the census builds on the 9700X used `-DBUSTER_WF_FLAT=0` where it was present).
- `patch/experiments-on-ff439ad1f.patch`: the same on the later head. Its sorted-order census takes `WF_SU_PASSES`
  (one letter a pass: `o` source order, `h` shuffled, `s` sorted by kinds, `c` by kinds then binding classes, `l` by
  length then kinds) and prints each pass's counters (`scripts/sortk.sh`, `scripts/sortk_all.sh`).
- `scripts/`: what ran on the 9700X. `9700x/hashes-and-toolchain.txt` has the inputs' and binaries' SHA-256.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnvYB7VVkodeLx82ofz)
Model: Anthropic / claude-fable-5-2
