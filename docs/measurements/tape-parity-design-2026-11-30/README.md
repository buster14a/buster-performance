# Tape as the only path: the censuses and timings the parity design rests on (2026-11-30)

The owner asked on 2026-11-30 for an issue designing how the tape path (`c_tape*.c`, buster#3743) reaches the
feature set of the full pipeline's front end and of the direct path, without losing speed, and replaces both, with
the direct path's and Tier 0's backends. This record has what was counted and timed for that design, which is
[buster#3817](https://github.com/buster14a/buster/issues/3817). Everything is
buster `main` at `c560fcbc7a74fe79e0f203198045c5460848c4f2`.

Two parts, made on two machines:

- `census/`: counts, no timings. A Develop build (`BUSTER_TOOLCHAIN=path ./build.sh`, the container's clang
  23.1.6, its glibc headers) in a Claude Code cloud container. Which path writes each unit, and what the full
  pipeline says about it.
- `9700x/`: timings on the Ryzen 7 9700X (`benchpress`), a Release build by `./build.sh --config Release` (CI's
  staged clang 23.1.4), every run under the lock (`exclusive.sh`), no other busy process listed in any hold.

## Which path writes a unit (`census/`)

`one.sh COMPILER WORK FILE` compiles one file three ways with plain `-c FILE -o OBJECT` and no other option, as
`test-direct --differential` does: `--no-direct` (the full pipeline), the default (the direct path, with
`BUSTER_TEST_DIRECT_BAILS`) and `--tape` (with `BUSTER_TEST_TAPE_BAILS`; its object must say `buster tape`). A line
of the `.tsv` is the file, the full pipeline's exit status, the bytes it printed, its warning and error lines,
whether the direct path wrote the object and its reason where it left, the same for the tape path, the `--tape`
run's status and bytes, and whether the two runs printed the same bytes. `count.py` makes the tables; `said.py`
reads the full pipeline's output for the units the tape path wrote (`*-said.tsv`); `summary.txt` is their output.

| | units | the full pipeline is silent | prints, status 0 | exits nonzero |
| --- | ---: | ---: | ---: | ---: |
| every C file under `tests/` (`tests.tsv`) | 4,967 | 1,545 | 967 | 2,455 |
| the direct path writes | 347 | 347 | 0 | 0 |
| the tape path writes | 1,170 | 491 | 446 | 233 |
| c-testsuite's single-exec programs at `5c727565` (`cts.tsv`) | 220 | 205 | 15 | 0 |
| the direct path writes | 192 | 192 | 0 | 0 |
| the tape path writes | 213 | 199 | 14 | 0 |

- **The direct path never writes a unit the full pipeline has something to say about.** The tape path does for
  679 of `tests/`'s units: 446 where the full pipeline warns (85 distinct flags; `-Wunused-value` 70 units,
  `-Wshift-count-overflow` 57, `-Wliteral-conversion` 41, `-Wconstant-conversion` 33,
  `-Wincompatible-pointer-types-discards-qualifiers` 32) and 233 that it rejects (73 distinct first errors by
  their first 60 bytes: "invalid or unsupported declaration" 27, an assignment to a `const` object 16, attribute
  combinations 13, incompatible pointer types 10). For those 233 the `--tape` command exits 0 with an object.
- **Of the 1,545 units the full pipeline compiles silently the tape path leaves 1,054** (92 distinct reasons) and
  the direct path 1,198; 1,032 are left by both. The tape path's first reasons: a name that isn't declared 168 (the
  builtins' names it has not bound), an attribute it doesn't know 147, a `#pragma` 72, a name that isn't a constant
  inside a type's constant 66, inline assembly 65, `typeof` 49.
- **22 units are the direct path's and not the tape path's**; 845 the other way.
- `bails.py` sorts the 357 distinct reason strings in `c_tape*.c` (`tape-bails.txt`, from
  `grep -ohE '_bail[a-z_]*\([^"]*"[^"]*"|bail\s*=\s*"[^"]*"' c_tape*.c`) by patterns: 54 are limits of the path's own
  tables, 126 are programs clang rejects too, 177 are constructs it does not compile yet. A first sorting, not a
  review of each line.

`tests/`'s files are fixtures of diagnostics as much as programs, and many need options this census does not give,
so its proportions say nothing about ordinary code: docs/tape-path.md in buster has Lua (33 of 33 units by the tape
path), musl (1,191 of 1,355) and `sqlite3.c`.

### Tier 1's functions that Tier 0 compiles

`t1.sh` runs `--tier1 --tier1-report -c` (`tier1.tsv`: the file, the status, and the report's `functions`,
`tier1`, `unsupported`, `fallbacks`). Over the 1,545 silent units of `tests/`: 2,446 functions asked, 2,303 by
Tier 1, **143 fall back to Tier 0, in 73 units** (`musttail` shapes, static chains, `eh_return`, functions that
call `setjmp`, realigned argument pointers). On `sqlite3.c` (the corpus's, with the 9700X job's options, in the
same container): 1,388 asked, 1,388 by Tier 1, no fallback, 1,280 functions dead after 7,077 inlined calls.

### A function's tokens against a window

`functions.py` counts the function bodies of the preprocessed `sqlite3.c` (the same container's `-E` output; a
crude tokenizer, bodies as the braces at depth 0 after a `)`; `functions.txt`): 2,674 bodies hold 568,451 of the
710,067 tokens; 68 bodies are longer than 1,024 tokens, 8 longer than 4,096, 3 longer than 8,192 and **one longer
than the tape path's window of 16,384** (28,599 tokens, 5.0% of the bodies' tokens); none is longer than 32,768.

## Timings (`9700x/`)

`sqlite3.c` is the frozen corpus's (sha256 `0a409f16…`, 9,507,037 bytes) with the 9700X job's options
(`-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE`). `compile.sh`
takes one hold a configuration: a warm-up, `perf stat -r 11` over whole processes, then five `--time-stages` runs.
One-lane configurations are pinned to CPU 2; the others take the lanes the driver gives them, eight here.
`summarize.py` prints the medians (`summary.txt`).

| `-c sqlite3.c` | elapsed | user cycles | instructions | of the stages' total: setup to `lower` | everything after |
| --- | ---: | ---: | ---: | ---: | ---: |
| the tape path (`--tape`), CPU 2 | 12.83 ms | 63.9 M | 157.68 M | | |
| the direct path (the default), CPU 2 | 16.92 ms | 83.6 M | 233.14 M | | |
| the full pipeline, Tier 0 (`--no-direct --lanes 1`), CPU 2 | 112.1 ms | 545.5 M | 1,204.7 M | 105.0 ms | 6.5 ms |
| the full pipeline, Tier 0, eight lanes | 112.4 ms | 588.6 M | 1,204.2 M | 98.4 ms | 7.7 ms |
| Tier 1 (`--tier1 --lanes 1`), CPU 2 | 576.7 ms | 3,008.7 M | 6,869.7 M | 119.8 ms | 458.0 ms |
| Tier 1, eight lanes | 221.9 ms | 3,195.0 M | 6,872.9 M | 110.7 ms | 108.4 ms (the lanes 100.6) |

- The full pipeline with Tier 0 gains nothing from eight lanes on this unit: 94% of it is the front end, on one
  lane. Tier 0 itself is 3.65 ms.
- A Tier 1 compile on eight lanes is half front end: 110.7 ms of 218.4.
- The comparison record of the same morning (`compiler-comparison-2026-11-30`) read Tier 0 at 219.4 ms and Tier 1
  at 729.5 ms on one CPU. Its instructions are these (1,204 M for Tier 0) and its user cycles 8% more (588 M
  against 545 M); the rest is the kernel's share, 617 M cycles there against 74 M here for Tier 0 and 875 M
  against 186 M for Tier 1. (buster's docs/tape-path.md describes the machine's memory in pieces in those hours, with huge pages
  not to be had; this record did not look for the cause.)

`quality.sh` builds `speedtest1` (the comparison record's unity file and options) by each configuration, links it
with clang, checks its `--verify` hash (`1248168 a7fa3957…` for all six), and times 11 rounds in rotation on CPU 2:

| `speedtest1` | task-clock | user cycles | instructions | instructions a cycle |
| --- | ---: | ---: | ---: | ---: |
| the tape path's code | 245.5 ms | 1,261.8 M | 3,390.0 M | 2.69 |
| the direct path's | 273.4 ms | 1,412.9 M | 4,581.4 M | 3.24 |
| Tier 0's | 218.0 ms | 1,107.9 M | 4,629.2 M | 4.18 |
| Tier 0's with `--tier0-no-inline` (the same object size) | 219.1 ms | 1,115.0 M | 4,629.2 M | 4.15 |
| Tier 1's | 146.6 ms | 715.7 M | 2,324.2 M | 3.25 |
| Tier 1's with `--tier1-no-inline` | 169.2 ms | 841.2 M | 2,625.2 M | 3.12 |

Tier 0's code is 11.2% faster than the tape path's while running 37% more instructions: its locals have homes in
registers, the tape path's are in the frame, and each use there waits for a store to forward.

## Files

- `census/`: `one.sh`, `count.py`, `said.py`, `t1.sh`, `bails.py`, `functions.py`; `tests.tsv`, `cts.tsv`, `tier1.tsv`,
  `tests-said.tsv`, `cts-said.tsv`, `tape-bails.txt`; `summary.txt`, `functions.txt`.
- `9700x/`: `common.sh`, `setup.sh`, `compile.sh`, `quality.sh`, `summarize.py`; `setup.log` (the build's hold);
  `results/compile/CONFIG/` (`perf.txt`, `perf.csv`, `stages.N.txt`, the object's `.comment`, the hold's `ps` and
  load before and after); `results/quality/` (`build.log`, each round's `perf` file, `hold.log`); `summary.txt`.
