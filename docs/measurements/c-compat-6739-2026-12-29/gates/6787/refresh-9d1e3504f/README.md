# SSE2 scalar dword shifts with the updated initializer reader

[9d1e3504f](https://github.com/buster14a/buster/commit/9d1e3504f0ff924e435bc2122b79cf4aff153329)
· [16 gates](wf_gates.log) · [Binary hashes](binary-sha256.txt)
· [Previous revision](../review-d2b5f3ee1/README.md).

The merge through 7bceb3c6e preserves the dword shift predicate
and the named builtin check used in the wrapped string initializer path.
The [original header and count sources](../README.md) run unchanged.
Use the same commands with NEW set to this build.

| Evidence | Observation |
| --- | --- |
| [120 public calls, 90 count controls and instruction hashes](sse-sha256.txt) | Byte-identical to [d2b5f3ee1](../review-d2b5f3ee1/sse-sha256.txt). Every variable and immediate call passes. GCC rejects six static initializer cases, all other configurations accept them. |
| [Instruction names](lowering.tsv) | Same as [the reviewed revision](../review-d2b5f3ee1/lowering.tsv). |
| [90 translation-only cases](qword.tsv) | Same as the previous [qword controls](../review-d2b5f3ee1/qword.c). Correcting the probe to use the compile-only harness discarded an initial attempt to link a translation unit without main. No qword diagnostic probe executable ran. |
| [52 query runs](query-runs.tsv) | [Hashes](query-sha256.txt) match [the earlier files](../review-d2b5f3ee1/query-sha256.txt) for both drivers across all profiles, including rejected dialects. |
| [80 extra 64-bit lane programs](cshiftq.tsv) | With [these headers and counts](../../../headers/shifts/README.md), both drivers and strict opt pass 1–8 and refuse 9–16. Both references pass all 16. The vector-count gap remains separate. |

For the query and compile-only harnesses follow the [previous recipe](../review-d2b5f3ee1/README.md).
Each profile retains its own launch status. The unmodified
[module check](9d1e3504f-exact.log) still reports seven parent findings,
four from #6875 and three from #6892. The [comparison](9d1e3504f-combined.log)
with the joint table from #6883 and #6894 reports zero. The [later main
integration](https://github.com/buster14a/buster-performance/tree/7f3bda72b7/docs/measurements/c-matrix-6739-2026-12-29/modules/6908) also needs #6908.
Retest the real integrated candidate before qualification.
