# Inline assembly on the tape path: G2 and G1's code half (buster#4247), 2026-12-08

buster#4247 (buster#4243's list 1, inline assembly) replaced the tape path's table of musl's templates with a general
path: an asm statement's operands placed in their constraints' registers, its template substituted and assembled by
buster's assembler (`c_tape_asm.c`, the driver's `c_tape_assemble`). It landed as buster#4572 (merge `f851f72c`). The
family's gate (buster#4243): **G2**, the plain `-c sqlite3.c` count, which inline assembly doesn't reach; and, as it
moves musl's units, **G1's code half** on the musl workload.

## Method

On benchpress (Ryzen 7 9700X), the scripts of `tape-gate-options-4251-2026-12-08` adapted (`scripts/`, `env.sh`,
`series2.sh`): each step a hold of the 9700X lock of its own, every timed run on CPU 2 with `perf stat`, each side a
Release build of its own tree (`BUSTER_DEBUG_INFO=0`), the sides alternating first a round, medians after a warm-up
round. `full` and `base` are main `001d5514` (the pull request's merge base), `tape` and `head` the pull request. The
option measured is none (`OPTION` empty): both sides run the plain `-c`, so `tape`/`full` here name the two builds, not
two paths. The musl workload is compiler-comparison-2026-11-30's (`musl-link.sh`): its `libc.a` of each build's objects
of musl's 1,355 units and mallocng, musl's arch `.s` files and crt by clang, the workload by clang `-O2`, linked
statically; its checksum is checked. Inputs are checked by hash (`*/results/inputs.sha256`); the compiles' standard
error is recorded by hash (`*/results/stderr.sha256`); the command lists are `xz -9`.

Two series:

- `g-134fba7f/`: head `134fba7f`, the pull request before its template cache (`series.log`: census, G2 11 rounds, musl's
  compiles 5 rounds, link, the workload 21 rounds).
- `g/`: head `37e0ae64`, with the cache (`series2.log`: the same, musl's compiles 11 rounds). The merged pull request's
  later commits are merges of main and pins, with the same `c_tape_asm.c`.

## Results (`g/`, head `37e0ae64` against main `001d5514`)

| | main | head | |
| --- | ---: | ---: | --- |
| **G2**: plain `-c sqlite3.c`, user instructions (11 rounds) | 174,510,272 | 174,508,799 | -1,473 (-0.001%) |
| `sqlite3.c`, task-clock | 15.14 ms | 15.33 ms | the same object and instructions |
| **G1's code half**: musl workload, user instructions (21 rounds) | 5,048,594,954 | 5,048,594,958 | the same |
| musl workload, task-clock | 410.82 ms | 409.70 ms | -0.3%; rounds' ratios 0.95 to 1.03 |
| musl workload's checksum | 977155734192 | 977155734192 | the same |
| musl's 1,355 units by `-c`, task-clock (11 rounds) | 848.37 ms | 865.19 ms | +2.0% |
| musl's 1,355 units by `-c`, user instructions | 5,043,751,653 | 5,093,737,328 | +1.0% |

The census (`g/results/census/summary.tsv`): of musl's 1,355 units the path writes 1,265 on the head and 1,264 on main
(`src/thread/__unmapself.c`). 195 of musl's objects change bytes: their system calls' and atomics' statements go through
the general path, whose code is the table's instruction for instruction but for the registers chosen.

**The compile's cost** is the assembler's per-statement call where the table wrote bytes. At `134fba7f`
(`g-134fba7f/`) musl's compiles read 856.82 ms against 814.46 ms (+5.2%, 5 rounds) and 5,137.7 M user instructions
against 5,044.2 M (+1.8%); G2 and the workload were as above (174,509,417 against 174,510,917; 408.34 ms against
411.15 ms, every round faster). `37e0ae64` keeps each compile's assembled templates for its later statements of the same
text, with no object's bytes changed, which halved the instructions. What is left is about one assembly per distinct
template per unit, mostly the whole `Link` `asm_assemble` builds for one atom.

## Correctness (this session's container, AVX-512, `local/`)

With the step-0 gate's options (the frozen corpus's pinned predefines and headers), `test-tape --differential
--tape-ceiling 0` on buster#4572 merged with main `acc51cac`: `tests/` 788 written (main 741), c-testsuite 198, musl's
`src/math` 350 (main 335), 0 differing in each and every object the same with `--tape-pipe`; `--assembly`: `tests/`
787 (main 740), c-testsuite 198 with and without `-g --tape`, musl's `src/` 1,398 (main 1,378). The pins were left at
main's for the batch of tape pull requests that went in together.

At main `24439e29`, 81 of `tests/`'s silent units left at inline assembly (`local/tests-asm-units-at-24439e29.txt`,
`local/census.sh`). Each unit the branch newly writes was compiled by the path and by clang `-O0`, linked with
`local/harness.c` (which calls `tested(n)` for 27 arguments) or as its own `main`, and run (`local/runcheck.sh`): 43
pass, 0 fail, 1 doesn't link (defines no `tested`). `local/tests-still-leaving.tsv` has the rest by first reason.
`local/musl.sh` is the musl census.
