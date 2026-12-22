# Wavefront: string literals left open (buster#5894)

Main `890cd6b78c0ba6481f7083c202ea6e6330bf086c` against the PR's head `dc25047595da204305c74ee638ecbba7c02408cb`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold per source file, pinned to CPU 2.
- **Binaries:** `setup.sh`, with buster's pinned clang 23.1.4, `-DBUSTER_WF_HOT_PAD_BYTES=N` and `wf_pad.o`
  (`-DWF_PAD_BYTES=N`) linked first. `hashes.txt` has their SHA-256; `wf_bench --check-placements` passed for both sets.
- **Run:** `gate.sh`: `wf_bench --pair --reps 41 --copies 8`, arms main, head and main-again (the A/A control), and
  `perf stat` for the instructions.

Mean of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread | instructions |
| --- | --- | --- | --- | --- | --- | --- |
| sqlite3.c | p0 | 9.104 ms | 1.0009 | 1.0013 | 0.31% | +0.15% |
| sqlite3.c | p16 | 9.111 ms | 1.0013 | 1.0006 | 0.27% | +0.15% |
| sqlite3.c | p32 | 9.134 ms | 1.0000 | 0.9989 | 2.22% | +0.15% |
| sqlite3.c | p48 | 9.109 ms | 1.0000 | 0.9988 | 1.93% | +0.15% |
| sqlite3.c | p1040 | 9.126 ms | 1.0001 | 0.9995 | 0.64% | +0.15% |
| shell.c | p0 | 3.351 ms | 1.0002 | 1.0024 | 0.60% | +0.19% |
| shell.c | p16 | 3.335 ms | 1.0032 | 1.0005 | 0.44% | +0.19% |
| shell.c | p32 | 3.333 ms | 1.0054 | 1.0027 | 0.26% | +0.19% |
| shell.c | p48 | 3.342 ms | 1.0021 | 1.0016 | 0.25% | +0.19% |
| shell.c | p1040 | 3.336 ms | 1.0038 | 1.0034 | 0.25% | +0.19% |

Mean over the placements: `sqlite3.c` 1.0005 (control 0.9998); `shell.c` 1.0029 (control 1.0021). Objects are identical in every run.

## Before the merge with main (`second/`)

Commit `ae5ba4a` against main `7407a40`, the same run:

| Unit | Placement | main | head | main again | main's copy spread | instructions |
| --- | --- | --- | --- | --- | --- | --- |
| sqlite3.c | p0 | 9.197 ms | 0.9980 | 0.9993 | 0.44% | +0.15% |
| sqlite3.c | p16 | 9.171 ms | 1.0014 | 1.0000 | 0.22% | +0.15% |
| sqlite3.c | p32 | 9.194 ms | 0.9998 | 1.0017 | 0.26% | +0.15% |
| sqlite3.c | p48 | 9.169 ms | 1.0004 | 1.0012 | 0.17% | +0.15% |
| sqlite3.c | p1040 | 9.106 ms | 1.0025 | 1.0045 | 0.31% | +0.15% |
| shell.c | p0 | 3.352 ms | 1.0006 | 1.0026 | 0.43% | +0.20% |
| shell.c | p16 | 3.338 ms | 1.0058 | 1.0014 | 0.80% | +0.20% |
| shell.c | p32 | 3.348 ms | 1.0015 | 1.0023 | 0.39% | +0.20% |
| shell.c | p48 | 3.334 ms | 1.0049 | 1.0017 | 0.21% | +0.20% |
| shell.c | p1040 | 3.353 ms | 1.0039 | 1.0007 | 1.29% | +0.20% |

Mean over the placements: `sqlite3.c` 1.0004 (control 1.0013); `shell.c` 1.0033 (control 1.0017). Objects are identical in every run.

## The first version (`first/`)

Commit `7423028` tested the string's range for a newline apart from the search for its closing quote. With 4 copies and
25 rounds, `sqlite3.c` read 1.0113 at p1040, where one of head's four copies read 1.034 and the others 1.002 to 1.005.
The later commits put the newline into the closing quote's mask, and their gates ran with 8 copies.

| Unit | Placement | main | head | main again | main's copy spread | instructions |
| --- | --- | --- | --- | --- | --- | --- |
| sqlite3.c | p0 | 9.197 ms | 0.9998 | 0.9998 | 0.28% | +0.16% |
| sqlite3.c | p16 | 9.175 ms | 1.0054 | 1.0014 | 0.14% | +0.16% |
| sqlite3.c | p32 | 9.231 ms | 1.0049 | 0.9973 | 0.89% | +0.16% |
| sqlite3.c | p48 | 9.209 ms | 1.0019 | 1.0044 | 0.25% | +0.16% |
| sqlite3.c | p1040 | 9.196 ms | 1.0113 | 1.0028 | 0.30% | +0.16% |
| shell.c | p0 | 3.357 ms | 0.9988 | 1.0019 | 0.87% | +0.22% |
| shell.c | p16 | 3.329 ms | 1.0076 | 1.0084 | 0.17% | +0.22% |
| shell.c | p32 | 3.345 ms | 1.0063 | 1.0005 | 0.10% | +0.22% |
| shell.c | p48 | 3.330 ms | 1.0088 | 1.0060 | 0.19% | +0.22% |
| shell.c | p1040 | 3.346 ms | 1.0048 | 1.0006 | 0.52% | +0.22% |

## Correctness

- `gates.log`: `wf_gates --arch vector` on the head, nine of nine gates.
- 1,975 corpus objects (SQLite, Lua, musl, c-testsuite, the RAD Debugger) are main's bytes, but for `radlink`, whose
  `__TIME__` differs (clang's own object of it does too).
- `probe.py`: hand-written programs and a 129-column sweep, LF and CRLF, against clang and gcc.
- `fuzz.py`: random open and spliced strings against clang, with main as a third arm. `fuzz.log`'s mismatches are closed
  strings that clang refuses for another reason (`#if "x"`, `#ident U"x"`), the size of `#x` where a splice stands right
  before the newline (clang spells the newline too), and one string hidden behind a `#` in the middle of a line, which
  the engine takes for a directive, on main as well.
