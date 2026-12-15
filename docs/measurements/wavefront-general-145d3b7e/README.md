# Wavefront single-thread C compilation on Zen 5

The compiler now spends **15.94% less time on macro-heavy input** and **2.73% less on the musl batch**.
The [SQLite amalgamation](raw/sqlite.final.txt) still compiles at **0.968 GB/s**.
The register and memory checks needed to reuse an expression pay off when code repeats.
Ordinary handwritten functions rarely repeat enough to change SQLite's total time.

These runs compare [Buster 145d3b7e](https://github.com/buster14a/buster/tree/145d3b7ec9b78613335f419288280c1ad0de8518)
with [c2b14f0c](https://github.com/buster14a/buster/tree/c2b14f0c1df050a1b1e422631542eaecaacfc28d).
Both include the data improvements from [PR #5135](https://github.com/buster14a/buster/pull/5135).
See the [earlier measurements](https://github.com/buster14a/buster-performance/blob/c0613d3c35735a3adde105ca978666a708706861/docs/measurements/wavefront-zen5-2026-12-14/README.md) for the comparison before those changes.

## Fresh processes

Each timed sample starts the production static compiler, reads cached source, compiles on CPU 2
and writes relocatable objects to tmpfs. For each of three code placements, `wf_bench` alternates
which compiler runs first in every pair. The table covers **975 pairs**. The first unpaired runs
are excluded. GB/s divides primary source bytes by elapsed nanoseconds. The RAD unity build
and the two multi-file batches have no meaningful single primary file size.

| Input | Rounds per pad | Base ms | New ms | Base GB/s | New GB/s | Paired time change | Range across pads |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Integer expressions in groups of eight | 17 | 4.046 | 2.841 | 0.800 | 1.139 | -30.27% | -30.55% to -29.11% |
| Unique expressions with hash collisions | 17 | 4.041 | 4.050 | 0.801 | 0.799 | +0.89% | -0.44% to +1.00% |
| Mixed bindings and collisions | 17 | 4.093 | 3.994 | 0.795 | 0.815 | -2.43% | -4.04% to -1.23% |
| Hex bytes | 25 | 3.792 | 3.779 | 11.200 | 11.240 | -0.54% | -0.74% to -0.16% |
| RAD fonts and icons | 25 | 0.591 | 0.592 | 10.710 | 10.689 | -0.04% | -0.16% to +0.63% |
| Mixed tables | 25 | 1.827 | 1.830 | 5.474 | 5.465 | +0.21% | -0.31% to +0.30% |
| Comments and inactive code | 25 | 2.017 | 2.014 | 4.957 | 4.965 | -0.34% | -0.47% to -0.24% |
| SQLite amalgamation | 25 | 9.818 | 9.822 | 0.968 | 0.968 | +0.24% | -0.62% to +0.56% |
| SQLite shell | 25 | 3.730 | 3.722 | 0.317 | 0.318 | -0.21% | -0.44% to +0.16% |
| Dense arithmetic | 25 | 11.555 | 11.634 | 0.692 | 0.688 | +0.51% | -0.13% to +1.03% |
| Macro expansion | 25 | 25.564 | 21.517 | 0.117 | 0.139 | -15.94% | -15.96% to -15.59% |
| FP and struct ABI | 25 | 7.385 | 7.457 | 0.271 | 0.268 | +1.10% | +0.27% to +1.87% |
| RAD raddbg_main | 13 | 40.097 | 40.070 | — | — | +0.04% | -0.01% to +0.21% |
| Lua batch (33) | 23 | 10.526 | 10.455 | — | — | -0.61% | -0.94% to -0.60% |
| musl batch (1,336) | 13 | 30.209 | 29.412 | — | — | -2.73% | -2.91% to -2.60% |

Each time is the median of the three placement medians. Time change uses the median
of the three within-placement median ratios of paired times. These calculations are
independent, so a rounded rate or time can look unchanged even when a paired ratio moves.
The range measures placement sensitivity. The FP and struct ABI workload regressed at
all three placements. The SQLite, dense arithmetic and RAD unity results straddle zero.

[Recompute the table](summarize.py) with `python3 summarize.py`. The script checks
all round numbers, arm order and reported ratios. The complete [fresh samples and profiles](raw/)
include the [warm baseline](raw/gsqlite.base.txt) and [warm candidate](raw/gsqlite.final.txt)
for SQLite. Warm runs measure an in-process driver with compiler state reset between compiles.
Its stage counters are separate from the paired times.

## Where the savings came from

- [Macro expansion](raw/macros_heavy.final.txt) repeatedly lowers long integer expressions.
  The new compiler classifies 64 tokens at a time, checks the complete kind stream, operands,
  current bindings and destination, then copies previously emitted arithmetic micro-ops.
  A moving tile, a flushed ring or a frame spill prevents reuse. The table holds 32 entries.
  In the stage profile, function-body work fell from [45.41 million cycles](raw/gmacros_heavy.base.txt)
  to [23.23 million](raw/gmacros_heavy.final.txt). The full warm compile went from 23.782 to 19.683 ms.
- The [expression generator](gen_expr.c) produces 8,192 functions. For group size eight
  [time fell by 30.27%](raw/expr8.final.txt). The [unique case](raw/expr1.final.txt)
  deliberately preserves the sum of the operands so every expression maps to the same slot.
  The [first implementation](experiments/expr1.fast.txt) took 6.75% longer on this case.
  Moving the lookup out of the hot section and stopping after eight replacements without a hit
  cut the penalty to 0.89%. The [mixed case](raw/expr0.final.txt) changes parameter order,
  literal order, destinations and operators.
- In [musl](raw/musl.final.txt) the compiler reused 853 preambles, up from
  [696](raw/premusl.base.txt). It still captured 124 complete preambles. The other
  157 restores used a shorter prefix. A hash index finds the longest available match
  and verifies the canonical include bytes and directory of quoted headers.
  Lexing resumes at the physical line boundary in the current file.
- The [Lua batch](raw/lua.final.txt) has no eligible leading include blocks. Its
  [profile](raw/profilelua.base.txt) pointed to nested macro expansion. The compiler
  now searches the expansion IDs in parallel and scans parameter positions in blocks.
  Its paired change was small at −0.61%. These are whole-patch measurements.

## What still limits general C

The 9,507,037-byte SQLite input has **1.901 ms** at 5 GB/s and **0.951 ms** at 10 GB/s.
The measured fresh time of 9.822 ms needs a 5.17× speedup for the first target.
The [candidate's warm profile](raw/gsqlite.final.txt) measured 48.646 million cycles
in 9.087 ms, about 5.35 GHz. At that clock the 5 GB/s budget is 10.18 million cycles.
The following stage numbers include counter attribution overhead of 2.05%.

| SQLite stage | Million cycles | Thousand branch misses |
| --- | ---: | ---: |
| Lexing | 9.679 | 129.23 |
| Interning | 4.367 | 36.96 |
| Preprocessing | 6.263 | 80.94 |
| Structure and file scope | 2.649 | 30.23 |
| Function bodies | 24.829 | 429.60 |
| Encoding | 1.558 | 13.50 |
| Reading and ELF writing | 0.300 | 2.83 |

Lexing, interning and preprocessing consume 20.31 million cycles on their own.
Eliminating all lowering would still miss the target. For a further full-compile
redesign, measure a fused token classification and identifier pass, then test direct
lowering from batches of independent statement boundaries on functions with little
repetition. The [branch profile](raw/bmiss.base.txt) and [expression samples](shapes/)
show where the current statement and expression loops spend work. These are proposed
experiments. There is no claim of a 5 GB/s general-purpose compiler.

## Correctness

The [baseline warm driver](raw/rcompare.base.txt) disagreed with the cold RAD compiler
at seven object bytes. Its `sizeof` code read stale alignment bytes before stringified
tokens as wide prefixes. The [old implementation failed](raw/original.regress.txt)
a deterministic poisoned-gap test. The [fixed version passed](raw/fixed.regress.txt).
The [new warm object](raw/grad.final.txt), [both fresh drivers and baseline production object](raw/rcompare.final.txt)
share the same SHA-256. Every single-input timing checked full objects with `cmp`
at each placement. The batch runs also compared hashes of all 33 Lua and 1,336 musl objects.

All nine locked gates passed. The [build](raw/gate_build.final.txt), [self-test](raw/gate_self.final.txt)
and [tile test](raw/gate_tile.final.txt) include [five Clang comparisons and 130 tile comparisons](raw/self-values.log.final.txt)
and [preamble checks across multiple compilation orders](raw/self-preamble.log.final.txt).
[220 c-testsuite programs](raw/gate_ctest.final.txt), [two SQLite configurations](raw/gate_sqlite.final.txt),
[Lua](raw/gate_lua.final.txt), [musl](raw/gate_musl.final.txt), [five RAD unity builds, assets and eight execution tests](raw/gate_rad.final.txt)
and [ASan, UBSan and label checks](raw/gate_san.final.txt) passed. The Lua gate used
[these five custom scripts](https://github.com/buster14a/buster-performance/tree/c0613d3c35735a3adde105ca978666a708706861/docs/measurements/wavefront-zen5-2026-12-14/lua)
because the default script directory was unavailable.

Additional checks compared all [24,576 generated return values against Clang at four tile sizes](raw/expr_verify.final.txt)
and ran [sanitizers on those sources and the macro workload](raw/sanexpr.final.txt).
The [522-file capacity check](raw/capacity.final.txt) filled the preamble index without a capture.
[Repeating the shared block twice more](raw/capacity_prefix.final.txt) exercised reuse with all
512 slots for preamble entries occupied. Both checks matched every plain baseline object.

## Reproduction and provenance

The [command record](commands.txt) includes the lock wrapper, build flags, three placements
(0, 1,040 and 2,096 bytes of padding), validation commands, stage runs and paired samples.
It is a transcript for an isolated scratch directory. Replace the owner, link and scratch paths
when repeating it. The [machine and input manifest](raw/envcmd.final.txt) records the Ryzen 7 9700X,
Clang 23.1.4 and the performance governor. CPU 10, the sibling of CPU 2, was offline.
Build identities appear in the [base](raw/static.base.txt) and [final](raw/static.final.txt) logs
and [artifact hashes](raw/artifacts.final.txt). The patch from `git diff --binary --full-index 145d3b7e c2b14f0c`
has SHA-256 `80119eaf54c63041cb46ce269bc27f74ef95a5c156ece7643df1fbe563f4b766`.

The synthetic inputs use [the five-input generator](https://github.com/buster14a/buster-performance/blob/83d7d3311822ffd3487bbf467a8278c89272474f/docs/measurements/wavefront-vs-tape-2026-12-12/scripts/gen_synth.py)
and [the earlier hex generator](https://github.com/buster14a/buster-performance/blob/c0613d3c35735a3adde105ca978666a708706861/docs/measurements/wavefront-zen5-2026-12-14/generate.py). Build `gen_expr.c` with
`clang -O2 -Wall -Wextra -Werror gen_expr.c -o gen`. Run `./gen 8 > expr8.c 2> main8.c` and
repeat with 1 and 0, as in [the generation log](raw/generate.fast.txt).
The external corpora were SQLite and musl from `preprocessor-391e729af658`, Lua 5.4.8,
RAD at `5b0d5f67a46af5fffa52322e95a116dabf393103` and c-testsuite at
`5c7275656d751de0e68b2d340a95b5681858ed07`. This record contains no upstream source archives.

The 247 locked run logs in [raw](raw/) and [experiments](experiments/) omit lock waits.
The isolated directory is abbreviated as `$R`, kernel addresses are omitted and trailing
spaces are trimmed. The [load snapshots](load.txt) omit usernames.
The first command line of each run records the process ID and arguments. Host setup, builds,
profiling, validation and lock waits are outside the paired compiler times.
