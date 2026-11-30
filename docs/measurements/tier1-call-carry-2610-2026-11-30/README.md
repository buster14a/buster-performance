# Tier 1 call-save rows and owed loads carried along edges (#2610), 2026-11-30

[buster#2610](https://github.com/buster14a/buster/issues/2610): parameters kept in their incoming caller-saved
registers past their definitions' blocks are stored at every call and loaded back at every block's end. This record
measures the branch `claude/vibrant-wright-5zmao3` (session `01NNmNQtyNX4fDregyKLX19K`): a problem over the blocks
that carries the parameters' call-save rows and their owed loads along edges, how far it takes `yy_reduce` toward
#2610's target, what it costs to compile, and why it lands off by default, behind `--tier1-passes=+carry`.

## The change

`tier1_emit_cfg_carry` solves, before the records, a problem over the blocks for up to eight parameters that stay in
their caller-saved incoming registers across a call and past the entry block: a bit a parameter and a block says
whether the block's entry finds the parameter's row holding it on every path, and whether its load is still owed
there. A call stores the row and owes the load; a block without one passes on what it takes in; a fixed registers'
sequence after the last call forgets its registers' rows; a use after the last call, a fixed registers' sequence or a
successor's phi takes the load back; a block where a fragment of another place overlaps the parameter carries nothing;
and a block's exit leaves a load owed only where every successor the parameter is live into takes it owed. The records
start each block with those rows and leave its owed loads dormant until the first use the problem recorded, a call, a
fixed registers' sequence or the last node, which loads back only what some successor needs. The code certificate
proves every carried row and owed load on every incoming edge (`Tier1EmitResult.entry_rows`, `entry_owed`).

## Cloud counts (callgrind)

Inputs, flags and tools as [the rows-at-joins record](../tier1-call-rows-2610-2026-11-29/README.md): SQLite 3.53.2's
frozen `sqlite3.c` with `speedtest1.c` (`--size 5 --testset mix1`) and Lua 5.4.8 with the `cc3387f` record's five
scripts, built by each compiler with `--tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=x86-64 -c` (valgrind has
no AVX-512), linked `-no-pie` by clang; #2553's measurement tags (that record's `scripts/measurement-tags.patch`) and
#1189's `gap.c`; every capture has 0 unmatched instructions, speedtest1 prints `--verify` hash `1248168 a7fa3957...`,
and every Lua script prints clang -O0's output. Scripts: `scripts/build-progs.sh`, `run-progs.sh`, `measure.sh`,
`summ.py`. `cloud/base` is main `df6b139e`; `cloud/head` is the carry in that tree. Its code hasn't changed since: in
the `df6b139e` tree the final emitter compiles speedtest1's and Lua's objects byte-identical to the captured one's
(`9700x/final/status.txt`, "vsweep" against "head9"), and on main `3bb011a9` `--tier1-passes=+carry` at `5acf0a9e`
compiles `sqlite3.c` byte-identical to `52033fb8`, measured below (`9700x/opt-in/status.txt`).

| Workload | main `df6b139e` | with the carry | difference |
| --- | ---: | ---: | ---: |
| speedtest1 | 2,226,245,816 | 2,209,813,024 | −16,432,792 (−0.74%) |
| Lua tables | 853,386,403 | 848,826,043 | −4,560,360 (−0.53%) |
| Lua arithmetic | 891,449,112 | 891,444,689 | −4,423 |
| Lua calls | 495,123,051 | 495,119,442 | −3,609 |
| Lua strings | 718,137,727 | 700,832,485 | −17,305,242 (−2.41%) |
| Lua closures | 1,052,103,197 | 1,045,773,317 | −6,329,880 (−0.60%) |

Every difference is a call save or load (`C`, `R`; `main-df6b139e-vs-head.txt`); `function-deltas.tsv` lists each
function that moved. The few that run more (`appendAllPathElements` +224, `luaS_newlstr` +139) have the same code in both
builds: their paths' counts differ between runs. `yy_reduce`'s C+R goes from 3,852,739 to 2,945,616 (`rdi` about 1.09 M,
`rsi` 1.12 M, `r9` 0.70 M), near one store and one load per path that crosses a call (about 2.44 M, #2610's earlier
record) plus `pParse`'s loads between calls. `sqlite3VdbeExec`'s `p` isn't carried: its interpreter's loop is entered
before any call stores it. `yy_reduce`'s case 102 joins a path that stores nothing (a `sqlite3DbStrNDup` whose result
is never null) and takes no row.

