# Remainders by positive one

This is the plan for the independent #5520 step 6 check, December 27, before timing the change.

## Why this case

[The six-program baseline](../wavefront-opt-whole-6092-2026-12-27/) points to radbin. The largest Buster function in its instruction trace is `str8_deserial_read_uleb128` at 787,043,856 instructions. A division by one runs 10,794,600 times in that function. The caller reads one byte at a time, and the general reader subtracts the remainder by the element size. The complete unchanged main program is the test. A count of divide instructions gives no cycle prediction.

On [main after #6552](https://github.com/buster14a/buster/commit/5fa706482c7a20bfcda6522cb5ef19ffd2a84f51) a source reproducer returns its numerator for division by one. For a signed or unsigned remainder by one a runtime numerator still reaches an integer divide, including when a call supplied the one. The new B1 test fails on the original code at both the signed and unsigned rows despite the program returning the right answer.

## Experiment

Keep B1's existing constant folding and division rules. Admit scalar remainder through both of its fast filters, then require the full typed divisor to be exactly one before emitting a zero of the result type. A numerator can perform observable work. Check its volatile accesses, side effects, calls and other trapping operations. Keep non-one divisors, 128-bit helpers and floating-point operations intact. Check the original IR with the test alone, the revised IR, object code and output. Inspect changes to all 61 application objects and compare the unoptimized compiler object and executable.

Use the same whole-program commands, checks and layouts as [the main record](../wavefront-opt-whole-6092-2026-12-27/REPRODUCE.md). Start with a complete baseline and head trace of radbin on layout zero. Verify the affected instruction in context. Record the execution count for the function and the executable. Verify every new executable against the Clang answers before timing. Use the same command paths for both sides on the 9700X. The computed-goto change is absent from both sides.

## Decision

Measure 25 interleaved pairs per placement. The primary outcome is whole radbin elapsed time across eight placements. Check user cycles, instructions, branches and misses as diagnostics. Retain the ratios for individual placements and check each changed program across all eight layouts. Use layouts 0, 3 and 6 for the three-placement checks on SQLite and radbin at 1.01, and each of the five Lua scripts at 1.02. Report bzip2, zlib and radlink too. Compare the sum of Lua script medians before forming ratios. Do not select placements by their results.

Keep the project's 1% cold-compile gate at every placement on all eight corpora, including prescribed retests. Require all correctness checks, an unambiguous whole-program improvement and no guard failure for adoption. Report a miss with the reproducer, receipts and the specific reason to hold the change back.
