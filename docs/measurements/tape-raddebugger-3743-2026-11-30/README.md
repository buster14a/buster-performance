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
first for `metagen`'s generated files and `blake3.a`) by buster at `828f4fdf3` (buster#3804, after #3800 merged). Its
objects are a little smaller than `e6a0b6f1f`'s, which the comparisons first ran with: xxHash's empty `asm("" :
"+r"(x))` guards are main's table's now, with no code (#3792), where the branch had stored each operand. And from the
merge of #3792 to buster#3804, the `nodebug` attribute's flag was the `protected` visibility's bit, so the intrinsics'
local symbols were written `PROTECTED` (66 in `raddbg.o`; clang writes them `DEFAULT`), one byte each. The comparisons
below were run again with `828f4fdf3`'s objects and are the same.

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
`build/compiler`) prints the three results. `results/cases.txt`, with buster at `c902cd79b`: all eight agree.

## sqlite3.c on the 9700X

`benchpress`, each run one hold of the lock (`run-*-locked.sh`; the others differ in the script and result names
alone), pinned to CPU 2: buster's `znver5` Release `compiler.link` built in the container with CI's toolchain and baked
on the 9700X (the container can't run the bake: it lacks part of `znver5`). The input is the 9700X job's frozen
`sqlite3.c` with its options (`/var/lib/buster-9700x/corpora/preprocessor-391e729af658`). Each run compares the builds'
objects first; every pair was the same bytes (1,449,024). The lock's waiting lines are left out of the results.

| run (script, results) | builds | instructions:u | cycles:u |
| --- | --- | ---: | --- |
| 1 (`measure.sh`, `9700x-1-first.txt`) | main `4a9f701ae`; the branch at `e6a0b6f1f` | 157,316 K; 157,709 K (+0.25%) | five rounds' means 63.2 to 66.7 M; 63.0 to 64.0 M |
| 2 (`measure-specifiers.sh`, `9700x-2-specifiers.txt`) | the same two, and `e6a0b6f1f` with `062074557`'s change | 157,317 K; 157,710 K; 157,474 K (+0.10%) | 64.4 to 66.1 M; 63.2 to 64.4 M; 64.5 to 65.4 M |
| 3 (`measure-final.sh`, `9700x-3-final.txt`) | main `3bb011a9c`; the branch at `63147a984` (that main merged) | 157,542 K; 157,487 K (-0.035%) | 63.4 to 66.1 M; 63.0 to 63.2 M, and 68.05 M in its first round |
| 4 (`measure-final.sh`, `9700x-4-main-b838c6e1.txt`) | main `b838c6e10`; the branch at `1ba69ce8c` (#3792 merged) | 157,951 K; 157,627 K (-0.21%) | 63.1 to 65.6 M; 63.3 to 64.9 M, and 67.2 M |
| 5 (`measure-cycles.sh`, `9700x-5-cycles-12.txt`) | the same two, twelve alternating rounds of 20 | | the lower eight's mean 63.01 M; 63.30 M, the branch higher in 9 rounds |
| 6 (`measure-counters.sh`, `9700x-6-counters.txt`) | the same two, six alternating rounds of 10 | | medians 63.62 M; 63.51 M |
| 7 (`measure-cycles-40.sh`, `9700x-7-cycles-40.txt`) | the same two, forty alternating rounds of 10 | | the branch higher in 33 rounds, by 0.26 M (+0.41%) at the median |
| 8 (`measure-cycles-cold.sh`, `9700x-8-cold-40.txt`) | main `b838c6e10`; the branch at `1e0e3462b` | 157,951 K; 157,663 K (-0.18%) | forty alternating rounds: the branch higher in 19, by -0.005 M (-0.01%) at the median |

What was found and done, in order:

- Run 1 found the branch 0.25% more instructions than main. A statement expression's declaration had made
  `tape_cc_specifiers` a function of two callers, and clang no longer inlined it into `tape_cc_declaration`: every
  declaration called it (six registers saved, a 67 KB frame). It is always inlined now (`062074557`): 236 K of the
  393 K (run 2).
- `TapeAttributes` had grown from 16 to 20 bytes (a vector's size), and with it `TapeSpec` and `TapeDeclarator`, made
  for every declaration and declarator; the size went into the mode's upper bits. A declarator's mode is tested once
  before its three new cases; a thread-local's address and the record-holds-a-vector walk left the hot functions, the
  walk skipped in a unit without vectors (`63147a984`). Run 3: 55 K fewer instructions than main.
- main then merged #3792 (musl's inline assembly and more), which the branch merged too (main's own `alias` field
  makes `TapeAttributes` 20 bytes again, on both sides). Run 4: 324 K fewer instructions than main, but runs 5 and 7
  found its cycles 0.4% above main's (run 6, shorter, found them 0.16% below). The compile is 44% frontend-bound
  (run 6's `PipelineL1`), and code had grown inside its hot functions: the asm statement's dispatcher, its template's
  peek and normalizing (with their 512-byte buffers) were inlined into `tape_cc_function` (its frame from 168 to
  1,256 bytes), and the vector parameter and return code with them; `tape_cc_attributes`, which glibc's headers reach
  on most declarations, held `vector_size`, `section` and `_Alignas`; `tape_cc_const_int` held sizeof's cast and
  pointer sum. All of these are noinline and cold now (`960803eae`, `1e0e3462b`), `tape_cc_function` 395 bytes over
  main's where it had been 1,707. Run 8: the same cycles as main, 288 K fewer instructions.

Run 6's first and third groups of counters name events this `perf` doesn't have and measured nothing; its second
group and the topdown metrics did. `perf record` profiles (runs 2 and 3's scripts) don't place differences this small:
run 2's fixed period (one sample in 250,007 instructions) aliases on a deterministic run, so its per-symbol report is
left out; run 3's is sampled by frequency (50,000 a second, the kernel varying the period) over 100 compiles, its
totals within 0.02% of `perf stat`'s, its per-symbol differences (a few hundred thousand instructions each way between
the front's and the generator's functions) larger than the whole difference.
