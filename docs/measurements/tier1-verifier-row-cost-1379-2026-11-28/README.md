# Cost of verifying Tier 1 IR rows

[Issue 1379](https://github.com/buster14a/buster/issues/1379) tracks the share of compilation spent verifying IR. Both compilers retain the first checks on newly produced IR and the final checks before instruction selection. The base was main at `a65eb9019c326c6b221304f3c32a6dfb0909df12`. Release compilers built for znver5 ran on CPU 2 of the shared Ryzen 7 9700X under separate exclusive locks.

## Operand type lookup

The candidate replaces a scalar loop over distant operand types with a masked gather of aligned four-byte groups. The group offsets account for a partial final group. The nearest 128 types and the first 64 retain their register-lookup paths. The candidate patch includes checks for far operands and allocation boundaries. The scalar oracle and vector verifier still gave the frozen verdict digest `a439bc396d657bfd` and use-list digest `99c0d102c96e08e2`. The IR suite passed 148,536 checks, and the optimizer passed 384,684.

One warm-up pair preceded five alternating counter pairs per workload. Each of the two independent cycle profiles per compiler and workload used three compiles of SQLite or ten of Lua at 9,999 samples/s. The percentages below are the sum of symbol periods divided by the recorded user-cycle period. The expanded group includes the separate join and reachable-use checks.

| Workload | Six original symbols, base | Six original symbols, candidate | Expanded, base | Expanded, candidate | Compile cycles | Compile instructions |
| --- | --- | --- | --- | --- | ---: | ---: |
| SQLite amalgamation | 5.99%, 6.19% | 6.03%, 5.98% | 6.21%, 6.50% | 6.30%, 6.28% | +0.059% | −0.090% |
| Lua 5.4.8 lvm.c | 4.07%, 3.83% | 4.38%, 3.40% | 4.31%, 4.01% | 4.48%, 3.69% | −0.217% | −0.064% |

The counter columns give median within-pair changes. All SQLite objects shared one SHA-256 digest and all Lua objects shared another across profiles, timed runs and warm-ups. The measured changes do not justify integrating the gather. SQLite verification remains around 6% on this base.

`capture.sh` records the input flags, commands, CPU and event configuration. The `operand-types/logs` directory retains counter files, full symbol reports and object digests. `python summarize.py operand-types/logs` reproduces the table. The annotated baseline row check points to the packed opcode-descriptor gather as a separate candidate.
