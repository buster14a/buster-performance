# Packed SAXPY operands on Zen 5

[PR 3645](https://github.com/buster14a/buster/pull/3645) folds floating-point loads into eligible instructions. The earlier candidate at `7c8e584b` folded the second factor of a 512-bit packed read-modify-write FMA in SAXPY. At four matched entry addresses the resulting rolled function needed 0.1018–0.1025 cycles per element, compared with 0.0874–0.0924 for its parent. The unrolled candidate took 0.0878–0.0882, against the parent's 0.0852–0.0877. The separate zero-origin guard probe (`guard`) also retained this cost.

The production correction at `9d6fa411b78215e11f654c0667ec90be1aa13a1b` retains both loaded values when only the second factor could be folded, the single-use addend is loaded, and the FMA's only user stores its result back to the same pointer. A legally foldable addend still takes the memory form. The corrected Zen 5 SAXPY function matches its original parent's machine code in both configurations. Both targets retain scalar memory-source conversion. The updated emit and selector suites passed 377,771 and 1,530,046 checks.

## Diagnostics

Each trial runs 131,072 calls on 2,048 elements. The harness checks the complete result against Clang after the repeated in-place updates. The 9700X ran six interleaved trials per configuration at each of four actual entry addresses modulo 64. The production experiment uses normally generated complete function bodies. The form experiment reassembles diagnostic variations from disassembly and also includes a reassembled parent control. The folded-addend unrolled diagnostic took 0.0761–0.0796 cycles per element at the four placements. It changes the order of the two loads. That diagnostic cannot serve as an instruction-selection rewrite when IR effects require their existing order.

The original and corrected PR heads independently compiled the same SQLite unity unit and all 33 Lua translation units per target, then linked both programs on each target. [The 72 identity comparisons](program-comparison.tsv) cover 68 objects and four linked executables. Every SHA-256 matches across the two PR heads.

Run `python3 summarize.py` to check the receipts and reproduce [the cycle and instruction medians](results.tsv). The source, disassembly or assembly, image identities, addresses, correctness receipts and per-trial measurements are in each experiment directory.