## 9700X

Every run under the 9700X lock on CPU 2 (`perf stat` user counters), against main `3bb011a9`, which the branch merges.
`scripts/final-run.sh` (results in `9700x/final`, summary `9700x/final/summary.txt` by `scripts/final-summary.py`):
Release builds of main and of the carry (then on by default, `52033fb8`), the Tier 1 compile of `sqlite3.c` in 12
alternating pairs, and speedtest1 and Lua built by each at baseline x86-64, run at eight text paddings (0 to 112 bytes),
five rounds each, alternating; then the verification hash (equal) and the scripts' outputs (equal).

| Program | instructions | cycles (median over paddings) | cycles' range over paddings |
| --- | ---: | ---: | ---: |
| speedtest1 | 0.9929 | 0.9952 | 0.9780 to 1.0037 |
| Lua tables | 0.9949 | 1.0071 | 0.9853 to 1.0246 |
| Lua arithmetic | 1.0000 | 0.9978 | 0.9947 to 1.0067 |
| Lua calls | 1.0000 | 0.9963 | 0.9688 to 1.0096 |
| Lua strings | 0.9822 | 1.0097 | 0.9797 to 1.0375 |
| Lua closures | 0.9951 | 1.0009 | 0.9531 to 1.0313 |

The carry takes call saves and loads but no cycles beyond code placement's: the stores and loads it removes are the
stack's, which Zen 5 runs beside the rest, as #2610's rows around loops found
([rows-at-joins record](../tier1-call-rows-2610-2026-11-29/README.md)). The compile took 39.2 M more user instructions
(+0.57%, exact: a binary's count has a standard deviation of 0) and 0.9% to 1.0% more cycles.

So the carry lands off by default, `--tier1-passes=+carry` (`scripts/opt-run.sh`, `9700x/opt-in`: main, the default
build and `+carry`, six rounds in rotating order):

| `sqlite3.c`'s `--tier1 --lanes 1 -c` | user instructions | cycles (median) | objects |
| --- | ---: | ---: | --- |
| main `3bb011a9` | 6,843.8 M | 2,985.6 M | |
| the branch, default | −2.28 M (−0.033%) | 0.99773 | main's |
| the branch, `+carry` | +30.33 M (+0.443%) | 1.00718 | the measured carry's |

## Compile cost, variant by variant

`9700x/compile-cost-variants.tsv`: each variant of `tier1_emit_cfg.c` built in one tree under the lock and counted once
(`scripts/variant.sh`, `ovariant.sh`). From +48.7 M (`head9`) to +30.3 M: the carried rows compared as 16-lane vectors
(−2.1 M); no work in a function that carries nothing (−4.4 M); the forward sweep's exits left to the backward sweep,
the step inlined, wakes from the problem's recorded first uses (−3.0 M); the records as two copies of one body (−5.1 M
with the carry, −8.3 M without, the two copies no larger than the one). Measured worse and left out: waking each owed
load alone (+10.2 M, though 6,124 fewer owed scans), and the carry's steps out of the records' loop (+4.1 M to +16.9 M).
Before the split, the carry's 42.1 M were 5.5 M for its paths in functions that carry nothing, 6.6 M for the problem's
records, 17.8 M for its sweeps and 12.2 M for the records' use of it (`vlite_*` rows). A per-line `perf record` of
`instructions:u` (`scripts/profS2.sh`) attributes by skid, not by instruction: per function its counts held, per line
they didn't; `nm -S` showed that only the records changed between the variants.

## Variants of the problem

- `variants/v4-every-caller-saved-value.txt`: the first design, every value in a caller-saved register (64 a
  function), the same callgrind counts within 0.4 M, +2.3% compile instructions.
- `variants/v1-*`, `v3-*`: earlier rules for which rows a block holds, `evict-parameters-at-calls.txt`: the allocator
  evicting parameters at calls instead (+22.7 M on speedtest1).
