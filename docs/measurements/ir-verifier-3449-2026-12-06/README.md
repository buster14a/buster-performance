# The IR verifier's per-lane routes (buster #3449), 2026-12-06

[buster14a/buster#3449](https://github.com/buster14a/buster/issues/3449) lists three routes in the IR verifier
(`src/buster/compiler/ir.c`) that handle one lane at a time:

- **(a)** `ir_check_instruction` per lane for the rows the 16-row batch defers (calls, phis, casts, intrinsics, ...);
- **(b)** a per-lane `f->type[]` load for an operand outside the 128-type window;
- **(c)** `ir_check_operands` per lane for phi, call, indirect call and ternary-intrinsic lanes and for uses that are not
  earlier or come from another block.

This record holds what was measured on the Ryzen 7 9700X (`benchpress`), Release builds, each run under
`exclusive.sh`, pinned to CPU 2, against main `403b0684`.

## Outcome

| Route | Outcome | Evidence |
| --- | --- | --- |
| (b) far operand types | One masked gather of the four bytes that end with each type; the early window grows from the first 64 types to the first 128. `ir_check_rows` takes 0.984 to 0.990 of main's ticks over the corpus. | `vA` in `g2.md`, `g3.md`, `g4.md` |
| (c) operand order and dominance | A phi's inputs, a call's arguments in other blocks and a use of a later block's value go to a stream that one gather decides 16 at a time; listed operands of the use's own block are compared 16 at a time. The dominance check takes 0.877 of main's ticks, the lowered order check 0.772. | `v8` in `g6.md`, `g7.md`, `g8.md` |
| (a) uncommon row rules | **Stay on the exact per-row check.** Three vector forms (`v4`, `v5`, `v6`) were faster only in functions under 128 rows and slower from 512 rows on. | `g2.md`, `g3.md`, `g4.md` |

The change is `patches/v8.patch` with its tests: [buster14a/buster#4320](https://github.com/buster14a/buster/pull/4320). The row rules' vector form is tracked by [buster14a/buster#4317](https://github.com/buster14a/buster/issues/4317).

### `v8` against main (`g8.md`, medians of 5 rounds)

Ticks are TSC ticks inside `ir_verify_path`'s parts, per IR row, over `-c --tier1` of sqlite3.c, Lua 5.4.8 and musl and
`-c --tier1 --tier1-passes=+all` of sqlite3.c: 95,650 verifier calls over 28.9 M rows.

| Part | Rows | main, ticks/row | `v8` / main |
| --- | ---: | ---: | ---: |
| `ir_check_rows` | 12.7 M | 10.55 | 0.992 |
| `ir_check_dominance` | 14.3 M | 6.06 | 0.877 |
| `ir_lowered_ordered` | 1.9 M | 4.09 | 0.772 |
| All | 28.9 M | 7.89 | 0.941 |

By function size, all parts: under 32 rows 1.018, under 128 0.971, under 512 0.939, under 2,048 0.928, under 8,192
0.937, larger 0.941. The under-32 bin holds 1.1% of the rows; its `ir_check_rows` part, whose source `v8` shares with
`vA`, `v9` and `v10`, measured 0.985 to 1.043 of main's over those four builds, which is the builds' code placement and
not the change (`vA`: 0.985 to 1.000; `v9`: 0.997; `v10`: 1.026; `v8`: 1.030 to 1.043).

`benchmark-ir-source --only verify` (sqlite3.c's functions): 6.45 ms on main, 6.13 ms on `v8` (medians of 5).

`benchmark-ir --only verify` (synthetic functions, no calls or phis, verified without a tree), ns per instruction,
medians of 3 (`s8.txt`):

| Instructions | main | `v8` |
| ---: | ---: | ---: |
| 32 | 9.803 | 9.777 |
| 128 | 2.384 | 2.283 |
| 512 | 1.853 | 1.850 |
| 2,048 | 1.772 | 1.777 |
| 8,192 | 1.767 | 1.769 |
| 32,768 | 1.767 | 1.762 |
| 262,144 | 1.844 | 1.848 |

Its functions have no listed operand and no cross-block use, so the stream's work never runs there: this benchmark shows
only that the batch's common path did not get slower.

### The uncommon row rules (route a)

`v4`, `v5` and `v6` decide a call's arguments, an indirect branch's labels and the other deferred rules in vector form
(`ir_call_proved`, `ir_indirect_proved`, `ir_check_batch_rest`). `ir_check_rows` against main, by function size:

| Rows | `v4` | `v5` | `v6` |
| --- | ---: | ---: | ---: |
| under 32 | 0.990 | 0.890 | 0.927 |
| under 128 | 1.015 | 0.984 | 0.986 |
| under 512 | 1.034 | 1.009 | 1.041 |
| under 2,048 | 1.038 | 1.018 | 1.058 |
| under 8,192 | 1.035 | 1.020 | 1.047 |
| larger | 1.020 | 1.003 | 1.029 |
| all | 1.030 | 1.007 | 1.036 |

About half of real code's batches hold such a row, a call mostly, so its cost is paid everywhere: the vector form keeps
more of the batch's registers and masks live across the common path. No size is routed to a different implementation
(#2924), so the exact check stays as the one implementation of these rules.

## Variants

| Name | Change against main |
| --- | --- |
| `v1` | First cut of (b): far types by gather. |
| `vA` | (b) as merged: gather of the bytes ending at the type, early window of the first 128 types. |
| `v4` | `vA` + vector uncommon row rules (out of line) + the use stream. |
| `v5` | `v4` with the row rules inlined into the batch and `ir_use_flush`, `ir_dominance_listed` out of line. |
| `v6`, `v7` | `v5` with the uncommon parts of both checks out of line, recomputing the batch's masks. Slower on real code (`g4.md`); `v7` was not gated. |
| `v8` | `vA`'s rows + `v5`'s dominance stream + `ir_check_dominance` split into a loop with a tree and one without. **Merged.** |
| `v9` | `v8` with one combined test for the batch's uncommon lanes. |
| `v10` | `v9` with that test marked likely. |

## Files

- `gN.md`: `scripts/gate_table.py`'s tables for gate N (ticks per row by part and size bin, over all inputs and per
  input; `benchmark-ir`; `benchmark-ir-source`). `gN-raw.tar.xz`: its tick files, benchmark outputs and compiler stderr.
- `sN.txt`: the synthetic benchmark's ticks per row by part (`k0` rows, `k1` dominance; `bN` the size bin) and its
  reported ns per instruction, per round. `sN-raw.tar.xz`: the raw outputs.
- `scripts/`: `mk.sh` (a tree of the base with a patch, built under the lock), `ticks_patch.py` (the timing patch of the
  `compiler-t*` builds: `rdtsc` around the verifier's parts, written at exit to the file `BUSTER_VERIFY_TICKS` names),
  `ticks_read.py`, `gate.sh`, `synth.sh`, `gate_table.py`, the chains that ran them, `profile.sh`, `prof2.sh`.
- `patches/`: each variant's patch of `ir.c` against `403b0684`.
- `builds/`: each compiler's SHA-256 and build status; `base.commit`.
- `profile/`: `perf annotate` of main's `ir_check_rows` and `ir_check_dominance` and the reports of main and `v1`.
- `mutants/`: the fault-injection harness and its results (below).
- `objects.txt.xz`: the corpus objects' digests, main against the change.

## Fault injection

`mutants/mutants.py TREE` plants 41 switchable faults in the new code of a tree that holds the change (fault n is active
where `BUSTER_MUTANT=n`); `mutants/run.sh COMPILER 1 41` runs `test-ir`, `test-ir-simd`, `test-ir-metamorphic` and
`test-ir-optimize` against each. `mutants/results.txt`: 40 are killed, all by `test-ir`. The survivor, "flush: same block
not exempt", makes the stream suspect a use of its own block's value, which only sends a correct function to the exact
check; the verdict is the same. With no fault active every test passes.

## Objects and sanitizers

`-c --tier1` and `-c --tier1 --tier1-passes=+all` of sqlite3.c, Lua's and musl's units (one lane, in a cloud
container): the same 1,371 objects and the same diagnostics from main `403b0684` and from the change
(`objects.txt.xz`). `BUSTER_SANITIZER=address` and `BUSTER_SANITIZER=memory` builds of the change pass `test-ir`,
`test-ir-simd`, `test-ir-metamorphic`, `test-ir-optimize`, `test-ssa` and `test-ir-lowering`.
