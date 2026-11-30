# Packed integer constant shifts on Zen 5

The baseline uses the SCCP per-lane constant fold from Buster `4a9f701ae7d37504ea592803815b3bec5822d15d`. Candidate `bf76f06b45b27b10ae3558ead9317d156920e3f5` folds packed shifts with AVX-512. It uses normal variable shifts for 16-, 32- and 64-bit lanes. Byte lanes use separate word shifts for even and odd bytes. Logical shifts fill with zero and arithmetic right shifts repeat the sign bit for out-of-range counts. [Issue #3445](https://github.com/buster14a/buster/issues/3445)

The harness reproduces the production fold statements in separate functions. On a Ryzen 7 9700X, Clang 23.1.4 compiled both functions at `-O3 -march=znver5`. CPU 2 was reserved through the benchpress lock. Each timing cell compares the exact results on 128 mixed inputs and records eleven alternating pairs of 4,096 calls. Count shapes 0–2 use ordinary counts, boundary counts and random lane bits. The harness also compares every possible byte and shift count in both even and odd positions.

| Vector width | Lane widths | Shifts | Count shapes | At or below baseline |
| ---: | --- | ---: | ---: | ---: |
| 128 bits | 8, 16, 32, 64 | 3 | 3 | 36/36 |
| 256 bits | 8, 16, 32, 64 | 3 | 3 | 36/36 |
| 512 bits | 8, 16, 32, 64 | 3 | 3 | 36/36 |

The highest median paired TSC ratio was 0.1333 for a 128-bit arithmetic right shift with 64-bit lanes and random counts. The median across all 108 cells was 0.0503. Every byte of each compared result agreed. The harness also passed under GCC's AddressSanitizer and UndefinedBehaviorSanitizer in the cloud executor. The CSV retains every native pair. The archive contains the native disassemblies and toolchain information.

## Complete Tier 1 compilations

The submitted revision passed all 388,277 native optimizer checks. Three paired rounds per mode and corpus reproduced 2,742 debug objects and both compiler streams. Paired median user-cycle changes were:

| Tier 1 passes | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| Default | +0.600% | −0.135% | −0.050% |
| All | +0.031% | −0.126% | +0.050% |

The isolated fold met its gate and three whole-compiler medians exceeded baseline. `whole-compiler.tar.gz` contains the paired samples, verification data and runners.

The eleven-round repeat interleaves the candidate and two invocations of the
same baseline binary. Median wall time changed by −0.722% in default Lua,
−0.080% in all-pass Lua and −0.459% in all-pass musl. User cycles changed by
+0.241%, −0.077% and −0.276%, respectively. The default Lua cycle change lies
within the observed same-binary spread, and retired instructions improved in
all three repeats. The archive and text summary preserve the paired spread
and same-binary control.
