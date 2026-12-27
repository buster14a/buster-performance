# Checks for a placement

Prepared for a compiler change that was never written. In the current tree, `wf_opt_b2_test.c` is `src/tests/compiler/opt/b2.c`: change that include in the two probes, and take the case list from `src/tests/compiler/opt/b2_exec_cases.c`.

- `generated.c`: 220 frames of 1 to 321 locals for the B2 execution test. `scripts/extra-test` puts them into a copy of the case list.
- `extra-cases.inc`: three single cases, to go behind the comment "Allocas of several sizes and alignments".
- `edge-probe.c`, `emit-probe.c`: displacements at the limits of 32 bits, in K-Match and in K-Emit. Build with `-fsanitize=signed-integer-overflow`.
- `abi.c`, `endpoints.c`: compile twice, with and without `-DBUSTER_PROBE_BODY`, and link across compilers.
- `compare.c`: joins two objects instruction by instruction, to check that only the predicted offsets changed. It doesn't compile without the lost parts of `kit/plans.c`.
- `seeds.patch`, `seed-build`, `guard-build`, `stage`, `preflight`, `runtime.c`: seeded and padded builds for the 9700X, and the reader of their results. `K` is the kit of the [#6292 record](../../wavefront-frame-places-6292-2026-12-26).
