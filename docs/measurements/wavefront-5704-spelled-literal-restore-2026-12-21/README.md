# Spelled literals restored from source that left L2 (buster#5704)

2026-12-21, Ryzen 7 9700X (`benchpress`), every build and run under `exclusive.sh` (owner `claude-5704`).
Issue: [buster14a/buster#5704](https://github.com/buster14a/buster/issues/5704) (Part of
[#4961](https://github.com/buster14a/buster/issues/4961)), filed from the
[M0 table census](../wavefront-4961-m0-table-census-2026-12-21/).

**Verdict: go for the batched eight-wide decode; no-go for prefetch and for the four-wide in-register decode.**
Main `2bca995` against the branch ([PR](https://github.com/buster14a/buster/pull/5733)), four placements each, 15
interleaved rounds: `raddbg_main.c` reads 0.9860 of main's user cycles (-2.14 M a compile, 2.87% fewer instructions),
`sqlite3.c` 0.9948 and `radbin_main.c` 0.9989, with identical objects; a cold compile takes 0.988 of main's wall time
on `raddbg_main.c` and 0.994 on `sqlite3.c`.

## The question

[#5448](https://github.com/buster14a/buster/issues/5448) keeps a suffixless leading-zero integer constant and a
nonnegative plain or `L` character constant as a `WF_TOK_SPELL` token whose data is its source offset, and
`wf_restore_spelled_ints_range` (`c_wavefront_pp.c`) turns each back into `WF_TOK_INT` before lowering by calling
`wf_pp_spell_lit_value_cold` once per token, which reads the spelling back from the source. On `raddbg_main.c` that is
107,251 calls a compile, and the two functions take 2.60% of user cycles and 3.72% of user instructions (stock profile
below). The issue's gate: count the spelled tokens restored a compile on both units, then A/B candidate 1 (prefetch the
spellings ahead of the walk) and candidate 2 (decode them in vector registers) on the 9700X with a same-build control;
go if `raddbg_main.c` user cycles fall by more than about 0.4% and `sqlite3.c` is not slower.

## Trees, drivers and inputs

| tree | what | `c_wavefront_pp.c` sha256 |
| --- | --- | --- |
| `stock` | main `095f413` (its `c_wavefront_pp.c` is byte-identical to `2bca995`'s) | `dbaaea36…` |
| `count` | `stock` + [`src/count_patch.py`](src/count_patch.py) (`-DBUSTER_WF_SPELL_CENSUS`: counters, printed at exit) | `6b63655e…` |
| `exp` | `stock` + [`src/exp-c_wavefront_pp.diff`](src/exp-c_wavefront_pp.diff) + [`src/exp-wf_cc.diff`](src/exp-wf_cc.diff) | `3b1bc575…` |
| `fbase` | main `2bca995` | `dbaaea36…` |
| `fhead` | `2bca995` + the branch's `c_wavefront_pp.c` ([PR](https://github.com/buster14a/buster/pull/5733)) | `1ecc7788…` |

`exp` keeps every arm in one executable: `wf_restore_spelled_ints_range` reads a mode word, and the driver sets it from
the last two digits of its name (`cc-m32` runs mode 32), so arms are symbolic links to one file. Modes: 0 the stock walk;
1, 2, 4 the stock walk plus `prefetcht0` of the spellings 64, 128 or 256 tokens ahead (candidate 1); 16 the four-wide
in-register decode per 16-token group (candidate 2, first form); 18 = 16 with prefetch 2; 32 the batched eight-wide
decode (candidate 2, second form, the branch's code).

Builds: [`scripts/build.sh`](scripts/build.sh), the guide's static `buster-wf-cc` line with CI's clang 23.1.4
(`-O3 -g -march=znver5`); [`scripts/mkfinal.sh`](scripts/mkfinal.sh) builds a tree at four placements of its hot
sections (`-DBUSTER_WF_HOT_PAD_BYTES=0/16/32/48`). Driver sha256: `cc-stock` `79fda002…`, `cc-count` `f9799a50…`,
`cc-exp` `0dafac6d…`; the final drivers' are in `out/queue6.log`.

Inputs ([`scripts/corp.sh`](scripts/corp.sh)): `raddbg_main.c` and `radbin_main.c` of RAD Debugger `5b0d5f67`, with
the arguments of the earlier RAD records, and `sqlite3.c` of the 9700X corpus `preprocessor-391e729af658`
(`-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`). Objects: `raddbg_main.o` `0204d011afae5bc7` 7,709,336 bytes,
`sqlite3.o` `4bc9089212ac7ebf` 1,574,576 bytes, identical in every arm of the census and the same-executable A/Bs
(each A/B log lists them); the final A/B's are in its section.

## Census: what the walk restores

[`out/raddbg.count.txt`](out/raddbg.count.txt), [`out/sqlite.count.txt`](out/sqlite.count.txt) (census driver; its
objects are identical to the stock driver's):

| counter | `raddbg_main.c` | `sqlite3.c` |
| --- | ---: | ---: |
| `wf_pp_spell_lit_value_cold` calls | 107,251 | 7,113 |
| tokens restored by the walk | 107,249 | 7,087 |
| on the 64-byte line of the previous one | 63,491 (59%) | 2,075 (29%) |
| within 4 KiB of the previous one | 98,273 (92%) | 5,080 (72%) |
| 64-token blocks scanned / with a spelled token | 97,677 / 18,794 | 11,192 / 2,745 |
| 16-token groups with a spelled token | 41,884 (2.56 tokens each) | 4,411 (1.61 each) |
| `0x` + 1 to 8 hex digits (`hex_len_3` … `hex_len_10`) | 104,709 | 5,331 |
| plain one-character constant (`'c'`) | 2,076 | 1,495 |
| simple escape (`'\n'`) | 419 | 99 |
| two-digit octal | 17 | 11 |
| other integer spelling | 26 | 26 |
| `0x` + 9 or 16 digits (`hex_len_11`, `hex_len_18`) | 2 | 125 |

`hex_len_N` counts the identifier run from `0x`, so `hex_len_10` is eight digits; none of those had bit 31 set. The
shapes the vector decode takes (`0x` and 1 to 8 digits under 2^31, ended by a byte that is no identifier character, or a
plain constant without a backslash) are 106,785 of `raddbg_main.c`'s 107,249 (99.6%) and 6,826 of `sqlite3.c`'s 7,087
(96.3%); the rest keep the cold function.

## The stock walk's cost

Stock driver, 200 (`raddbg`) or 600 (`sqlite`) cold compiles on CPU 2, period 400,009 cycles / 1,000,003
instructions ([`scripts/profile.sh`](scripts/profile.sh); `out/*.profile.{cycles,instructions}.txt`):

| | `raddbg` cycles:u | `raddbg` instructions:u | `sqlite` cycles:u | `sqlite` instructions:u |
| --- | ---: | ---: | ---: | ---: |
| `wf_pp_spell_lit_value_cold` | 1.82% | 2.61% | 0.72% | 0.53% |
| `wf_restore_spelled_ints_range` | 0.78% | 1.11% | 0.64% | 0.42% |
| both | 2.60% | 3.72% | 1.36% | 0.95% |

The census says the spellings are mostly close together (92% within 4 KiB), and the A/Bs below say L2 read misses
(`l2_cache_req_stat.ls_rd_blk_c`) move by under 0.4% in every arm: the cost is the per-token scalar work (about 18 M
of a `raddbg` compile's 483 M user instructions, some 170 a restored token), not waiting for the lines.

## A/B method

[`scripts/ab3.sh`](scripts/ab3.sh) (`ab2.sh` is the same with the summary's base fixed to `m00`): interleaved cold
compiles on CPU 2 (`env -i setarch -R taskset -c 2`) under `perf stat -r REPS` (cycles:u, cycles:k, instructions:u, L2
read misses); every round copies the drivers afresh to tmpfs, so each round is one placement of each driver's pages,
rotates the arm order, and runs each arm once uncounted first; every run's exit status is checked and every arm's
object compared with the first's. [`scripts/ab_summary2.py`](scripts/ab_summary2.py) gives the median over rounds and,
for user cycles, the median, least and most per-round ratio to the base arm measured in the same round.

The first A/B ([`out/stk.ab1.ab.txt`](out/stk.ab1.ab.txt), `scripts/ab.sh` with drivers made by
`scripts/setknob.py`, 9 rounds of `sqlite3.c`; the table's name lost its unit) is **not valid**: each arm was its own
file, and separate copies of one executable land on different pages. Arms `m01`, `m02` and `m04` run the same
code, 103.38 M instructions each within 500 of one another, yet `m02` read 1.0106 of `m00`'s cycles and `m01` 1.0020.
`ab2.sh` replaced it: arms share one file, so a mode is the only difference. For two different executables (main and
the branch, below) each was built at four placements and the ratio taken per placement.

## Candidate 1 and the four-wide decode (`ab2`, 15 rounds)

[`out/raddbg.ab2.ab.log`](out/raddbg.ab2.ab.log) (5 runs an arm a round),
[`out/sqlite.ab2.ab.log`](out/sqlite.ab2.ab.log) (15); base `stk`, the stock driver (its own file), and `m00`, the
stock walk inside the experiment's driver, is the same-build control. This driver was `queue3.sh`'s build, before mode
32 existed; `ab3` below ran the final one (`cc-exp` above), so its `m00` and `m16` are new measurements:

| arm | `raddbg` cycles:u | ratio [min, max] | instr:u | `sqlite` cycles:u | ratio [min, max] | instr:u |
| --- | ---: | --- | ---: | ---: | --- | ---: |
| `stk` stock driver | 154,673,220 | 1 | 1 | 45,499,768 | 1 | 1 |
| `m00` stock walk | 154,463,386 | 0.9986 [0.9963, 1.0019] | 1.0009 | 45,377,314 | 0.9977 [0.9898, 1.0019] | 1.0003 |
| `m01` prefetch 64 ahead | 154,734,737 | 1.0005 [0.9966, 1.0048] | 1.0046 | 45,518,188 | 1.0008 [0.9933, 1.0060] | 1.0020 |
| `m02` prefetch 128 ahead | 154,767,419 | 1.0001 [0.9963, 1.0042] | 1.0046 | 45,543,712 | 1.0009 [0.9925, 1.0037] | 1.0020 |
| `m04` prefetch 256 ahead | 154,794,412 | 1.0008 [0.9968, 1.0098] | 1.0046 | 45,561,446 | 1.0014 [0.9922, 1.0038] | 1.0020 |
| `m16` four-wide decode | 154,114,383 | 0.9975 [0.9938, 1.0017] | 0.9768 | 45,325,306 | 0.9961 [0.9877, 0.9997] | 0.9961 |
| `m18` four-wide + prefetch 128 | 154,222,343 | 0.9976 [0.9942, 1.0004] | 0.9798 | 45,464,686 | 0.9998 [0.9900, 1.0033] | 0.9975 |

- **Prefetch: no-go.** Against the same-build control `m00`, every distance adds 0.37% of `raddbg`'s instructions
  (0.17% of `sqlite`'s) and reads 0.15% to 0.22% *more* user cycles on `raddbg`, 0.31% to 0.37% more on `sqlite`;
  L2 read misses stay within 0.3% in every arm.
- **Four-wide in-register decode: no-go.** Against `m00` it reads 0.9989 (`raddbg`) and 0.9984 (`sqlite`) although it
  removes 2.4% of `raddbg`'s instructions. A run with branch counters ([`out/raddbg.br.ab.log`](out/raddbg.br.ab.log),
  9 rounds; columns there are cycles:u, instructions:u, branch-misses:u, branches:u under the summary's fixed labels)
  shows it removes 6.1% of branches (68.76 M to 64.55 M) and 15,200 of 1,263,000 mispredicts, for 0.26% of cycles. Its
  profile ([`out/raddbg.m16.profile.txt`](out/raddbg.m16.profile.txt), annotated walk in
  [`out/raddbg.m16.annotate.txt`](out/raddbg.m16.annotate.txt)) puts 2.48% of cycles in the walk where `m00` spends
  2.35% in the walk and the cold function together
  ([`out/raddbg.m00.profile.txt`](out/raddbg.m00.profile.txt)): each 16-token group's 2.56 literals pay one serial
  chain (four 16-byte loads, byte-class masks, mask-to-vector moves, shuffles, `popcnt`, index arithmetic, a second
  shuffle, `maddubs`), mostly on partial four-lane chunks, so the chain is as long as the scalar calls it replaced.

## The batched eight-wide decode (`ab3`, 15 rounds, same executable)

The second form gathers first and decodes later: the walk compresses each 16-token group's spelled offsets and token
positions (`vpcompressd`) into two 64-entry buffers, and `wf_spell_decode_batch` decodes eight literals a zmm register,
one per quadword lane (its bytes 0 to 7 and 3 to 10 loaded as two quadwords), with one short chain per eight literals
that the out-of-order window overlaps with the next batch's loads; lanes of other shapes call the cold function.

[`out/raddbg.ab3.ab.log`](out/raddbg.ab3.ab.log), [`out/sqlite.ab3.ab.log`](out/sqlite.ab3.ab.log), base `m00`:

| arm | `raddbg` cycles:u | ratio [min, max] | instr:u | `sqlite` cycles:u | ratio [min, max] | instr:u |
| --- | ---: | --- | ---: | ---: | --- | ---: |
| `m00` stock walk | 154,334,054 | 1 | 1 | 45,461,408 | 1 | 1 |
| `m16` four-wide decode | 153,995,961 | 0.9980 [0.9891, 1.0006] | 0.9759 | 45,409,098 | 0.9994 [0.9947, 1.0039] | 0.9958 |
| `m32` batched eight-wide | 151,965,445 | **0.9847** [0.9798, 0.9875] | 0.9705 | 45,223,374 | **0.9944** [0.9935, 1.0157] | 0.9923 |

`m32` clears the gate on both units: -1.53% of `raddbg`'s user cycles in every one of 15 rounds, -0.56% on `sqlite`
(round 13 read 1.0157; rounds 13 to 15 read about 2.5% higher in all three arms, a change of the host's, not of an
arm's).
Profiles ([`scripts/profile2.sh`](scripts/profile2.sh)): on `sqlite`
([`out/sqlite.m32.profile.txt`](out/sqlite.m32.profile.txt) against
[`out/sqlite.m00.profile.txt`](out/sqlite.m00.profile.txt)) the walk (`wf_restore_spelled_ints_batched` 0.56%),
`wf_spell_decode_batch` (0.16%) and the cold function (0.07%) take 0.79% of cycles where the stock walk and the cold
function took 1.54%. On `raddbg` ([`out/raddbg.m32.profile.txt`](out/raddbg.m32.profile.txt), the decode annotated in
[`out/raddbg.m32.annotate.txt`](out/raddbg.m32.annotate.txt)) they take 0.66%, 0.43% and 0.01%, 1.10% of 152.5 M
cycles a compile (1.7 M), where `m00`'s walk and cold function took 2.35% of 155.0 M (3.6 M).

## Main against the branch (`fin`)

`fhead` against `fbase`, each built at four placements of its hot sections (`scripts/mkfinal.sh`;
`wf_bench --check-placements` passes for both sets: 5 of 5 hot symbols at four distinct `addr & 0xfff`), all eight
drivers interleaved in one `ab3.sh` hold a unit (15 rounds; 5, 15 and 10 runs an arm a round), and head divided by
base at the same placement in the same round ([`scripts/fin_summary.py`](scripts/fin_summary.py);
[`out/fin_summary.txt`](out/fin_summary.txt), `out/*.fin.ab.{log,txt}`, `out/queue6.log`):

| unit | placement 0 | 16 | 32 | 48 | geometric mean | 60 rounds: median [min, max] | instructions:u |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| `raddbg_main.c` | 0.9853 | 0.9858 | 0.9860 | 0.9870 | **0.9860** | 0.9859 [0.9734, 0.9917] | 0.9713 |
| `sqlite3.c` | 0.9929 | 0.9954 | 0.9953 | 0.9955 | **0.9948** | 0.9943 [0.9773, 1.0056] | 0.9927 |
| `radbin_main.c` | 0.9976 | 0.9999 | 0.9985 | 0.9998 | **0.9989** | 0.9990 [0.9883, 1.0095] | 0.9969 |

- `raddbg_main.c`: 154.40 M to 152.26 M user cycles a compile (mean of the four placements' medians, -2.14 M) and
  483.75 M to 469.88 M instructions (-13.86 M); every one of 60 paired rounds reads below 0.992. Main's own four
  placements span 0.9997 to 1.0016.
- `sqlite3.c`: 45.53 M to 45.27 M cycles (-0.25 M), 103.18 M to 102.42 M instructions; main's placements span 0.9981
  to 1.0030, so a placement alone moves this unit about as much as the change.
- `radbin_main.c`: 42.97 M to 42.90 M cycles, 124.57 M to 124.19 M instructions (-0.38 M): fewer spelled literals,
  and a difference inside main's placement span (1.0000 to 1.0029), but not slower.
- Wall time, cold compiles (`wf_bench --pair`, 31 rounds, fresh tmpfs copies of `b00` and `h00`): `raddbg_main.c`
  32.121 ms against 32.514 (0.9879 after itself, 0.9873 after the other driver;
  [`out/raddbg.b00-h00.wall.txt`](out/raddbg.b00-h00.wall.txt)); `sqlite3.c` 8.719 ms against 8.769 (0.9944 after
  itself, 0.9947 after the other; [`out/sqlite.b00-h00.wall.txt`](out/sqlite.b00-h00.wall.txt)).
- Objects identical across all eight drivers: `raddbg_main.o` `99bc50325f910732` 7,709,336 bytes, `sqlite3.o`
  `4bc9089212ac7ebf` 1,574,576 bytes, `radbin_main.o` `7d5a098efd291e70` 1,086,920 bytes. `raddbg_main.o`'s hash
  differs from the earlier runs' `0204d011…` at the same size because RAD puts `__FILE__` in the object
  (`arena_alloc`): the earlier runs read the checkout under `5673-claude/`, these the copy under `5704-claude/`.

## Correctness

- Every arm of every A/B, the census driver and the final drivers write objects identical to the stock driver's on
  `raddbg_main.c` and `sqlite3.c` (`radbin_main.c` in the final A/B); the logs list each arm's hash.
- [`src/shapes.c`](src/shapes.c), 48 KB of generated literals (about 3,000 `0x`/`0X` constants of 1 to 9 and 13
  digits in mixed case up to `0x7FFFFFFF`, 557 character constants of which 53 escaped, octal and binary constants,
  201 of them stringized, and arrays that put literals at successive token positions), compiles to identical objects
  with the stock driver, every mode and the branch (cloud container; the generator was a one-off).
- [`src/edge.c`](src/edge.c), the decode's boundaries: hex constants at and above 2^31 and of 9 to 16 digits, suffixed
  neighbours, every escape form, multi-character and `L` constants, in macro bodies, `#if`, `sizeof`, `case` labels and
  under `#`, and a constant as the file's last bytes: main's driver, the branch's and every mode of the experiment's
  write identical objects (cloud container; clang rejects the file's duplicate `case` value, which the wavefront
  accepts on main as well, part of [#5564](https://github.com/buster14a/buster/issues/5564)).
- The branch: `wf_gates --arch vector` all pass (113.99 s); the repository's 312 `tests/**/*.c` give identical objects,
  exit statuses and messages against main; `single_return check` and `style check` clean.

## Rerun

On the 9700X, in a fresh directory holding buster trees `stock` (main), `count` (`python3 src/count_patch.py count`),
`exp` (the two `exp-*.diff`), `fbase` and `fhead`, a copy of the RAD Debugger checkout under `inputs/` and the
`scripts/`: `./queue1.sh` (stock and census builds, counts, stock profiles), `./queue3.sh` (`ab2`), `./queue5.sh`
(`ab3`, profiles), `./queue6.sh` (main against the branch) and `./queue7.sh`; each step takes one lock hold through
`lock.sh`. `queue3.sh` and `queue5.sh` start by moving the then-current experiment tree (`exp.new`) into place: with
the final `exp`, which has every mode, drop that step. `queue2.sh` is the invalid first A/B and `queue4.sh` the branch
counters and the `m00`/`m16` profiles. Results land in `res/`; `python3 scripts/fin_summary.py res/*.fin.ab.txt` gives
the final tables.

Not kept: the drivers, build trees and perf data (sha256 above and in the logs; the scripts rebuild them). `queue5`'s
first `raddbg` profile of `m32` read the RAD checkout from another session's directory, which that session removed while
the queue waited: its 200 compiles failed and `queue7` reran it on a copy under this directory.
