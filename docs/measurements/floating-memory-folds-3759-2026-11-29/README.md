# Floating memory operands on the BURS selector (buster#2829, PR #3759)

In progress: the 9700X timings are running. This directory holds the scripts and kernel sources they use:

- `scripts/setup.sh`, `scripts/phase2.sh`: main (`3c81242b`) and the PR's head built Release on benchpress; #2743's 25 kernels (`src/`) built by clang -O2 and by both compilers' `--tier1` (default passes and `+unroll`, `-O2 -ffp-contract=on`) at `znver5` and `x86-64`; speedtest1's and Lua 5.4.8's objects compiled by both.
- `scripts/phase3.sh`, `scripts/run-one.sh`: every kernel build at four placements, three rounds each, the builds' order alternating, each run under its own hold of the lock on CPU 2.
- `scripts/phase4.sh`, `scripts/lua-orders.txt`: speedtest1 behind four paddings and Lua in four recorded link orders, each executable's output checked, then `time-runs` per target and program.
- `scripts/summarize-kernels.py`: the kernel table.
