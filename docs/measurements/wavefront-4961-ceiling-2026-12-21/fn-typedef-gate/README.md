# The search for a function typedef runs only when the parsed type is one (#5817)

Ryzen 7 9700X, CPU 2, pinned clang 23.1.4. `main` is buster `f6e6788`; `tdef` tests the parsed specifier type before
`wf_spec_fn_typedef_cold` walks the specifiers (#5740 ran the walk on every declaration once a unit had seen a function
typedef, which glibc's `<stdio.h>` declares).

`summary.txt`: `wf_bench --pair --copies 4`, after-itself ratios of the arms' means at hot-section placements 0, 48 and
1040 (`pair/*.raw.xz`, read with `../scripts/rawsum.py`). At placement 0 one of `raddbg_main.c`'s four head copies read
1.018 and the other three 0.994; at 48 and 1040 all eight read 0.995 to 0.998.

Stage counters on `raddbg_main.c`: `FILE_SCOPE` 16.3 to 15.6 M cycles and 75.4 to 72.1 M instructions, `FUNC_BODY` 164.58
to 164.40 M instructions, the other stages' instructions unchanged. Cold user instructions: musl 323.7 to 318.4 M.
