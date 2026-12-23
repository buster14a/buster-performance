# Two ways to inline a call in buster-wf-opt: which one ships (buster#6090)

2026-12-23. **This page was pushed before the first timing.** Results follow in later commits.

## What is compared

Both methods take the body of a callee in place of a call, in the optimizing path's B1:

- **A, lower again:** B1 reads the callee's tokens a second time, where the call stands.
- **B, copy:** the callee's finished IR rows are copied into the caller.

They share everything else: which functions may go into others, the order, the checks, and the place where a call becomes a body
(`c_wavefront_opt_inline.c`). Both are built on buster#6103's head `1a9bbb76a` with `main` at `9dd989d2e`, the commit of buster#6166, and the
fixes of the two bugs that this work found in them (the scratch register reported on buster#6103, and buster#6199).

Two settings:

1. **`always_inline` functions only.** This is what ships in this step.
2. **Small functions too,** of up to 192 tokens with the bodies in them. It doesn't ship yet. It is here because the choice has to hold for the
   later steps of buster#6090. The plan said 128 rows; tokens replace them because a body's rows depend on the method, and both have to inline the
   same calls.

**Both inline the identical list of calls.** `takes.sh` compares the traces:

| Calls that take a body | `metagen` | `radbin` | `radlink` | `raddbg` | SQLite | Lua |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Setting 1 | 453 | 612 | 784 | 868 | 0 | 0 |
| Setting 2 | 1,079 | 4,265 | 6,717 | 20,288 | 8,033 | 1,071 |

## How the timing decides

1. **To take part,** a method passes every check and needs at most 1.10x of `main`'s peak memory.
2. **Run time should be equal.** If one method's code is more than 1% slower on speedtest1, or 2% on a Lua script, that gets fixed first. If it can't be,
   that method loses.
3. **One number decides:** the geomean of compile cycles, user and kernel, over six rows. They are `raddbg_main.c`, `radbin_main.c` and `lnk.c` at the
   first setting, and `sqlite3.c`, Lua and `raddbg_main.c` at the second.
4. **The lower one wins** if it leads by more than 1% and is nowhere more than 2% behind. Otherwise at least 5% less peak memory decides, then the
   smaller change.

Medians of 25 interleaved rounds in three placements, with a second copy of one build as the control. `radbin`'s run time is reported, but doesn't count
until buster#6086 is fixed.

The rules are those of the plan that the owner approved on 2026-12-23, in buster#6090.
