# Build and run on the 9700X: wavefront, the tape path, clang and two LLVM rungs (buster#5702)

The census that [buster#5702](https://github.com/buster14a/buster/issues/5702) asked for: the time to compile, link and
run SQLite, Lua, c-testsuite and the RAD Debugger once, at seven points, on the Ryzen 7 9700X (`benchpress`) on
2026-12-21, scored against the four predictions and the decision rule the issue stated before the run. Every count is
`perf stat` on one pinned core under the host lock; every run's output was checked against `clang -O0`'s first.

## Answer

| | prediction (stated before the run) | result |
| --- | --- | --- |
| 1 | With wavefront, compile is under 5% of compile + link + run on every workload except c-testsuite a process a unit. | **Fails** on four of seven scenarios: SQLite CLI 15.9%, `speedtest1 --size 5` 6.8%, Lua a process a unit 7.7%, RAD 7.2%. Holds on `--size 25` (1.7%) and `--size 100` (0.4%), and on Lua (2.4%) and c-testsuite (1.8%) compiled in one process. |
| 2 | The tape point has the lower total than wavefront for every workload whose run exceeds about 10 ms. | **Fails** on c-testsuite: the tape's total is 1.19 times wavefront's (1.05 in one process); its 51 ms of run is mostly the start-up of 219 programs, and the tape's code saves 2 ms of it. Holds on the other six (0.82–0.92 times). The break-even is not 10 ms: 28–33 ms of wavefront run for SQLite, 93 ms for Lua, 231 ms for RAD, 1,050 ms for c-testsuite. |
| 3 | The `sroa` + basic-allocator rung closes at least 60% of the run-cycle distance between wavefront and `clang -O2` on every workload. | **Holds**: SQLite 79–83%, Lua 70%, c-testsuite 94%, RAD 60.1% (at the threshold). The fast-allocator rung closes 41–60%. Below 60% for single items: Lua `calls` (54%) and `strings` (53%), RAD test 6 (56%). |
| 4 | `clang -O2` over `-O1` is under 10% of run cycles everywhere. | **Holds**: `-O1` / `-O2` run cycles 0.992–1.048. |

**The decision rule.** 1 fails, so its branch applies: "`0C` and the batch/process work stay first, as #5219 has
them". 4 holds: "`-O3` and the loop transforms T1–T5 move behind everything above". The branch that would have
re-ordered the roadmap needed 1, 2 and 3 together and is not taken; 3's failure branch (under 35%) is far off.

## What else the census shows

1. **The deleted tape path has the lowest build-and-run total on six of the seven scenarios**, the four where
   prediction 1 fails among them; wavefront has it on c-testsuite only. Where 1 fails, compile is 7–16% of wavefront's
   total, yet the tape, which compiles 1.4–1.7 times slower and whose code runs in 0.74–0.88 of wavefront's cycles,
   finishes first. The rule's branch for a failed 1 takes a compile share above 5% to mean that compile time decides
   the total; in these scenarios the tape's faster code more than pays for its slower compile.
2. **Wavefront's code runs slower than `clang -O0`'s on SQLite and RAD.** Its run cycles are 1.04–1.07 times
   `-O0`'s on SQLite and 1.17 times on RAD, 0.89 times on Lua and c-testsuite; the tape's are 0.78–0.93 times `-O0`'s
   everywhere. To `-O2`: wavefront 2.0–2.4 times (SQLite), 1.9 (Lua), 1.5 (c-testsuite), 4.0 (RAD); the basic rung
   1.22–1.28 (SQLite, Lua), 1.03 (c-testsuite) and 2.2 (RAD), where inlining and the rest of the mid-end, which the
   rungs leave out, are worth the most. No gate is crossed: #4961 keeps today's code quality and does not gate it.
3. **Processes and links.** Lua's compile share falls from 7.7% to 2.4% when its 33 units compile in one process
   (26.9 to 8.0 ms). c-testsuite's 219 units take 34.5 ms as processes and 3.0 ms as one; its 219 `buster-ld` links take
   114 ms (0.52 ms each: 1.13 M user and 1.35 M kernel cycles, 192 page faults), 3.3 times the compile a process a
   unit and 39 times the batch.
4. **clang's compile.** The host's clang 23.1.1 compiles 1.45 times slower than CI's staged 23.1.4 (geometric mean of
   30 compiles; 2.2–2.4 times on c-testsuite's tiny units, where its start-up dominates). That moves only the LLVM points'
   compile columns: even the staged clang compiles SQLite's two units at `-O0` in 468 ms, 36 times wavefront's 12.9 ms.
   Arch's clang also turns on `-fstack-protector-strong` by default: with it, `clang -O0`'s SQLite CLI run took
   86.5 ms; without it, 61.7 ms (the method below).
5. **The rebuilt tape is the tape the 2026-12-12 record measured.** On Lua's five scripts and the SQLite CLI bench the
   tape's and `clang -O0`'s programs retire the instructions that
   [wavefront-vs-tape-2026-12-12](../wavefront-vs-tape-2026-12-12) reports, within 0.2%, and run within 4% of its
   times. Wavefront's code has improved since: 1,800.8 M instructions on the SQLite CLI bench against 1,908 M then,
   66.1 ms against 77.3 ms.

## Totals

Milliseconds, one build and one run: total (compile and link + run). Bold: the lowest total. `results/analysis.md` has
every scenario's table with cycles, instructions and the frontier, every pair's break-even, and every measurement.

| scenario | `buster-wf-cc` | tape | `clang -O0` | `clang -O1` | `clang -O2` | rung, basic | rung, fast |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite CLI, `bench.sql` | 81 (15 + 66) | **72 (22 + 49)** | 722 (661 + 62) | 7,626 (7,598 + 28) | 10,110 (10,082 + 28) | 3,665 (3,631 + 34) | 3,619 (3,576 + 43) |
| SQLite `speedtest1 --size 5` | 155 (13 + 143) | **132 (19 + 113)** | 671 (538 + 134) | 6,586 (6,517 + 69) | 8,302 (8,236 + 66) | 3,041 (2,959 + 83) | 3,016 (2,916 + 100) |
| SQLite `speedtest1 --size 25` | 612 (13 + 599) | **502 (19 + 483)** | 1,114 (538 + 576) | 6,819 (6,517 + 303) | 8,526 (8,236 + 290) | 3,314 (2,959 + 356) | 3,344 (2,916 + 428) |
| SQLite `speedtest1 --size 100` | 2,773 (13 + 2,760) | **2,275 (19 + 2,256)** | 3,205 (538 + 2,668) | 7,941 (6,517 + 1,425) | 9,604 (8,236 + 1,368) | 4,628 (2,959 + 1,669) | 4,906 (2,916 + 1,990) |
| Lua, five scripts | 348 (28 + 320); one process 329 (9 + 320) | 319 (39 + 280); one process **296 (16 + 280)** | 919 (557 + 361) | 1,900 (1,732 + 168) | 2,194 (2,029 + 165) | 1,765 (1,554 + 211) | 1,796 (1,539 + 257) |
| c-testsuite, every program run | 199 (149 + 51); one process **168 (117 + 51)** | 238 (189 + 49); one process 177 (128 + 49) | 1,888 (1,831 + 57) | 2,236 (2,201 + 35) | 2,285 (2,249 + 36) | 3,937 (3,901 + 36) | 3,936 (3,891 + 44) |
| RAD, five units, tests 2 to 6 | 939 (74 + 865) | **809 (121 + 687)** | 5,089 (4,344 + 745) | 30,724 (30,504 + 219) | 38,147 (37,932 + 215) | 14,340 (13,866 + 475) | 14,273 (13,725 + 548) |

The LLVM points compile with the host's clang (finding 4) and one unit after another on one core; the rungs are
oracles, not products, and run three processes a unit (`clang`, `opt`, `llc`).

## Points

| point | what compiles | flags |
| --- | --- | --- |
| `buster-wf-cc` | buster `main` at [`5d3e3d8b3`](https://github.com/buster14a/buster/tree/5d3e3d8b334af8ad5c1cc7b698992e0cc5d3245e), built with CI's clang 23.1.4 as `scripts/setup.sh` shows (SHA-256 `7657a1602587c088a0f5c0ef4dd4fca761c8f44b709b41b51bb06ad930d149bf`) | `-w` |
| tape | `build/compiler` at [`b19bc0208`](https://github.com/buster14a/buster/tree/b19bc020839752d61732cd35b5aa9b2f0c229f12), `main` just before #5156's merge `e3964a7a9`, built by `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release` (SHA-256 `e7e4d3c04cacae39347669e0d9b5b93d9a05a9fc05c541848cd9be68f460e603`) | `-w`; in one process, `--lanes 1` |
| `clang -O0`, `-O1`, `-O2` | the host's `/usr/bin/clang`, Arch Linux's clang 23.1.1 | `-fno-stack-protector -w` |
| rung, basic allocator | `clang -O1 -fno-stack-protector -w -Xclang -disable-llvm-passes -emit-llvm`, then `opt -passes=sroa`, then `llc -O2 -regalloc=basic -relocation-model=pic -filetype=obj` (the host's LLVM 23.1.1) | as `clang` |
| rung, fast allocator | the same with `llc -O2 -regalloc=fast` | as `clang` |
| control: `s0`, `s1`, `s2` | CI's staged clang 23.1.4 (`~/.cache/buster/benchpress-clang/efdd1dbd…/bin/clang`) at `-O0`, `-O1`, `-O2`, compile time only | `-w` |

Every point links with `buster-ld` (`main`'s `src/buster/compiler/buster_ld.c`, SHA-256
`0a82e63e017bd187d7b3bb5dc1f66677f0fac55da85106263cf524146c207077`), given the GNU `ld` command that
`clang -### -no-pie` prints for the same objects and libraries, as `wf_gates.c`'s `wf_link` does.

## Workloads

| workload | build | run | check |
| --- | --- | --- | --- |
| SQLite 3.53.2 (the 9700X corpus `preprocessor-391e729af658`) | `sqlite3.c` with `shell.c`, and `sqlite3.c` with `speedtest1.c` (3.53.2's, SHA-256 `b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675`), `-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`; two executables, `-lm -ldl -lpthread` | the CLI on `:memory:` with `scripts/bench.sql` (the 2026-12-12 record's 40,000-row script); `speedtest1 --memdb --testset main,orm/25,cte/20,json,fp/3,parsenumber/25,star --size 5`, `25` and `100` | the CLI's output; `speedtest1 --verify --size 5`'s hash |
| Lua 5.4.8 (release archive, SHA-256 `4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae`) | 33 units, `-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX`, a process a unit, and wavefront and the tape also in one process; `-lm -ldl` | the five scripts of buster's `tests/wavefront/lua/` | each script's output |
| c-testsuite at `5c7275656d751de0e68b2d340a95b5681858ed07` | the 219 of its 220 `single-exec` programs that every point compiles, links and runs to the expected output (`00174.c` calls `sin` and the link has no `-lm`; only `-O1` and `-O2` fold the call), a process a unit and in one process; 219 links | the 219 programs, one after another | every program's output |
| RAD Debugger at `5b0d5f67a46af5fffa52322e95a116dabf393103` | the five unity units `metagen`, `raddbg_server`, `radbin`, `radlink` (`lnk.c`) and `raddbg` with `wf_gates.c`'s flags (`-mcx16`, eight defines, `-nostdinc` and the system include paths); blake3's assembly objects from clang; five links | the gate's tests 2 to 6: `radbin --rdi` of `radbin`, `raddbg_server` and `raddbg`, `radbin --breakpad raddbg_server` and `raddbg --bin --rdi raddbg_server`, each on clang `-O0 -g` builds of those programs, `--thread_count:1`, `HOME` in the run directory | each output file |

## Method

- **Host.** AMD Ryzen 7 9700X, Linux 6.18.50-2-lts, transparent huge pages `always`, the `performance` governor with
  boost on, glibc 2.44, perf 7.2.9. `logs/cleanup.log` has these, the tools' versions and the SHA-256 of every binary and
  of SQLite's `sqlite3.c` (`0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d`) and `shell.c`
  (`b8af27d9d4ec694ee8a204fd1b4ce13990c50d3d42ebd1ce0dde50724b523b36`), recorded in the hold that then removed the
  census's work files (`scripts/cleanup.sh`).
- **One job a lock hold.** `scripts/queue.sh` and `scripts/queue_jobs.sh` ran each job (one item's compile at one
  group of points, a workload's links, or one run) as its own `exclusive.sh` hold: 132 jobs from 09:33 to 11:31 UTC,
  a few seconds to a minute each, after the setup (`scripts/setup.sh`, three holds) and the smoke tests
  (`scripts/smoke.sh`, `smoke2.sh`). `logs/queue*.log` has every job's start
  and exit; the only nonzero exit is SQLite's prep, which has nothing to do for SQLite and stopped on a logging bug
  fixed before the next job.
- **One count a build or a run.** `scripts/runlist.c` runs the commands of a list one after another (`posix_spawn`,
  stopping at the first nonzero status) and prints its own elapsed time. Every measurement is
  `taskset -c 2 perf stat -x, -e task-clock,cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults -- runlist LIST`,
  so a build of 219 processes is one count, kernel time included; the Python driver stays on CPU 4.
- **Repetitions.** One warm-up, then interleaved repetitions of every point of a job: for compiles 11 below 0.3 s, 5
  below 3 s, 3 below 20 s, 1 below 60 s; 7, 5 or 3 for runs; 7 for links. The tables give medians.
- **Checks before timing.** A run's points are timed only if their output equals `clang -O0`'s
  (`results/state/*.verify.*.json`). c-testsuite's set comes from an untimed prep that compiles, links and runs all 220
  programs at every point (`results/state/ctest.*.json`).
- **Files.** Objects, executables and outputs are on `/dev/shm`, each point in its own directory.
- **Stack protector.** The first SQLite and RAD jobs ran the host clang with its default `-fstack-protector-strong`.
  Every row of an LLVM point from before the fix (rows without `revision` in `raw.jsonl`) was measured again, and
  `analyze.py` drops the old rows. The SQLite CLI bench, before and after: `clang -O0` 86.5 and 61.7 ms, `-O1` 28.8
  and 28.0, `-O2` 28.5 and 27.8; wavefront 66.11 and 66.07, the tape 49.00 and 49.07 (no canaries either way).

## Deviations from the issue, and limits

- **clang.** The issue named CI's LLVM 23.1.4, whose staged toolchain has no `opt` or `llc`, so all LLVM points use
  the host's 23.1.1 and its tools; the staged clang was timed as a compile control (finding 4, `results/analysis.md`).
- **Not measured:** musl (no test suite runs against it unattended here); RAD's test 1 (it copies and regenerates the
  source tree, so it times file copies) and tests 7 and 8 (`radlink` and `radbin` on a seven-object Windows program);
  the optimizing path's output (#5520), which B4 cannot encode yet.
- **`speedtest1`'s test set** is its default without `rtree/10`, which needs `SQLITE_ENABLE_RTREE`, and without `app`,
  which opens files.
- **Links.** Each SQLite scenario's link column links both executables (about 1.15 ms each). The Lua and c-testsuite
  one-process rows link the objects compiled a process a unit, which are the same code.
- **One run, one core.** A scenario is one build and one run; the break-even tables in `results/analysis.md` give the
  number of runs at which two points' totals meet. Every compile ran on one core; a parallel build would shorten the
  multi-unit LLVM points' compiles, not `sqlite3.c`'s.
- **Workloads.** SQLite and Lua are branchy, call-heavy code, and c-testsuite's run is mostly program start-up; no
  numeric workload was named before the run.

## Reproduce

On the 9700X, in `~/buster-fast-bench/5702-claude` with `main/` and `tape/` checked out at the two commits and
`dl/speedtest1.c` (from `https://sqlite.org/src/raw?filename=test/speedtest1.c&ci=version-3.53.2`, the SHA-256 above):

```sh
bash scripts/setup.sh                                     # corpora, buster-wf-cc and buster-ld, the tape compiler
bash scripts/smoke.sh                                     # builds runlist and checks each compiler once
setsid -f nohup bash scripts/queue.sh sqlite lua ctest > logs/queue1.log 2>&1
setsid -f nohup bash scripts/queue.sh rad > logs/queue2.log 2>&1
setsid -f nohup bash scripts/queue_jobs.sh scripts/staged.jobs > logs/queue3.log 2>&1
python3 scripts/analyze.py results/raw.jsonl > results/analysis.md
```

`staged.jobs` is the list that ran: the SQLite jobs measured again without the stack protector, then the staged-clang
controls. The RAD queue's plan (`logs/plan.rad`) also has the RAD compiles measured again.

## Files

- `results/raw.jsonl`: every count, a row each (job, workload, item, point, repetition, events, revision).
- `results/analysis.md`: `scripts/analyze.py`'s output; `results/raw.jsonl.summary.json`: its numbers.
- `results/state/`: c-testsuite's per-point pass lists, the linked points and every run's output hashes.
- `logs/`: the queue logs, plans, setup log and `cleanup.log` (versions and hashes); `jobs.tar.xz` has each job's log
  (every repetition's numbers and the machine's load before and after), with other sessions' lock-wait lines removed.
- `scripts/`: `frontier.py` (the jobs), `runlist.c`, the queues, `setup.sh`, the smoke tests, `analyze.py` and
  `cleanup.sh`.
