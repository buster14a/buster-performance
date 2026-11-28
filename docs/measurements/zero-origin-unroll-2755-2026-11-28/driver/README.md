# Whole-compiler cost of enabling the corrected loop unroller

The Release compiler from PR 3714's head compiled SQLite and its own compiler main translation unit on the Ryzen 7 9700X, pinned to CPU 2 under the shared lock. Both variants use the same compiler executable. Default Tier 1 uses its usual vectorizer. The variant explicitly adds vectorization and unrolling. Each driver comparison ran seven interleaved samples per configuration and reported zero failures. Separate compiles with the same flags produced the objects used for the section-size comparisons.

| Metric | SQLite default | SQLite unrolled | Main default | Main unrolled |
| --- | ---: | ---: | ---: | ---: |
| Median wall time, ms | 775.923 | 788.925 | 2,133.253 | 2,195.614 |
| Median user cycles, millions | 3,172.3 | 3,242.7 | 7,395.7 | 7,692.0 |
| Median user instructions, millions | 7,182.5 | 7,358.2 | 18,843.0 | 19,664.7 |
| ELF .text, bytes | 1,435,208 | 1,457,048 | 1,726,670 | 1,842,462 |

Enabling unrolling increased median wall time by 1.68% on SQLite and 2.92% on the compiler main unit. Code in the ELF .text section grew by 1.52% and 6.71%, respectively. The [kernel results](../array-suite) and the [four-placement conversion comparison](../conversion) use the same production change. These whole-compilation measurements support keeping the switch opt-in.

`run.sh` identifies the flags, pinned input checksum, native build settings, hardware lock and comparison commands. The compiler source archive is generated with `git archive` at the commit in `source-commit.txt`. The frozen predefines for compiling the compiler are included. The receipts contain both complete driver outputs, reporting compiles, object SHA-256 values, GNU size summaries and per-section sizes.
