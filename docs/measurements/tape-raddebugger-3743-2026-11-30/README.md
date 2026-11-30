# The tape path compiles the RAD Debugger (buster#3743)

The owner asked on 2026-11-30 that the tape path (`-c --tape`) compile the RAD Debugger, and then that it not make
the path slower. This is the evidence for both: the five Linux units of
[EpicGamesExt/raddebugger `5b0d5f6`](https://github.com/EpicGamesExt/raddebugger/tree/5b0d5f67a46af5fffa52322e95a116dabf393103)
compiled by the tape path and linked, their programs run against clang's build of the same commit, and `sqlite3.c`'s
tape compile on the 9700X before and after. What the path gained to do it is in buster's `docs/tape-path.md`
("The RAD Debugger (#3743)").

## The units (`scripts/build-rad.sh`)

`raddbg_main.c`, `radbin_main.c`, `raddbg_server_main.c`, `linker/lnk.c` and `metagen/metagen_main.c`, each by
`-c --tape -w` with `build.sh`'s debug options less `-g` and the `-W` options (the path refuses both; the options are
the script's), then linked by clang as `build.sh` links them (`blake3.a`, `-latomic`, `-lpthread -lm -lrt -ldl`, and
X11, EGL, GL and FreeType for `raddbg`). `results/build-rad.txt`: each object's `.comment` names the tape path (a
unit that left it would name the direct path or the full pipeline), and each link succeeds. Built in a cloud
container (Ubuntu, its clang 23.1.6 for the links and for RAD's own build, the RAD checkout's `build.sh` run once
first for `metagen`'s generated files and `blake3.a`) by buster at `63147a984`, the branch's head. The objects of the
four other units are byte for byte those of `e6a0b6f1f`, which the comparisons below ran with, and `radlink`'s differ
from them only in `__TIME__`.

## The programs against clang's (`scripts/compare.sh`)

`build.sh`'s clang 23.1.6 debug build of the same commit and the tape-built programs, each run in the same
directory on the same input, outputs compared byte for byte (`results/compare.txt`):

| run | output |
| --- | --- |
| `radbin --rdi` of `radbin`, `raddbg_server`, `raddbg` (clang's `-g` builds) | identical (1.78 MB, 666 KB, 6.51 MB) |
| `radbin --breakpad raddbg_server` | identical |
| `raddbg --bin --rdi raddbg_server` (the debugger's own converters) | identical |
| `radlink /BREPRO` of a seven-object Windows program (clang `--target=x86_64-pc-windows-msvc -gcodeview`): its PE, PDB and RDI | identical |
| `radbin --rdi` of that PDB | identical |
| `metagen` over a copy of the sources (50 generated files) | identical |
| `raddbg`'s window under Xvfb after 8 s, no target | 0 pixels differ |

`radbin --dump`'s text is left out: it differs from run to run in clang's build too.

## The new language, frozen (`cases/`)

The eight programs test-tape gained (`c_tape_test_cases.inc`'s RAD cases: vectors and their intrinsics, compound
literals, statement expressions, `va_arg` of records, atomics, packed records, alignment, the rest) as standalone
files with a driver (`main.c`), each built by clang `-O0`, by clang `-O2 -fwrapv` with UBSan (no recovery), and by
the tape path linked with clang's driver; `freeze.sh CASE ARG` (in `cases/`, with `BUSTER_COMPILER` set to buster's
`build/compiler`) prints the three results. `results/cases.txt`, with buster at `63147a984`: all eight agree.

## sqlite3.c on the 9700X

`benchpress`, each run one hold of the lock (`run-locked.sh`, `run-final-locked.sh`), pinned to CPU 2: buster's
`znver5` Release `compiler.link` built in the container with CI's toolchain and baked on the 9700X (the container
can't run the bake: it lacks part of `znver5`). The input is the 9700X job's frozen `sqlite3.c` with its options
(`/var/lib/buster-9700x/corpora/preprocessor-391e729af658`). Each build's object is compared first; then five rounds,
each `perf stat -r 10` of whole processes, the builds in turn. The lock's waiting lines are left out of the results.

| run | builds | object | instructions:u (a round's mean) | cycles:u, the five rounds' means, low to high |
| --- | --- | --- | ---: | --- |
| 1 (`measure.sh`, `results/9700x-1-first.txt`) | main `4a9f701ae`; the branch at `e6a0b6f1f` | identical, 1,449,024 bytes | 157,316,4xx; 157,709,2xx (+0.25%) | 63.2 to 66.7 M; 63.0 to 64.0 M |
| 2 (`measure-specifiers.sh`, `results/9700x-2-specifiers.txt`) | the same two, and `e6a0b6f1f` with `062074557`'s change | identical | 157,317,5xx; 157,710,2xx; 157,474,5xx (+0.10%) | 64.4 to 66.1 M; 63.2 to 64.4 M; 64.5 to 65.4 M |
| 3 (`measure-final.sh`, `results/9700x-3-final.txt`) | main `3bb011a9c`; the branch at `63147a984` (main merged) | identical | 157,542,2xx; **157,486,6xx (-0.035%)** | 63.4 to 66.1 M; 63.0 to 63.2 M, and 68.05 M in its first round |

The first run found the branch 0.25% more instructions than main and its cycles within the rounds' spread. The owner
had asked meanwhile that the path not get slower, so the instructions were looked for:

- A statement expression's declaration had made `tape_cc_specifiers` a function of two callers, and clang no longer
  inlined it into `tape_cc_declaration`: every declaration called it (six registers saved, a 67 KB frame). It is
  always inlined now (`062074557`), which took 236 K of the 393 K.
- `TapeAttributes` had grown from 16 to 20 bytes (a vector's size), and with it `TapeSpec` and `TapeDeclarator`, made
  for every declaration and declarator; the size is in the mode's upper bits now. A declarator's mode is tested once
  before its three new cases; a thread-local's address and the record-holds-a-vector walk (record arguments,
  parameters, results) are out of the hot functions, the walk skipped in a unit without vectors (`63147a984`).

The third run is the branch as it is proposed against the main it merged: 55 K fewer instructions than main's, its
cycles' rounds below main's but for its first, task-clock 12.27 against 12.50 ms (medians). `perf record` profiles
are in the second and third runs' scripts: the second's fixed period (one sample in 250,007 instructions) aliases on
a deterministic run, so its per-symbol report is left out; the third's is sampled by frequency (50,000 a second, the
kernel varying the period) over 100 compiles, its totals within 0.02% of `perf stat`'s, but its per-symbol
differences (a few hundred thousand instructions each way between the front's and the generator's functions) are
larger than the whole difference, and say nothing at this size.
