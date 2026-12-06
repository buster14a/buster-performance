# The compile time #4200's homes cost the tape path, and what won some of it back (#3743, 2026-12-06)

[buster#4200](https://github.com/buster14a/buster/pull/4200) (merged as bd9bf13a, closing #3820) keeps up to five of a
function's most-named scalar locals in rbx and r12 to r15 ("homes"), chosen by a census of each body's tokens before
its code. It bought the run time #3817's G1 asks for
([tape-homes-3820-2026-12-05](../tape-homes-3820-2026-12-05/README.md)) and cost `sqlite3.c`'s tape compile about 5%.
This record measures that cost and the change that wins part of it back (buster branch
`claude/practical-curie-6h9mai`; `patches/final5.patch` is the change against main c968022b).

**Status: handed off, not finished.** The change recovers about 0.4 to 0.6 M of the homes' 3.5 M cycles on
`sqlite3.c` (5.0% → 4.2–4.5% over main without the homes), keeps every program's run time (byte-identical Lua and
`speedtest1` binaries to the measured `final`, whose run time is below), passes G2 (−0.072%) and `test-tape`. It does
**not** reach the task's bar (back within noise of the pre-homes tape path), and small units still take 2 to 7 more
page faults a compile than main. What remains, and the measured decomposition, is under "Where the rest goes".

## How

Everything ran on the 9700X (`benchpress`), each step under `~/buster-fast-bench/exclusive.sh` (owner
`3743-claude-homes-cost`), Release builds, from tmpfs.

- `scripts/tree.sh NAME COMMIT [PATCH]`: a Release build of buster at COMMIT with PATCH, and its eight code placements
  (`shifts/NAME/compiler-0..7`, the house way).
- `scripts/sweep.sh OUT ROUNDS TREE...`: `sqlite3.c`'s compile by every placement of each tree, the order rotating,
  `perf stat` (task-clock, cycles:u, instructions:u, branch misses, cycles:k, faults); `summary.sh` gives the means.
  Results are `results/mN/summary.txt`; `scripts/mN.sh` is what each step ran, `logs/mN.log` its output.
- `scripts/rt/`: tape-homes-3820-2026-12-05's run-time harness, rebuilt (its input directory on the host had been
  removed; `rt/setup.sh` recreates the inputs from buster-performance and checks them by sha256): `objects.sh`,
  `run.sh` (21 rounds a program), `summarize.sh`, `compile.sh` (G1's compile: `sqlite3.c`, Lua's 33 units, musl's
  1,355 units, an empty unit 500 times). Results in `results/runtime-harness/`.
