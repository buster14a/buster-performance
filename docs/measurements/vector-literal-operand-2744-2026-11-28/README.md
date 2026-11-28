# Folding a single-use vector literal in the Tier 1 lexer

Retain the register splats and unit literal pool from Buster PRs #2742 and #2794. This final step 3 trial on commit `a65eb9019c326c6b221304f3c32a6dfb0909df12` folds one static literal load into a packed OR. Both builds report 1,506 spill stores and 3,746 reloads. The file executes 8.240 instructions/byte in both builds. The source tree changes from 8.282 to 8.278.

Each placement has three alternating pairs on CPU 2 of the Ryzen 7 9700X. Each invocation compares its output with the scalar lexer and reports its own median over 21 interleaved passes. All 48 invocations agree on the 9,076-byte file or the 1,171-file source tree. The paired cycle changes at pads 0, 16, 32 and 48 were −1.06%, −1.21%, +0.84% and +3.07% on the file and −0.08%, −1.21%, +1.03% and +0.47% on the tree. The sign depends on placement. Leave the operand fold experimental.

The measured source is in `measured.patch`. The narrower certificate-tested implementation is in `certificate-tests.patch`. Both are relative to the same commit. The raw process reports, entry addresses and independently paired medians accompany the record. The earlier register and memory broadcast measurements and the pool qualification are in [the step 2 record](https://github.com/buster14a/buster-performance/tree/main/docs/measurements/tier1-literal-pool-2744-2026-11-15).
