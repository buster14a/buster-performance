# The direct path's emitter: the text cursor and instructions as words (buster#3703, step 1)

[buster#3703](https://github.com/buster14a/buster/issues/3703)'s step 1: cut what `c_direct` spends making code
without changing a byte of what it emits. Its gate, from [the design
page](https://github.com/buster14a/buster/blob/main/docs/direct-path-redesign.md#the-steps-and-their-gates): the
generator's stage −4 M user cycles on `sqlite3.c`; refuted under −2 M with the first two changes in (the emitter's
cursor and limit in locals, common instructions as one stored word). Work of 2026-11-28 on buster's branch
`claude/laughing-newton-o6k0or` on main `96d30523` (rebased on `a65eb901`, which changes no `c_direct*.c`).

- **Host:** `benchpress` (Ryzen 7 9700X), every run under `~/buster-fast-bench/exclusive.sh`, pinned to CPU 2, the
  object on `/dev/shm`; the busiest processes and the load before and after each run are in its `.out` file.
- **The measurement:** [the redesign record's](../direct-redesign-2850-2026-11-28/README.md) harness
  (`scripts/direct_main.c` around `c_direct_try_compile`, copied here with its `features.txt`), 31 compiles a process,
  each stage's user-mode counters at its marks, the median compile's. The generator's stage is its `codegen` row.
  The frozen `sqlite3.c` with the corpus's headers and pinned predefines (`scripts/gen.sh` has the options).
- **Placements:** the stage moves with code placement alone ([buster#3593's
  note](../ident-lookup-3583-2026-11-25/README.md)), so each arm is built at 7 placements, a function of 0, 48, 528,
  1,584, 2,560, 4,128 or 6,000 `nop`s ahead of `FastArena` in `c_direct_lex.c` (`scripts/mkpads.sh`), and each
  placement run in rounds (`scripts/genpads.sh`); an arm's figure is its placements' least cycles over the rounds,
  and their mean and median (`scripts/summ.py`).
- **Builds:** CI's clang 23.1.4 on the 9700X, `-march=native -O3 -g -static`, the product's flags for the unit
  (`scripts/mk-harness.sh`). The product itself as the 9700X job builds it (`BUSTER_HOST_ARCH=znver5
  BUSTER_DEBUG_INFO=0 ./build.sh --config Release`, `scripts/product.sh`).

## Result

**Refuted by its gate**: the generator's stage falls 1.86 M cycles (3.8%), under the −2 M that refutes the step, with
the first two changes in and the third's cheap part. Every placement of the change reads below every placement of main.

| 9700X, `sqlite3.c`, the generator's stage, rounds `r5` and `r6` (7 placements, 4 runs each) | main `96d30523` | the change (`w9`) | |
| --- | ---: | ---: | ---: |
| user cycles: each placement's least, the mean over placements | 48.67 M | **46.81 M** | **−1.86 M** (−3.8%) |
| user cycles: each placement's median | 48.89 M | 46.91 M | −1.98 M |
| the placements' least, 0 to 6,000 `nop`s | 48.30 48.69 48.71 48.54 48.63 49.23 48.56 | 46.74 46.87 46.76 46.93 46.95 46.61 46.77 | |
| user instructions | 119.074 M | 119.092 M | +0.02 M |
| mispredicted branches | 605 K | 557 K | −48 K |
| cycles with no op from the front end | 17.78 M | 16.19 M | −1.59 M |
| the preprocess stage, which the change doesn't touch | 32.57 M | 32.49 M | −0.09 M |
| the object | `61550269372a26d9` | the same | |

`results/summary.txt` (`scripts/summ-rounds.py results`) has every set of rounds. The gate asked for −4 M; the floors
below put the most any emitter can save at 7.2 M, and the change stays 3.1 M above the floor without encoding.

What the change is: the text's cursor and limit as pointers in `FastObj` with one test an instruction; each instruction
built in a register as a little-endian word and stored whole (`x86w_*`), an optional prefix stored as a byte with the
rest at the place after it; the ModRM's displacement form selected, not branched on; the frame's `[rbp + disp]` loads
and stores (a third of a unit's instructions) from constant templates by size, signedness and register with the
displacement patched in; the function's padding and prologue under one test; a call's passes skipped where it has no
argument of their kind.

## The floors: what any emitter can save

Two throwaway builds (`patches/variant-floor.diff`, the macros `BUSTER_FTEXT_FLOOR_ENCODE` and
`BUSTER_FTEXT_FLOOR_CURSOR`) bound what this step can reach. Every value decision, register, relocation and label
fixup is kept; the object is garbage.

| rounds `r2`, 7 placements | the generator's cycles | instructions | mispredicted | front-end stalls | the generator's code |
| --- | ---: | ---: | ---: | ---: | ---: |
| main `96d30523` | 48.56 M | 119.07 M | 604 K | 17.43 M | 342.5 KB |
| `floorA`: no instruction computed or stored, the cursor kept | 43.57 M (−5.0 M) | 109.16 M | 531 K | 15.28 M | 302.7 KB |
| `floorB`: no emitter at all | 41.32 M (−7.2 M) | 105.36 M | 511 K | 14.19 M | 277.8 KB |

The code's sizes are the `fast_cc_*`, `fval_*`, `fast_expr_*` and `x86_*` functions' in the container's znver5 builds
of the same sources (`nm -S`); the change's is 353 KB.

The emitter is about 7 M cycles of the generator's 48.5 M, more than the redesign record's per-line reading (about
3 M on the lines that store bytes, test the length or compute REX and ModRM): the encoders inlined at ~250 sites are
62 KB of the generator's 340 KB of code (`floorB` 278 KB), and the size, signedness and register queries that only
feed an encoding go with it. Of the 7 M, encoding is 5 M and the cursor (its load, its test and its store an
instruction) 2.2 M.

## The steps

Each arm against main in the same rounds, each placement's least cycles, the mean over the placements in common.

| arm | what it adds | rounds | cycles | instructions | mispredicted |
| --- | --- | --- | ---: | ---: | ---: |
| `w1` | the cursor; each instruction as words, a present prefix shifted in; the displacement selected | `w1`, `r2`, `r3` | −0.90, −0.91, −0.93 M | +4.53 M | −49 K |
| `w3` | `w1` with the call plan at the prototype | `w3` | −0.26 M | +5.78 M | −45 K |
| `w4` | `w1` with the displacement's form branched on, and the call's kinds mask | `r2` | +0.17 M | +3.31 M | −16 K |
| `w5` | `w4` with the optional prefixes stored as bytes | `r3` | −0.48 M | +2.17 M | −18 K |
| `w6` | `w5` with the displacement selected again | `r3`, `r4`, `r5` | −1.20, −1.42, −1.48 M | +3.47 M | −51 K |
| `w7` | `w6` with the emitters out of line | `r4` (3 placements) | −0.66 M | +8.41 M | −56 K |
| `w9` | `w6` with the frame's templates and the overflow path written inline: **the change** | `r5`, `r5`+`r6` | −1.88, −1.86 M | +0.02 M | −48 K |
| `w10` | `w9` with the emitters out of line | `r5` | −1.91 M | +2.97 M | −54 K |

`w1`'s and `w3`'s rounds are `results/w1` and `results/w3` (`w3`'s stopped after 7 placements of one round). The
inline and out-of-line forms of the templates read the same cycles (`w9`, `w10`); the change keeps them inline, whose
instructions are main's.

## What did not pay

- **A call's argument classes at its prototype** (`patches/call-plan-section.c`, the design's third change): a plan
  a function type, made at its first call, with each parameter's register or stack place, read by each call where
  every converted argument's class agrees. It added 1.25 M instructions and lost about 0.64 M cycles against the same
  emitter without it (`w3` −0.26 M, `w1` −0.90 M): classifying an argument was already a few instructions, and the plan's
  lookup and the agreement test cost more than the loop they replaced. What remains of it is a mask of the kinds of
  place a call's arguments take, so that the stack and XMM passes don't run for a call that has none (in every arm
  from `w4`, not measured alone).
- **A branch for the displacement's form** (`w4`, `w5`): whether a local's displacement fits a byte is not
  predictable, and a branch on it mispredicted 36 K more times a compile (554 K to 590 K) and cost 0.6 to 1.1 M
  cycles. The form is selected (`x86w_mem`, `x86w_frame`).
- **The emitters out of line** (`w7`, `w10`): one copy each beside the generator's hot code cuts its code to 300 KB,
  but every instruction then pays a call and the registers the encoder needs. `w7` lost 0.66 M cycles against `w6`
  inline (+5 M instructions); `w10` read as `w9` (−1.91 against −1.88 M) with 3 M more instructions, so the change
  keeps them inline. A call on an emitter's cold overflow path had made each save five registers; the path is
  written inline now (`fast_text_begin`).
- **The cursor in locals across a body** (the design's first change, beyond the function's prologue and padding):
  the cursor's work is 2.2 M cycles at the floor, but most emitting functions write one instruction between calls to
  other emitting functions (`fval_to_gp_full`, `fval_convert_full`, `fval_spill_one_full`), so a local cursor goes
  back to memory at each call. Keeping it in a register means passing it through every emitting function and the
  expression loop, or one bounds test a statement with each statement's bytes bounded, which nothing bounds (an
  expression of a call's 64 arguments, a struct copy); neither was built.

## Correctness

- **Objects:** the corpus of [#3581's record](../direct-generator-3581-2026-11-25/README.md)
  (`scripts/corpus-run.sh`, `scripts/corpus-one.sh`; its paths are the container's: buster's `tests/`, c-testsuite
  at `5c727565`, Lua 5.4.8, musl 1.2.5, `sqlite3.c` and `shell.c` in 14 configurations) gives the same status, stderr
  and object for all 6,416 units with main `a65eb901`'s compiler and the change's (`results/corpus/`); 1,569 take
  the direct path. `w3` and `w5` gave the same rows against main `96d30523`, whose rows are `a65eb901`'s.
- **Every form:** `test-direct` passes 278 of 278, with a new test of the emitter's forms: each emitter at registers
  0 to 15, 11 displacements (0, ±1, 127, −128, 128, −129, ±0x12345, `INT32_MAX`, `INT32_MIN`), the frame's and other
  bases at sizes 0 to 17, 9 immediates and 10 64-bit ones, six symbols that tell the GOT from PC32 in a PIC object
  and one without, and labels' fixups, hashed with their relocations. The frozen hash, `168de542eaed9d7c`, is main's
  byte-at-a-time emitter's (`scripts/emit-hash.sh TREE LENGTH`); a mutant that writes −128 as a disp32, and one that
  flips a template's disp32 ModRM wrongly, fail it.
- The harness built with ASan and UBSan (`-O1`, not static) compiles `sqlite3.c` to the same object, with no report;
  `check-call-graph` finds no cycle (`results/call-graph.log`).

## The product

`scripts/product.sh`: the 9700X job's build of main `a65eb901` and of the change, then the job's step "Hold
sqlite3.c's compile to its instructions' baseline" (`measure-compile --runs 3`) on each, three rounds alternating
(`results/product/`).

| the product's default `-c`, medians of 3, three rounds | main `a65eb901` | the change |
| --- | ---: | ---: |
| user cycles | 82.0, 81.9, 81.8 M | **80.4, 80.3, 80.2 M** (−1.6 M, −2.0%) |
| user instructions | 211,337,142 to 211,337,148 | 211,360,632 to 211,360,648 (+0.011%) |
| wall | 16.461, 16.469, 16.338 ms | 16.220, 16.108, 16.141 ms (−1.6%) |

- **The instructions' baseline** (`tools/ci/compile-instructions.txt`, 211,270,258, a band of 0.5%): main reads
  +0.032%, the change +0.043%; the file is left as it is.
- **The compile's count** (`tools/ci/compile-count.sh check`, `results/compile-count.log`): +2.042% (37,475,061 to
  38,240,551). The count charges each region a compile runs, and an instruction's encoding is now small helpers and
  selects, more regions than the byte stores were, while the 9700X's instructions stay; the move is stated in
  `tools/ci/compile-count/laughing-newton-o6k0or.txt` (`results/compile-count-stated.log`).

## Files

- `scripts/`: the harness and its build (`direct_main.c`, `features.txt`, `mk-harness.sh`, `mkpads.sh`), the runs
  (`run1.sh` a run under the lock pinned to CPU 2, `run1b.sh` a build under it, `gen.sh`, `genpads.sh`, `prof.sh`,
  `product.sh`), the summaries (`summ.py`, `annsum.py`, `annemit.py`), the container's (`mkh.sh`, `hrun.sh`), and the
  encoder test's hash (`emit_forms.c`, `emit_hash.c`, `emit-hash.sh`).
- `patches/`: each measured arm's sources as a diff against main `96d30523` (`variant-w4.diff`, `variant-w6.diff`,
  `variant-w9.diff`, the change; `w10` is `w9` with `-DBUSTER_FTEXT_OUTLINE`), the floors' (`variant-floor.diff`), and
  the call plan's code (`call-plan-section.c`).
- `results/`: the rounds (`w1`, `w3`; `r2`: `w1`, `w4`, the floors; `r3`: `w1`, `w5`, `w6`; `r4`: `w6`, `w7`; `r5`:
  `w6`, `w9`, `w10`; `r6`: `w9`; each with main), `t1-base.out` (the first reading of main), `summary.txt`, the
  product's (`product/`), the profiles (`profiles/`: by function, and annotated for main and `w3`), the emitted
  object's instructions by shape (`emitted-shapes.txt`), the corpus's rows (`corpus/`), the compile count and the
  call graph.