- `scripts/profile*.sh`: `perf record`/`perf annotate` of the census and the scan (`results/profile/`).
- `results/ub/`: micro-benchmarks behind the census's scalar count (`ub.txt`, `fw.txt`).
- `scripts/faults.py`: the 21 faults planted in the scan and the census, one at a time, each against `test-tape`
  (`results/local/faults-final2.tsv`; run in the session's container).
- `scripts/faults-per-compile.py`: page faults per compile (container).
- `scripts/filefx.sh`, `results/filefx.txt`: one executable file against a fresh copy of it.

Trees: `pre` (591953a4, before the homes), `homes` (bd9bf13a), `main` (be14f9c5), `revert` (main with #4200
reverted), `nohomes`/`censusonly` (knock-outs), `k1`–`k3` (knock-outs of the homes' operand and declaration work with
the census off), `cand1`–`cand13h` (candidates), `main2` (main c968022b), `revert2` (c968022b with #4200 reverted),
`final`/`final3`/`final5` (the change at c968022b: `final2.patch`, `final3.patch`, `final5.patch`).

## The cost on main (m1, m2)

`sqlite3.c`, user Mcycles over eight placements: pre 69.63, homes 73.57 (+5.66%), revert 69.84, main 73.55,
nohomes (census on, no home taken) 70.89. The census and its use ≈ 2.7–2.9 M; the homes' machinery with the census
off ≈ 1.0 M (+3.7 M instructions).

Knock-outs with the census off (m10): the operand's home test −1.4 M instructions and no measurable cycles; the
declarations' `HOME_TAKE` and what follows it 0.64 M cycles; the rest ≈ 0.6 M.

## The change

The census no longer reads a body's tokens. The pass that already makes each window's pairs at a refill
(`tape_cc_scan`, 64 tokens a block) also reads the census's rules for every token by table lookups (`vpermi2b`) and
leaves three lists a window: the names a body counts, the names it marks, and the `}` that close to the unit's level;
a block keeps its masks and the lists' lengths before it. A function's census finds its body's end and its part of
each list by rank (`popcnt` under a mask), counts names 16 a turn by one `sub $4,(mem)` each, whose borrow gives each
name's first occurrence (so no table is cleared), reads each distinct name's word once, and chooses the five greatest.

It also fixes main's lane mask: `BUSTER_TAPE_CENSUS_LANES(n)` read 260 names left as 4 lanes, skipping names in bodies
of 256 names or more. That changes homes in a few large functions: against main, objects differ only in `sqlite3.o`
(`sqlite3_str_vappendf`, `sqlite3BtreeOpen`, `analyzeOneTable`, `jsonLookupStep`, `jsonMergePatch`) and musl's
`floatscan`, `regexec`, `vfscanf`. Lua's 33 objects are byte-identical to main's, so `luaV_execute` keeps `ra`,
`base`, `ci`, `pc`, `i`.

Candidates (m3–m15, m18; user Mcycles, main in the same hold): cand1 −0.70, cand3 −0.62, cand6 −0.49/−0.64, cand8
−0.32, cand9 −0.35, cand10 −0.21/−0.51, cand11 −0.53/−0.63/−0.52, cand12 −0.53. Noise between holds is ±0.15–0.3 M;
cand11 was best head to head (m18: main 73.17, cand3 73.07, cand11 72.65, cand12 72.85) and is the change.

Skipping the census in loop-free bodies (cand13h, m16/m17: 1,817 of 2,674 functions) gave no compile gain
(72.66 vs 72.71) and made the musl workload +0.9% and Lua's `arithmetic` +0.9% slower: rejected.

## At main c968022b

| sweep | revert2 | main2 | final | final3 | final5 |
| --- | ---: | ---: | ---: | ---: | ---: |
| m19 (16 rounds) | 69.870 | 73.400 | 73.123 | | |
| m20 | 69.989 | 73.514 | 72.942 | | |
| m21 | 69.944 | 73.729 | 73.041 | 73.214 | |
| m22 | 69.857 | 73.432 | 73.014 | 72.959 | 72.986 |

Instructions: revert2 166.57 M, main2 174.23 M, final5 173.89 M. So the homes cost ≈ 3.5–3.7 M cycles at
c968022b, and the change takes 0.3–0.7 M of it (≈ 0.45 M by the four holds' mean).

`final` allocated the scan's six lists a span each; spans are page aligned, so a small unit wrote seven more pages
(m20's G1: an empty unit ×500 75.91 ms against main2's 74.61). `final3` put them in one span placed by each window's
length, which cost `sqlite3.c` 27 faults more (its windows' lists moved with every window). `final5` places the names
after the window's blocks, a long window's marks and closers where the longest window's would be, and the census's
two lists after the closers. Page faults a compile (container, mean of 10–40): sqlite3.c main2 2,248 / final5 2,245;
empty unit 166.2 / 169.1; one-function unit 188.3 / 190.2; Lua's `lvm` 773.9 / 780.5, `lzio` 499.6 / 503.3. The
remaining 2–7 pages of a small unit are not yet explained (see "Open").

G1's compile (m22, task-clock ms, medians of 11; musl 5): sqlite direct 18.43 / revert2 14.56 / main2 15.22 /
final5 15.18; Lua 54.39 / 40.07 / 40.53 / 41.31; empty ×500 74.26 / 71.67 / 73.99 / 76.67; musl 1,098.7 / 989.3 /
1,009.0 / 1,023.6. Every compile stays well under the direct path's. m22's final3 rows (Lua 56.29 ms, musl 1,050)
were kernel time of that executable file's pages, not its code: `filefx.txt` shows the same bytes from a fresh copy
compiling at main's speed after the first round, and the host was in swap (8 GB swap full, zswap 6.8 GB). The
small-unit rows of final5 (+0.8 ms Lua, +2.7 ms empty ×500, +14.5 ms musl) are within what that host state moves
between holds, but they are on the wrong side and need a quiet-host rerun.

## Run time (m19, medians of 21, against the direct path's build c84011a1)

| program | main2 | final |
| --- | ---: | ---: |
| Lua `calls` | −15.0% | −10.4% |
| Lua `arithmetic` | −11.2% | −11.3% |
| musl workload | −2.6% | −2.6% |
| Lua `closures` | −16.3% | −16.2% |
| Lua `strings` | −20.5% | −20.7% |
| Lua `tables` | −22.1% | −23.8% |
| `speedtest1` | −19.7% | −19.5% |

Every output is the same (verification hash 1248168 a7fa3957…, the Lua hashes, musl 977155734192). `final`'s and
main2's Lua binaries are byte-identical, so `calls`' gap is the file, not the code: identical binaries in different
tmpfs files ran `calls` at 158.9, 164.3 and 167.4 M cycles, so a `calls` difference under ~5% is no evidence; musl
and `arithmetic` repeat within 0.03–0.2%. `final3`'s and `final5`'s Lua, `speedtest1` and musl programs are
byte-identical to `final`'s (`programs-final3.sha256`, `programs-final5.sha256`), so these rows stand for them.

## Gates

- `test-tape`: passes on final5 (container).
- G2 (`tools/ci/compile-count.sh check` on sqlite3.c, final5): base 23,862,924, change 23,845,633, −0.072%.
- `-DBUSTER_TAPE_HOME_CHECK` build over Lua's units, `sqlite3.c`, `speedtest1` and musl's (1,390 units): main's
  verdicts, no trap, objects identical to the plain build's; a planted misuse traps.
- Planted faults: 21 in the scan and the census, each caught by `test-tape` (`faults-final2.tsv`, on final2; the
  `run-carry` and `lanes` rows there are the first plantings, which failed to build or planted main's bug: replanted,
  both are caught). Not rerun on final5, whose change is only where the lists are placed.
- MSan `test-tape` passed on an earlier base; **MSan and ASan on final5 were not run** before the handoff.

## Where the rest goes

Estimates from exact loop-turn counters (the G2-instrumented build) and perf samples, old base: the census ≈ 0.87 M
cycles (≈ 325 a function, 2,674 functions), the scan ≈ 0.49 M (≈ 42 a block of 64 tokens), the homes' machinery with
the census off ≈ 1.2 M, homes in use ≈ 0.7 M (≈ 13–17 K more branch misses, 8 K of them outside the census). The
operand home test costs instructions but no cycles; `HOME_TAKE` in branch form and `tape_x_rb_local` gave no
measurable cycles.

## Open

1. MSan and ASan `test-tape` on the final change.
2. A quiet-host rerun of G1's small units (empty, Lua, musl), and the 2–7 extra page faults a small unit takes.
3. The ≈ 3 M cycles still over pre-homes: the census and scan are ≈ 1.3 M of it; the larger part is the homes'
   declaration and frame work, which the knock-outs locate but no candidate moved.
4. Pre-existing on main: the census counts `aligned` inside `__attribute__((aligned(16)))` as a name; harmless, it can
   waste a slot when a body names it three times.

## Takeover: main 16319d60, the gather masked again (m23, m24, 2026-12-06 evening)

A second session took [buster#4327](https://github.com/buster14a/buster/pull/4327) over, merged main 16319d60 into it
(buster 6d13c315, `pr3`; the first census now marks setjmp's family in a piped compile too, by main's `special_ids`)
and found the small unit's extra faults:

- **One page, gone:** the change had made the census's bindings gather unmasked and zeroed 16 bindings past the
  identifier slots at each init for its padding lanes: the bindings span's last page. Main's masked gather is back
  and the span is main's size (buster 490ab5a7, `pr4`). Found in the container with `scripts/local/`: a gdb script
  stops at `exit_group` and `resident.c` lists each mapping's present pages (`/proc/PID/pagemap`); diffed against
  main's build, then each new page `mprotect`ed under gdb to trap its first writer.
- **One page stays:** the scan's own blocks (its init scans an empty window, then every refill), which every unit
  writes. A window over 512 tokens also writes its marks' and closers' pages at the far places (`lzio` in the
  container); placing them by each window's length is what cost `sqlite3.c` 65 faults (m21).

Page faults a compile on the 9700X, Release, `perf stat -r 40`, six rotated rounds (`scripts/fx.sh`, `logs/fx.log`;
every round gave the same count): empty unit main3 142 / pr3 144 / pr4 142; Lua `lzio` 227.2 / 231.2 / 229.2.

G1's compile under the lock while the host did not swap (`pswpin`/`pswpout` flat through every hold, `logs/m23.log`,
`logs/m24.log`), task-clock ms, medians of 21 rounds (musl 9), CPU 2:

| hold | unit | main3 | pr3 | pr4 |
| --- | --- | ---: | ---: | ---: |
| m23 | empty ×500 | 80.80 | 79.56 | |
| m23 | Lua (33) | 41.42 | 40.92 | |
| m23 | `sqlite3.c` | 14.97 | 14.83 | |
| m23 | musl (1,355) | 934.24 | 931.24 | |
| m24 | empty ×500 | 73.20 | 74.52 | 77.65 |
| m24 | Lua (33) | 37.37 | 37.61 | 37.83 |
| m24 | musl (1,355) | 926.74 | 930.63 | 927.93 |

The two holds disagree on the small units by more than the trees differ (main3's empty ×500 is 80.8 ms in one and
73.2 in the other), and m24's pr4 empty row is mostly kernel time (cycles:k +7.1%, cycles:u +2.6%) while `fx.sh`, run right
after, shows pr4's faults equal to main's. Most likely the state of a freshly built executable file (as `filefx.txt`
saw for final3), not the code; not proven. Within ±1–4% on the small units, the change does not regress them; m22's "wrong side" rows are not
reproduced. `sqlite3.c`'s compile over eight placements, 16 rounds: m23 main3 74.787 / pr3 74.047 user Mcycles
(−0.99%); m24 main3 73.927 / pr4 73.387 (−0.73%); instructions −0.15% / −0.17%.

Gates on 490ab5a7 (container): `test-tape --cross-check` plain, under ASan (`BUSTER_SANITIZER=address`) and under
MSan (`memory`) all pass (`results/local/test-tape-*-490ab5a7.log`); G2 against main 16319d60: 23,877,483 →
23,860,193 (−0.072%), passed (`results/local/compile-count-490ab5a7.txt`).

Still open: the ≈3 M cycles over pre-homes (item 3 of "Open"); `lzio`'s 2 faults (≈7 K cycles of its 5 M).
