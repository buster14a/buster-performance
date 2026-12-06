# The tape path's function bodies on more than one thread: a design study on the Ryzen 7 9700X (buster#3743)

Can the tape path compile function bodies on more than one thread, to the object the one-thread path writes, and what would it gain? This record holds the instrument, the scripts and every reading behind [the design document](https://github.com/buster14a/buster/blob/main/docs/tape-bodies.md) (added by [buster14a/buster#4268](https://github.com/buster14a/buster/pull/4268)). Nothing here is a build of the design: it is emulated on one thread inside the existing generator, and the threaded schedules are computed from one-thread traces by a model whose two parameters are measured or fitted here.

## Results

The document has the tables and what they mean; `results/` has every printout they come from. In short (one thread is CPU 3 of the 9700X; six units: `sqlite3.c` and the RAD Debugger's five):

- **Where a compile's work is** (`results/trace-tables.txt`, `results/document-tables.md`): function bodies are 24.8 to 49.1% of a compile's user cycles, the front 42.5 to 56.9%, the file scope 8.0 to 18.9%.
- **Passing a body** costs 0.75 to 1.30 cycles a token, and 1.56 to 2.31 with the tokens recorded.
- **Every body compiled after the unit's last token and merged back**, on one thread: 2.3 to 4.9% more cycles in source order and 5.1 to 8.4% shuffled; 3.7 to 9.7% and 6.6 to 12.3% more time inside the process.
- **The object is the one-thread path's** in 54 of 54 compiles of the six units (48 of 48 with the later instrument), and in 507 of the 512 programs of `tests/` that the tape path writes; the other 5 stop in the instrument with a reason.
- **Whole processes** (`results/whole-process-rows.txt`): `sqlite3.c` takes 13.38 ms on one thread, 11.41 with the pipe on one core's two threads and 9.49 on two cores; the pipe is 1.11 to 1.18 times one thread on one core and 1.35 to 1.49 on two over the six units.
- **Compiles at once** (`results/at-once.txt`): two of `sqlite3.c` on one core's two threads take 20.01 ms each (0.668 of one's speed alone); a core each, 14.32 to 14.36 ms on two cores (0.931), 14.66 to 14.67 on three (0.911), 15.38 to 15.40 on four (0.868) and 17.02 to 17.66 on eight (0.761).
- **The schedule model** (`results/schedules.txt`): fitted a unit on the measured pipe on one core, it reads the measured pipe on two cores within -0.6 to +2.4%. Bodies on both threads of one core (the design with one walker) read 0.7 to 7.3% behind the measured pipe, and 1.7 to 6.3% ahead of it with every cost of the design at zero. On three cores the same design reads 3.8 to 23.2% under the measured two-core pipe, and four and eight cores read within 3% of three.

Nothing beyond the pipe was run on threads: those figures are the model's.

## What was measured, and how

Buster `fe606dc7` (main with `--tape-pipe`, the `base` binary) and the same tree with a patch applied (`patch/study2.patch` for the first scripts, `patch/study3.patch` for the readings the document quotes), both built for `znver5` without debug information and baked on the 9700X. The patch is throwaway instrumentation, selected with `BUSTER_STUDY`; with the variable unset the instrumented binary writes the base's object (`sqlite3.c`: `f6cd36b9e65c` from both, every round of `logs/run7.log`).

| `BUSTER_STUDY` | what the compile does |
| --- | --- |
| `marks` | the unchanged compile, with an event (TSC, user cycles, token index) at every window refill, body and end stage |
| `skip`, `skipscalar` | every body passed and none compiled, no object: the walk alone, with the vector scan or a token at a time |
| `own:K:N` | the whole walk, and the bodies whose index is K modulo N compiled in their place; no object |
| `defer:B` | bodies recorded as they are passed and compiled after every B of them (0: at the unit's end), nothing merged |
| `deferkeyed:B[:s\|r\|x[:SEED]]` | the same with the merge: bodies tied to their place compiled as the walk passes them, the others in source order, reversed or shuffled, and the object put back in the one-thread order |

`BUSTER_STUDY_OUT=FILE` writes the events (`scripts/events.py` reads them); `BUSTER_STUDY_TIED=FILE` (study3) writes what ties bodies to their place, by kind.

Inputs: the frozen `sqlite3.c` (`/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite`, 9,507,037 bytes, with the options the tape path's other records use) and the RAD Debugger's five units from the frozen kit (`raddebugger-tape-5b0d5f6`), compiled with `--tape -c` and the kit's options. One thread is CPU 3; one core is CPUs 3 and 11; two cores are CPUs 3 and 4.

### The lock

Every compile on the 9700X ran under `~/buster-fast-bench/exclusive.sh`, warm compiles included. The first three scripts (`run1.sh`, `run2.sh`, `run4.sh`) took the lock once a configuration: three warm compiles and one `perf stat -r 20`, about 0.3 s a hold. The lock had 10 to 27 `exclusive.sh` processes queued whenever I counted them that evening (by `pgrep`; the logs do not record it) and grants in no order, so the series would have taken a day. `run5.sh`, `run7.sh` and `run8.sh` therefore take the lock once a **round**: one hold for the configurations of one table, each warmed and then read with `perf stat -r 10`, or for five to seven traces of each mode, each still its own measurement. That is a departure from one run a hold, made to keep the queue short for everyone. From the logs (`waits`, `holds` and `held N s` lines):

| Log | Rounds | Each hold, s | Waited for each, s |
| --- | ---: | --- | --- |
| `logs/run5.log` | 2 | 2.5, 3.1 | 789, 403 |
| `logs/run7.log` | 7 | 1.3, 17.5, 4.2, 4.9, 9.6, 6.5, 8.2 | 567, 932, 295, 194, 281, 129, 613 |
| `logs/run8.log` | 1 | 5.4 | 729 |

Each hold writes the three busiest processes (`ps`'s figure: a process's CPU time over its life so far) and the load average inside the hold, before and after its rows:

- `logs/run7.log`: the one-minute load average was 0.75 to 4.87 and the five-minute one 2.04 to 6.43 (the fifteen-minute one up to 12.07, from before the series); the busiest process was a CI runner's worker at 2.1 to 2.6%, then kernel workers at 1.1% and less.
- `logs/run8.log`: load 1.50 to 1.54 (five minutes: 2.96 to 2.98); a CI runner's worker six seconds old read 14.0% before the rows and 7.9% after, last seen on CPU 1, which is one of the eight CPUs of that round's eight-at-once rows.
- `logs/run5.log`: the five-minute load average was 12.46 in the first round and 6.60 in the second; another session's `rm`, two minutes old, read 1.3% in the first.
- `logs/run1.log` (a hold a configuration): load 1.51 to 5.54; in one hold another session's `git`, eight seconds old, read 264% before the row, and in another a `compile.sh` one second old read 10%. None of its readings is quoted.

## Logs and traces

| Log | Binary | What it holds |
| --- | --- | --- |
| `logs/run1.log` (2026-12-05 23:31Z) | `study1` (no merge yet) | `sqlite3.c`, whole processes, one configuration a hold: base, the study off, `marks`, `skip`, `skipscalar`, `own:K:2`, `own:K:4`. One reading each; stopped when the queue outgrew it. |
| `logs/run2.log`, `logs/traces-run2.tar.zst` | `study2` | Seven `marks` traces of `sqlite3.c`, then stopped. |
| `logs/run4.log` | `study2` | Stopped while it waited for its first hold: nothing measured. |
| `logs/run5.log`, `logs/traces-run5.tar.zst` | `study2` (`patch/study2.patch`) | Round 1: `sqlite3.c`'s traces (valid; the merge is the first one, with a binary search a record). Round 2, RAD's traces, **is not used**: I replaced the series while that round was starting, and my cleanup removed its output directory under it, so its compiles could not write their objects. |
| `logs/run7.log`, `logs/traces-run7.tar.zst`, `logs/medians-run7.tar.zst` | `study3` (`patch/study3.patch`: the merge walks its records in step, and counts what ties bodies by kind) | Seven rounds: the traces of all six units, the whole-process rows, the pairs and the groups. **The document's figures are these.** |
| `logs/run8.log` | `study3` | One round: whole compiles at once on two, three, four and eight cores, one of eight walkers alone, and a second reading of the pipe for RAD's four smaller units. |

A trace's time stamps are TSC ticks. Its header's own two clocks are not read together (the trace file is created between them, which took milliseconds while another session was deleting a tree on the same disk), so `events.py` scales by the 9700X's TSC rate, 3794.63 MHz (`STUDY_TSC_MHZ`). `medians-run7.tar.zst` has the joined traces (`UNIT.MODE.cycles.json`: each part's and each body's median) that the scripts below read.

## Scripts and what they print

| Script | What it does | Its output here |
| --- | --- | --- |
| `scripts/ship.sh`, `fetch.sh` | send a linked `znver5` compiler to the 9700X (baked there under the lock); bring a run's log and traces back | |
| `scripts/run1.sh` to `run8.sh`, `after7.sh` | the measurement scripts, as run (the numbers 3 and 6 were drafts that never ran); `after7.sh` starts `run8.sh` when `run7.sh` has ended, so that one round of the study waits for the lock at a time | `logs/` |
| `scripts/events.py` | reads a trace: the time and the user-mode cycles between events, summed by part and by body; `median` joins a mode's traces | |
| `scripts/tables.py` | joins each unit's and mode's traces into `UNIT.MODE.cycles.json` and prints the questions' tables | `results/trace-tables.txt` |
| `scripts/docrows.py` | the document's tables from those medians, as markdown rows | `results/document-tables.md` |
| `scripts/spread.py` | where in a unit its work is, window by window | `results/spread.txt` |
| `scripts/rows.py` | the whole-process rows of the logs, a configuration a line, with the median over its readings | `results/whole-process-rows.txt` |
| `scripts/atonce.py` | the compiles run at once: each group's times, the same compile alone, the speed that makes | `results/at-once.txt` |
| `scripts/schedule.py` | the schedule model: a unit's one-thread trace replayed on several threads | |
| `scripts/project.py` | the model's parameters (κ from the logs, σ fitted a unit), its check and every schedule's expected time for the six units | `results/schedules.txt` |
| `scripts/check.sh`, `corpus.py`, `objdiff.py` | identity: the six units and buster's `tests/` compiled with the study unset and in each mode, the objects compared; which sections of two objects differ | `results/identity-*.log` |
| `scripts/forward_calls.py` | the calls whose bytes depend on where the callee is defined | `results/forward-calls.log` |

Three things about reading the logs:

- **The first row of a round is sometimes not a reading.** A one-thread `perf stat -r 10` row whose mean wall time is below its mean task clock (with a spread of 2 to 5% where the others have 0.01 to 0.3%) is not a reading; in these logs it is the first row after the lock was taken, and one of `logs/run8.log`'s three-at-once rows. `rows.py` marks such a row with `?`, and `rows.py`, `atonce.py` and `project.py` leave it out. That cost `metagen_main` its one-thread reading in `logs/run7.log`; `logs/run8.log` has it again, not first.
- **A unit's traces and its whole-process rows come from different holds**, and the machine was not equally fast in each: the traces' sum is between 2.9% above and 1.5% below the measured whole process (`project.py`'s `scale` line). `project.py` therefore takes every model figure as a ratio to the model's own one-thread time and applies it to the unit's measured one-thread time, with 0.3 ms of a process outside its trace.
- **A trace's own wall clock is not used** (above): times inside a trace are TSC ticks at the machine's rate.

## Identity

`scripts/check.sh` and `scripts/corpus.py` ran in the cloud session's container (a native build of the same patch; they compare objects and time nothing).

- `results/identity-six-units.log` (study2) and `results/identity-six-units-study3.log`: `sqlite3.c` and RAD's five units. With study2, nine ways each: 54 of 54 keep the unchanged compile's bytes, both sides written by the tape path; with study3, eight ways: 48 of 48. `defer:0`, the control with no merge, differs in all six units both times. On the 9700X every `deferkeyed` row of `logs/run7.log` has the base's object hash too.
- `results/identity-tests-corpus.log` and `-study3.log`: the 5,227 `.c` files under buster's `tests/`, of which 512 are written by the tape path. With the merge, in three orders, 507 keep their bytes and 5 stop in the instrument with a reason (3 a `long double` constant in a late body, 1 a `#pragma pack` inside a body, 1 a relocation form the merge does not move). Without the merge 11 differ.
- `results/asof/`: six small units where a later file-scope declaration could change an earlier body. The instrument compiles late bodies against the unit's last file scope, and three of the six show it: two leave the path for another reason than the unchanged compile's, and `weak.c` is written by the tape path where the unchanged compile leaves it for a warning.
- `results/tied-kinds.log` (study3's `BUSTER_STUDY_TIED`): what ties bodies to their place, by kind (bit 0 `static`, 1 `extern`, 2 `_Thread_local`, 3 `#pragma pack`).
- `results/forward-calls.log`: the calls whose bytes depend on where the callee is defined (`scripts/forward_calls.py` over the base's objects).
- `results/shared-state-inventory.md`: every piece of generator state a body reads or writes, with line numbers at `fe606dc7`.

With `SOURCE_DATE_EPOCH` set the tape path is not taken, so a first 42 of 42 compared the full pipeline with itself; `check.sh` now prints both objects' `.comment` and recompiles the reference before each mode (RAD's linker unit holds `__TIME__`).

## Found in passing

`static __attribute__((nodebug)) int f(register int a) { return *&a; } int g(int x) { return f(x); }` is written by the tape path with no diagnostic; without `nodebug` the path leaves the unit ("the address of a register object") and clang's error is printed. A body set aside for the unit's end is compiled with the parameter masks (`register_params`, `array_params`, `const_params`) of the unit's last declarator: `tape_cc_defer` does not keep them.
