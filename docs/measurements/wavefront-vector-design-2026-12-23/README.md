# Vectors and masks in `buster-wf-opt`: an allocator experiment, a count and two measurements (2026-12-23)

For the design in buster's `docs/wavefront-vectors.md`, part of [buster#5520](https://github.com/buster14a/buster/issues/5520). It decides how `buster-wf-opt` keeps
32- and 64-byte vectors and masks in registers. No compiler code changes here.

**Everything down to "Results" was pushed before any timing.**

## Two questions

| | Do wide spill slots need alignment? | Do scalar SSE forms slow down beside wide values in `zmm0`–`15`? |
| --- | --- | --- |
| Why it matters | An aligned slot needs an aligned `rsp`. A function with `alloca` can't have that | `buster-wf-opt` emits SSE forms for scalars. The alternative is VEX forms, or `vzeroupper` |
| What decides | A matrix tile with 36 live sums, whose slots are aligned or 16 bytes off. And the compiler, see below | Four kernels at 32 and 64 bytes: `axpy`, `dot` and `poly`, each with a scalar rest, and `mix`, which has wide and scalar work in every turn |
| Compared | 16 bytes off ÷ aligned | SSE ÷ VEX, the geometric mean of the four, for each width |
| At least 1.02 | Align | VEX forms with the first vector operations (stage 1b) |
| Below 1.02 | Leave them unaligned, if the tile and the compiler both say so | Later (stage 4) |
| The interval contains 1.02 | Align | Later |

- **The interval** has 95% confidence, from 25 interleaved pairs at each of four placements (code moved by 0, 16, 32 and 48 bytes). It is the wider of two: over all
  100 pairs, and over the four placements' means.
- **`rules.py`** holds this as code. `rules.py --self-test` gives it numbers with a known answer, eight cases.
- **A planted arm** calls the same code 104 times instead of 100. If it doesn't read "at least 1.02", no answer counts.

## How it is measured

- **The kernels** come from `gen.py`, as assembly. An arm changes only how the scalar instructions are encoded, or where the wide work is. The scalar code is two-address, as
  `buster-wf-opt` emits it, and reuses registers that the wide work wrote. No wide instruction writes a register that holds a live scalar.
- **The arms** are `sse`, `vex`, `vz` (SSE after `vzeroupper`) and `up` (SSE, with the wide work in `zmm16`–`31`). The last two only explain the result.
- **The tile** (`tile.c`) is compiled with LLVM's basic allocator, which spills a value for its whole life, as `buster-wf-opt`'s allocator does. `move_spills.py` then gives each
  spill slot a place in static memory, so no stack frame changes and all moves become unaligned ones. The builds differ only in addresses.
- **The compiler** is `buster-wf-cc` at `df17369f6`, built with the same allocator and changed in the same way: 87 of its 127 wide spill instructions move. The two builds
  differ in about 110 bytes and write the same object for `sqlite3.c`.
- **Alone** (`alone.c`): spills and reloads at four offsets, and scalar loops with clean and dirty upper halves. No rule uses it.
- **Checks:** `bench check` compares every arm with scalar C. `plant.sh` changes one instruction in each kernel, arm and tile, and the check sees all 36.
- **Run:** `build.sh OUT WF_BASIC.S` here, then `run.sh SQLITE3.C RESULTS SEED` on the 9700X, one hold of the lock of about 20 s. It runs twice with other seeds. The first run
  decides, and the second is there to show whether it repeats.

**Why the compiler is timed.** `count.py` counts the wide spill instructions that run on `sqlite3.c`:

| Build | They run | Of about 102 M instructions |
| --- | ---: | ---: |
| clang's own allocation | 11,193 | 0.01% |
| The basic allocator | 591,625 | 0.58% |

The plan asked for the compiler's time if the share is at least 0.5%, so only the second build is timed.

**Two things differ from the approved plan.** It said to time the compiler for one question, but not what its result decides. Here alignment is dropped only if the tile and
the compiler agree. And `up` and `vz` have no rule, as the plan's review asked.

## Predictions, written before timing

- **Alignment:** the tile is 1.1 to 1.4 times slower 16 bytes off, since a spilled sum waits for its own store in every turn. The compiler is 1.01 to 1.04 times slower.
- **SSE beside dirty upper halves:** at least 1.1 times slower than VEX in `axpy`, `poly` and `mix`, at both widths, because an SSE load or copy keeps the old upper half and so
  waits for the register's last writer. `dot` waits for its sum anyway and shows little. `vz` and `up` are within 2% of VEX.

## The allocator experiment

`experiment/` holds a throwaway copy of the optimizer (`proto_patch.py` over `df17369f6`) with vector stores, gathers, scatters, masked comparisons and mask logic, the four
banks of registers, and two sizes of slots. `experiment/run.sh BUSTER WORK` repeats it.

- **Nine functions** go through the real SSA builder, the IR's verifier, the allocator and its checker. Each gives plain C's result in 20,000 random runs, with wild addresses in
  the inactive lanes (`show.txt`).
- **15 planted faults** are all refused by the checker (`faults.txt`).
- **It found a flaw in the design.** With `k7` never allocated, one function had a cycle of masks that contained a move from slot to slot. `k0` was meant to hold the cycle's saved
  mask and also to carry such moves, so the second overwrote the first. Now `k0` only carries, and the saved mask goes to an emergency slot. The old rule is one of the 15 faults.

## The count

`measure/census.txt`, from `census.py` on clang's `-O3` assembly of `buster-wf-cc` at `df17369f6`. Of 1,406 functions, one uses all seven masks and 7 spill one.

## Results

Not measured yet.
