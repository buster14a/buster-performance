# Spellings that a batch lost (buster#6326)

[buster#6390](https://github.com/buster14a/buster/pull/6390): in a batch, `#` and `##` spell a header's constants and strings as a compile of the unit alone does.
Timed with `wf_bench --sweep` on the 9700X, raw rows beside each table.

- **[First sweep](first-cc/table.md), `buster-wf-cc`, `029f809fb` over `ce8d26ea8`: over the gate.** Lua's batch read 1.0082 on average and 1.0121 at the
  slowest placement; the other corpora at most 1.0068.
- **The cause was a huge page, not instructions.** `ru_maxrss` of Lua's batch in the cloud container: 15,964 KB for main, 16,080 for the first commit
  (`ed4b250`), 18,112 for the second (`029f809fb`), 16,092 with the fix (`445844746`). The template cache's hits (758 and 757) and the plans made (1,491) were
  the same. `/proc/PID/pagemap` at exit showed one more mapping: a unit's `pp_plan_deps` had grown past its 2,048 entries, because a plan recorded the names in
  every argument of its nested calls, also in those that the callee drops, as Lua's asserts do. A plan now records only what `#` and `##` take.
- **Second sweep, `ed402a62a` over `c5011f338`:** [`buster-wf-cc`](cc/table.md), slowest 1.0058 (Lua 1.0015 on average), and
  [`buster-wf-opt -O2`](opt/table.md), slowest 1.0049. Peak memory equals main's on Lua, `sqlite3.c` and 720 of musl's units.
- **`fuzz.py DRIVER SEED SECONDS`** writes random macro headers and units, and compares each batch's objects with the units alone. On main `ce8d26ea8` 396 of
  1,225 batches differed. With the final code none of 7,286 did (five seeds, three drivers).
