# Integer remainder by one (buster#5520, step 6)

`buster-opt` folds `x / 1` and leaves `x % 1` as a divide, also after inlining has made the divisor known. radbin's byte reader executes
such a divide 10.8 million times. The change folds both remainders to 0.

**No timing exists yet.** The lost session's counts say 1.91% fewer instructions in radbin. That is no prediction of cycles.

## Where this comes from

As for [the computed gotos](../wavefront-computed-goto-6534-2026-12-27/README.md): Codex session `6b30f295-bf1c-83ed-933f-88100ec9d062` wrote and checked it
and lost its machine. The [plan](PLAN.md), [edge cases](code/edges.c) and [reproducer](code/example.c) are from its transcript. The
[patch](code/change.patch) was **written again** from its description. The worker's fixture `integer_one.c` (git blob `7db4a9a2`) is lost.

## Checked again on December 28

- All 284 functions of `rad.o` and all 835 of `link.o` have the same bytes as in the lost session's `unit.rad.0` and `unit.link.0`, relocated fields aside. Of the 61 objects only these two change.
- Divide instructions: radbin 427 to 403, radlink 712 to 710.
- [`edges.c`](code/edges.c) passes with clang, clang's ASan and UBSan, `buster-cc`, and `buster-opt -O2` before and after. Its divides go from 22 to 10.
- `wf_gates` passes in full, with `san`, `msan` and `equiv`, on main at `703deb72c`. Csmith and YARPGen haven't run.
- The new B1 test fails on main at a signed and an unsigned row and passes with the change.

## Reported by the lost session, not checked again

Callgrind on radbin at layout 0: 17,894,435 divides executed became 6,532,265 (-11,362,170), and 2,948,519,062 instructions in the executable became 2,892,228,058
(-56,291,004, 1.91%). `str8_deserial_read_uleb128` went from 787,043,856 to 733,070,856. radlink's two divides never ran on this input.
All 16 changed RAD executables gave clang's outputs.

## What is left

The patch isn't on a branch yet. `git am code/change.patch` applies it to buster's main at `703deb72c`, with its message and sign-off.

1. **Runtime on the 9700X** by the [plan](PLAN.md): 25 pairs at each of eight placements, radbin first. [`checks/one-U`](checks/one-U) has the hashes of the executables that were staged for it.
2. **The 1% cold-compile gate:** `wf_bench --sweep` with `BUSTER_SWEEP_DRIVER=buster-opt`. Two of the changed lines are on the path of every binary operation with a constant.
