# Wavefront #5301: depfiles against clang on the corpora, and main vs head

buster PR "Part of #5301": depfiles list `__has_include` hits and guard-skipped headers, and `-MMD` treats headers entered from system headers as system headers. Base `main` is `a00a9e09`; arm `m8`.

| arm | commit | what |
|---|---|---|
| `p8` | `55818dde` | dep_extra, dep_sys |
| `p9` | `ef95c646` | + the flat `#if` evaluator declines short-circuited lines under `-MD` |
| `p10` | | + dep_sys computed in cold code (isolation build) |
| `p11` | `ff5076b8` | the PR head: hooks compacted into cold calls |

Builds: clang 23.1.8, `-O3 -march=znver5`, static, `wf_pad` at 0/1040/2112 (`SHA256SUMS`). Runs are on benchpress, one `exclusive.sh` grant per run.

## Depfile file sets against clang (`deps/deps.sh`)

Each unit is compiled with `buster-wf-cc` and with the 9700X's clang, under `-MD` and under `-MMD`, alone and (for Lua and musl) in one batch. File sets are compared after `realpath`, with clang's builtin headers compared by name.
- **Base binary** (`deps/*.txt`, first run): Lua, musl and sqlite3 match. RAD's five programs under `-MD` lack `headers/clang/arm_neon.h`, which xxhash.h probes with `__has_include` in a short-circuited `#if` operand, through a macro.
- **`p9`** (`deps/r3/`): Lua 33, musl 1,336, sqlite3 and RAD 5 all match, alone and in batches, under `-MD` and `-MMD`.
- **`p11`** (`deps/r4/`): sqlite3 matches. Musl ran from `/var/lib`, with the unit list rebuilt by `deps/musllist.sh` (1,337 units): every unit matches alone. In the batch, one `clone.c` differs, because two units of that name both write `clone.d`; `wf_gates`' list keeps one. The Lua and RAD trees under `~/buster-fast-bench` were deleted between runs, by another session. So I compared Lua 5.4.8 (git tag v5.4.8; 33 units) and RAD (a copy of the same tree) in a cloud container against clang 23.1.8: 66 Lua runs and 10 RAD runs, 0 differences.

## wf_gates on the head (`gates2.sh`, `gates2-logs/`)

All nine gates pass on `ff5076b8`: build, self, tile, ctest, sqlite, lua, musl, rad and san.

## Timing: main vs head

`p11` against main (`perf/logs/*_13.txt`, after-itself medians in ms):

| unit | main p0/p1040/p2112 | head p0/p1040/p2112 |
|---|---|---|
| hello | 0.288/0.287/0.297 | 0.298/0.301/0.302 |
| sqlite3.c | 8.495/8.504/8.527 | 8.533/8.521/8.519 |
| musl batch | 25.276/25.338/25.368 | 25.540/25.566/25.257 |

Whole-process counters (`perf stat`, `logs/pstat13_*`, `pstat15_*`):
- **hello:** +931 user instructions (+0.06%). User cycles are 605/626 K for main and 621/624 K for head.
- **musl batch:** +351 K user instructions (+0.12%, about 260 a unit, from the hooks' `dep_track` tests) and +1.2% branch misses. User cycles are 112.2–113.0 M for main and 113.6–114.2 M for head.

**Is the cycle difference work or placement?**
- **No-op layout changes swing it by about ±1%.** `mainsys` (`pstat15`) is main with only an unused `bool dep_sys` added to `WfHdrCacheEntry`, in a padding byte, so the entry keeps its size. Its musl batch cycles: 112.02 M (p0) and 113.54 M (p1040), against main's 112.22 M and 112.61 M.
- **The engine data layout is not the cause.** `mainpad` (`pstat12`) is main with 12 KB appended to `WfEngine`, and it equals main.
- **No single hook is the cause.** `noflat` and `nohooks` (`pstat11`) are isolation builds without the evaluator change and without the hooks. Both stay +0.7–1.0%, and `nohooks` has main's instruction count.
- **The engine's work is unchanged.** `--perf-stages` (`logs/stages14_*`) gives identical per-stage instructions, except LEX at +0.001 M to +0.006 M. Per-stage cycles: hello +2.3%, sqlite3.c −0.4%, musl vfprintf.c −0.2%.

Head's own placement spread on the musl batch is 1.2%, and its mean is +0.6%.

**Depfile cost:** hello with `-MD` takes 0.318/0.315 ms (`hello13`, main), as before.
