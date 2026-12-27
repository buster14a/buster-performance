# Per-function optimization experiment for buster#5520

Freeze the choices before collecting new timing data. Use the
[December 27 scoreboard](../wavefront-opt-whole-6092-2026-12-27/) inputs,
CPU 2 on benchpress, its watch, eight layouts and output checks.
Buster e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f is the baseline.
[policy.patch](policy.patch) applies to that tree for experiments only.
[compile.patch](compile.patch) applies to the scoreboard's tools/compile.c
at ca376ad79380ed74d5b7487ecd3b388c714a4b19. Both retain the upstream
license, Apache-2.0 WITH LLVM-exception.

Compare the stock -O0, -O1, -O2 and -O2 -fno-inline compilers. Measure
each program's sum of fresh source-to-object times and its execution
time, with Lua's five script medians summed before giving each of the
six programs equal weight in the geometric mean. Report .text and user
counters separately. Keep every program visible. Use the strict Pareto
test on point estimates and show sensitivity to layout and the control.
Treat a runtime loss over 1% on any program as a reason to keep -O2
unchanged even if the average looks good. This exploratory screen cannot
clear the project's independent compiler placement gate.

Test whether extra work pays in functions that can repeat or be copied.
The existing 64-token capture loop can flag for, while (including do)
or goto, protecting unstructured loops at the cost of false positives.
Retain always_inline bodies. Give the rest the existing bisector's -O0
route except where their token count fits the following budget.

| Arm | Extra bodies optimized |
| --- | --- |
| p0 | all, to measure instrumentation and layout effects |
| p1 | none |
| p2 | up to one capture vector (64) |
| p3 | up to 160 (intermediate) |
| p4 | up to the ordinary inliner's candidate limit (352) |
| p5 | all, but allow ordinary inlining only into callers with the repeat flag |

Use SQLite and Lua to examine the choices first. Check transfer to bzip2,
zlib and the two RAD programs without changing the cutoffs. No profiles,
benchmark names or new walks are inputs to the policy. Verify optimized
functions outside timing, count actual fallback and unused bodies, and
check every timed execution against Clang. A negative result is useful.

## Correction before timing

The first verified build (35b4982572) stopped in p1, Lua lstrlib.c,
with "unknown builtin '__builtin_constant_p' is not supported". The plain
-O0 driver has different predefines. Retain optimized lowering for bodies
with direct builtin-family calls, using the existing identifier mask
and the following token. Include this cost in every patched arm. No
threshold or workload changes. The first attempt produced no timed data.
