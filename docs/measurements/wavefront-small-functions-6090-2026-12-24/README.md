# Which small functions `buster-wf-opt` inlines (buster#6090, steps 3 and 4)

## The rules, written before the first run

2026-12-24, 08:00 UTC. David approved the plan: inlining ordinary functions may add up to 20% of code at `-O2` and `-O3`, and `-O1` stays about even.

**What is compared.** The inliner of buster#6267 takes ordinary functions too, up to a number of IR rows: 16, 24, 32, 48, 64 or 96. All arms are built from the same tree, `main` with #6267 and #6294 (#6086) in it, and differ in that number alone. The base is
the same tree without ordinary functions.

**What is timed.** On the Ryzen 7 9700X, user cycles, medians of at least 5 rounds in rotated order, at two placements:

1. `radlink`, which links 241 Windows objects
2. `radbin --rdi`
3. SQLite's speedtest1, size 25
4. Lua's five scripts (`arithmetic`, `calls`, `closures`, `strings`, `tables`), as their geometric mean

**Which number wins at `-O2` and `-O3`.**

1. All outputs have to be the same as the base's and clang's.
2. No program's code may grow by more than 20%: `.text` of `lnk.c`, `radbin_main.c`, `raddbg_main.c`, `sqlite3.c`, and of Lua's files together.
3. `sqlite3.c` has to compile within 251.9 M cycles, user and kernel together (#6090's budget; 221.8 M on 2026-12-24).
4. Of the rest, the lowest geometric mean of the four programs' cycles to the base wins. Between two that are within 1% of each other, the one with less code.

If one of RAD's files compiles more than 20% slower than on the base, David decides.

**At `-O1`, `-Os` and `-Oz`** a body is only taken where the code gets no larger, so there is nothing to choose. The check is that no program's code grows by more than 1%.

**Refinements** (a weight for each kind of row, functions with one call, known arguments, a limit for each caller) are compared with the winner in the same way, one at a time. One stays only if it makes the geometric mean at least 0.5% better, or the code at
least 1% smaller at the same speed.

**Known before:** on 2026-12-24 I ran `radlink` and `radbin` with 24 and 64 rows on top of #6267 alone (`wavefront-inline-programs-6090-2026-12-24`): 19% and 11% fewer cycles with 24, 25% and 30% with 64, for 4% and 14% to 20% more code.
SQLite and Lua haven't been run with it.
