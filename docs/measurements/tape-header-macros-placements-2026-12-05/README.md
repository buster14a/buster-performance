# Deferred macro bodies on tape over eight code placements (#4037, #4038)

Ryzen 7 9700X, December 5, 2026. More measurements of
[buster#4037](https://github.com/buster14a/buster/pull/4037) (defer single-line macros in project headers) and
[buster#4038](https://github.com/buster14a/buster/pull/4038) (defer simple quoted macro bodies), after
[tape-header-macros-2026-12-03](../tape-header-macros-2026-12-03/README.md). That record used the PRs' own base
(`0401fd14`), wall time from three copies of a single code placement, and Lua, musl's string directory and SQLite only.
This one adds:

- the **current main** as base and each PR **merged into it**, and both together;
- **eight placements** of `c_tape.c`'s code for every build (`./build.sh shifts`, 0 to 3,696 bytes), every build
  run twice at each placement (in order, then reversed), each run its own hold of the lock;
- user and kernel cycles, user instructions and branch misses (`perf stat`) as well as wall time;
- the **RAD Debugger's five units** and a one-function unit with the default predefines;
- a **census** of how many deferred #defines each unit later reads anyway;
- a per-function profile of base and #4038 on SQLite and RAD.

| Build | Commit (local merge on benchpress) | What |
|---|---|---|
| base | `8ebde6365bbff4d62e38be1996b6e87b2ec5bd7d` | `main` |
| p37 | `2e32a056` | `main` + #4037's head `4cb5edcb6786c5e1fe9b1f4abf72a97bb1a4a017` |
| p38 | `3255f99f` | `main` + #4038's head `0bba3d4f4f856cd9f3e79e72d36310158791a49e` |
| both | `cf9c2015` | `main` + both heads |

Both PRs merged into `main` and with each other without conflicts ([commits](9700x/commits.txt), with their trees).
Release builds by `./build.sh` (Clang 23.1.4 staged for the 9700X job), `BUSTER_HOST_ARCH=znver5`,
`BUSTER_DEBUG_INFO=0` ([build logs](9700x/), [binaries' hashes](9700x/binaries.txt)).

## Results

Each cell is the mean over the eight placements of that placement's ratio to base (each build's two runs averaged),
with a 95% t interval over the placements. Bold: the interval excludes zero.

| Source set (one run) | Build | Wall | User cycles | User instructions |
|---|---|---:|---:|---:|
| RAD Debugger, 5 units, 24 rounds | #4037 | +0.07% (−0.18 to +0.31) | +0.15% (−0.11 to +0.42) | −0.03% |
| | #4038 | +0.19% (−0.02 to +0.39) | **+0.18% (+0.03 to +0.32)** | −0.12% |
| | both | +0.04% (−0.19 to +0.27) | +0.13% (−0.07 to +0.33) | −0.15% |
| SQLite amalgamation, 190 rounds | #4037 | +0.12% (−0.25 to +0.49) | +0.07% (−0.18 to +0.33) | +0.01% |
| | #4038 | **+0.28% (+0.01 to +0.55)** | **+0.35% (+0.16 to +0.54)** | −0.02% |
| | both | +0.36% (−0.05 to +0.77) | **+0.32% (+0.04 to +0.59)** | −0.02% |
| Lua 5.4.8, 34 files, 64 rounds | #4037 | **−2.44% (−2.65 to −2.23)** | **−3.53% (−3.78 to −3.28)** | −4.40% |
| | #4038 | **−0.25% (−0.44 to −0.06)** | **−0.38% (−0.54 to −0.21)** | −1.34% |
| | both | **−2.93% (−3.03 to −2.84)** | **−4.20% (−4.27 to −4.13)** | −5.87% |
| musl `src/string`, 72 files, 120 rounds | #4037 | **−0.81% (−0.97 to −0.65)** | **−2.39% (−2.68 to −2.11)** | −3.98% |
| | #4038 | **−2.07% (−2.35 to −1.78)** | **−6.56% (−6.96 to −6.17)** | −14.52% |
| | both | **−2.87% (−3.11 to −2.64)** | **−8.99% (−9.62 to −8.35)** | −18.40% |
| `int sum(int a,int b){return a+b;}`, default flags, 7,000 rounds | #4037 | −0.05% (−0.15 to +0.05) | +0.03% (−0.14 to +0.20) | +0.22% |
| | #4038 | **−3.00% (−3.22 to −2.79)** | **−13.63% (−14.07 to −13.20)** | −35.20% |
| | both | **−3.15% (−3.33 to −2.97)** | **−14.25% (−14.83 to −13.68)** | −34.68% |

Per compile at base (medians of a run divided by its rounds): the five RAD units 108.4 ms, SQLite 12.59 ms, Lua's 34
files 38.9 ms, musl's 72 string files 22.6 ms, `sum.c` 0.216 ms. Kernel cycles (process start, page faults, file
reads) didn't move in any set; they are 62% of the musl set's cycles and 72% of `sum.c`'s, so a user-cycle saving
shows up there as a much smaller wall-time change. Full reports, kernel cycles and branch misses:
[RAD](reports/rad.txt), [SQLite](reports/sqlite.txt), [Lua](reports/lua.txt), [musl string](reports/string.txt),
[sum.c](reports/sum.txt).

Against the earlier record (same machine, older base, one placement): #4037's Lua −2.20% and musl −0.81% hold
(−2.44%, −0.81%), and its SQLite −0.22% was noise (+0.12%, interval across zero). #4038's musl −1.17% is −2.07% here,
its Lua −0.60% is −0.25%, its `sum.c` −2.56% is −3.00%, and its SQLite +0.29% is confirmed (+0.28%, +0.35% user cycles).

## Where the deferred macros go

`census.patch` (on `both`, built apart; measurement only) counts each unit's #define lines by where they stand, how
many were deferred, and how many of those were read later anyway (a use, or a project header's redefinition).
"Quoted" are lines with a `"` (#4038's). [Raw counts](9700x/census/) (each compile also prints a line of zeros from a
second process, which the sums ignore.)

| Unit or set | Project-header #defines | deferred | read later | System and predefines #defines | deferred | read later | quoted deferred / read |
|---|---:|---:|---:|---:|---:|---:|---:|
| RAD `metagen_main.c` | 790 | 268 | 174 (65%) | 7,953 | 7,631 | 900 | 291 / 1 |
| RAD `raddbg_server_main.c` | 826 | 302 | 184 (61%) | 11,660 | 11,175 | 951 | 316 / 1 |
| RAD `radbin_main.c` | 1,385 | 465 | 300 (65%) | 7,966 | 7,643 | 905 | 291 / 1 |
| RAD `lnk.c` | 1,461 | 566 | 401 (71%) | 7,993 | 7,668 | 906 | 309 / 19 |
| RAD `raddbg_main.c` | 2,750 | 967 | 390 (40%) | 24,514 | 24,013 | 1,229 | 390 / 4 |
| SQLite (2,565 in the main file) | 0 | 0 | 0 | 3,171 | 3,026 | 637 | 90 / 0 |
| Lua, 34 files | 14,314 | 12,017 | 3,025 (25%) | 44,423 | 42,972 | 5,051 | 3,423 / 39 |
| musl string, 72 files | 6,484 | 5,752 | 492 (9%) | 34,200 | 33,552 | 167 | 6,482 / 0 |
| `sum.c` | 0 | 0 | 0 | 415 | 406 | 0 | 90 / 0 |

#4037 pays where a project's headers define much that a unit doesn't use (Lua's `l*.h`, musl's internal headers).
The RAD Debugger's unity units read 40% to 71% of what it defers, and gain nothing. Each deferred line then costs a
scan now and the full read later, and RAD's few hundred deferrals a unit are small against 108 ms. SQLite has no
project headers. #4038's deferrals are almost never read: 90 a unit are the predefines' (the printf formats), the
rest system headers' (RAD) and a few project headers', and the change pays most where the predefines are a large part
of the unit.

## SQLite and RAD under #4038

#4038 runs 0.02% fewer instructions on SQLite (33 K a compile) and 0.12% fewer on RAD (2 M a round of the five units), yet 0.35% and 0.18% more user
cycles, at all eight placements for SQLite (+0.14% to +0.76%). A `perf record` of base and p38 at placement 0
([reports](9700x/prof/), [SQLite](reports/sqlite-profile-p38-minus-base.txt), [RAD](reports/rad-profile-p38-minus-base.txt)
sorted by the change in samples) doesn't find the PR's code among the changes: the samples moved between functions it
doesn't touch (SQLite: `front_lex_text` −152, `tape_cc_call` −104, `tape_cc_reduce` +99, `front_lex_plain` +84 of
~38,000), each within a few times its counting noise. The hot functions sit 896 bytes later within `c_tape.c`'s code
in p38 (`nm`: `front_lex_text` 0x…6960 → 0x…6ce0, `tape_cc_reduce` 0x…db20 → 0x…dea0; 1,952 bytes in the code's second
copy), a move the placements don't vary, since they shift the unit's code as a whole. So the cost is probably code layout within the unit
rather than the PR's work, but these runs can't separate the two.

## Correctness checks

Every unit of every set, normal and `-g`, compiled by each build (placement 0) with `BUSTER_TEST_TAPE_BAILS` set: all
exited 0, none left the tape path, and every object was byte-identical to base's
([summaries](9700x/objects/): RAD 10, SQLite 2, Lua 68, musl string 144, `sum.c` 2 objects).

## Method

- [`setup.sh`](scripts/setup.sh): clone, merges, inputs, unit lists ([RAD](9700x/list-rad.txt),
  [SQLite](9700x/list-sqlite.txt), [Lua](9700x/list-lua.txt), [musl string](9700x/list-string.txt),
  [sum.c](9700x/list-sum.txt)), the four builds with `./build.sh shifts --config Release DIR c_tape.c 0 528 1056 1584
  2112 2640 3168 3696`, and the census build. The RAD Debugger kit (`raddebugger-tape-5b0d5f6`, from
  [tape-rad-9700x-2026-12-01](../tape-rad-9700x-2026-12-01/)) and Lua 5.4.8 are copies of #3743's; SQLite and musl
  come from the frozen `preprocessor-391e729af658` corpus. Lua and musl use the earlier record's flags exactly.
- [`measure.sh`](scripts/measure.sh): every build's eight placements run the list once uncounted (each its own hold),
  then at each placement the builds run in order and reversed, each run `taskset -c 2 perf stat -e
  cycles:u,cycles:k,instructions:u,branch-misses:u ./runset LIST COMPILER ROUNDS` in its own hold of the lock, with
  `/proc/loadavg` and the busiest processes before and after it ([host logs](9700x/sweep/)). `runset`
  ([source](scripts/runset2.c)) spawns one process per compile and reports the elapsed time. No other process was
  busy as any hold was taken (`exclusive.txt` and `warmup.txt` have no `busy` lines); other sessions' runs only
  waited for the lock.
- [`report.py`](scripts/report.py) makes the reports from each `rows.txt`:
  `python3 scripts/report.py 9700x/sweep/rad/rows.txt base p37 p38 both`.
- [`objects.sh`](scripts/objects.sh), [`census.sh`](scripts/census.sh) ([patch](scripts/census.patch)),
  [`checks.sh`](scripts/checks.sh), [`run-all.sh`](scripts/run-all.sh) and [`prof.sh`](scripts/prof.sh) are the
  other steps, as run.
