# Three further verifier trials on whole compiler invocations

All three prototypes preserve the output object digest of the corresponding baseline for both SQLite and Lua. The original Lua file name includes a directory component that is emitted by the compiler. The signature trial's Lua retry uses the same literal source pathname as the constant trial, reproducing its independent SHA-256. The SQLite object matched the independent control on the first run. The signature measurements use the project's ten-round interleaved time-runs driver. The other two experiments use alternating process pairs and discard warmups.

| Prototype | SQLite compile cycles | Lua compile cycles | Pairs per workload |
| --- | ---: | ---: | ---: |
| Constant payload mask | −0.398% | +1.350% | 5 |
| Direct CFG construction | +1.366% | −0.018% | 2 |
| Parameter and lifetime row proofs | −0.073% | −0.064% | 10 |

The per-run spread and instruction deltas are in compiles.tsv. The constant trial's baseline profiles attributed 6.01% of SQLite samples and 3.56–3.73% of Lua samples to the original six verifier symbols. In the signature trial, 148,471 IR and 384,684 optimizer checks passed with the reference digests. The paired measurements support keeping the three prototypes out of the compiler. They leave #1379’s remaining SQLite verification cost open.
