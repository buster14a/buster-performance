# Compile cost of retaining incoming spill homes

The parent is c1d531dc1. Ten interleaved paired Release builds of sqlite3.c and Lua lvm.c ran on CPU 2 of the locked Ryzen 7 9700X. Each compiler was built for znver5. The driver supplied --tier1 -O2 --lanes=1. Both compilers use the default Tier 1 optimization set. Each compiler produces the same object with and without --verify on both native driver inputs.

| Input | Metric | Median paired change | Pairs lower |
| --- | --- | ---: | ---: |
| lua | wall | -0.3373% | 6/10 |
| lua | cycles | -0.0645% | 6/10 |
| lua | instructions | +0.0367% | 0/10 |
| sqlite | wall | +3.5181% | 3/10 |
| sqlite | cycles | +0.1610% | 1/10 |
| sqlite | instructions | +0.1101% | 0/10 |

The timing files contain every completed process. Run `python3 summarize.py .` to reproduce paired.txt. native-cost.sh records the compiler flags and independent semantic checks.
