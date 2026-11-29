# Compile cost of memory-pass opcode admission

The parent is c1d531dc1. Ten interleaved paired Release builds of sqlite3.c and Lua lvm.c ran on CPU 2 of the locked Ryzen 7 9700X. Each compiler was built for znver5. The driver supplied --tier1 -O2 --lanes=1. Both compilers use --tier1-passes=+memory. All 34 ordinary and certified outputs in the cloud object corpus are byte-identical on both builds. The SQLite and Lua source-pass checks also agree on the memory and tier1-memory rows.

| Input | Metric | Median paired change | Pairs lower |
| --- | --- | ---: | ---: |
| lua | wall | -0.3130% | 5/10 |
| lua | cycles | -0.0549% | 5/10 |
| lua | instructions | -0.0061% | 10/10 |
| sqlite | wall | +0.1309% | 5/10 |
| sqlite | cycles | +0.0812% | 4/10 |
| sqlite | instructions | +0.0005% | 0/10 |

The timing files contain every completed process. Run `python3 summarize.py .` to reproduce paired.txt. native-cost.sh records the compiler flags and independent semantic checks.

The candidate adds a masked 64-byte scan for a load and a second memory access before setting up the full pass. The focused 63-, 64-, and 65-index tests and the rest of test-ir-optimize passed 388,291 checks. Four alternating cloud comparisons of the standalone memory pass reduced median paired SQLite pass time by 2.80% and increased Lua pass time by 0.22%. On the native host the full-driver SQLite cycle count rose 0.081% and the Lua cycle count fell 0.055%. This trial did not establish an end-to-end compile-time gain. The production compiler and the default pass policy retain their existing behavior.
