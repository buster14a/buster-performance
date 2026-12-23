# C++ and Rust front ends: X0's measurements (buster#6135)

X0 measures what the design in buster's `docs/cxx-rust-frontends.md` still assumes, before any front-end code is
written. This record holds its inputs, tools and results.

| Part | Directory | State |
| --- | --- | --- |
| The frozen sources and headers | [`corpus/`](corpus) | done |
| What C++ units contain | [`census/`](census) | done |
| X0.1 Text speed | [`text/`](text) | done: 30.8 user cycles a token, under the stop rule's 45 |
| X0.2 Templates | [`templates/`](templates) | done, corrected on 2026-12-23: a template tape beats reading again on every unit |
| X0.3 The request model | [`requests/`](requests) | done: sound; pauses take 4.2% and 9.7% of the budget, the limit was 5% |
| X0.4 ABI feasibility | [`abi/`](abi) | done: feasible, without new micro-op codes |
| X0.5 Budget and memory | [`budget/`](budget) | done, corrected on 2026-12-23: 10.6 and 19.7 ms with checking, 8.5 and 16.0 planned |

Each directory's README has its result, how it was checked and how to run it again. The raw logs of the timings
(`text/raw/`, `templates/raw-2/`, `budget/raw-2/`) are off main's tree: `ARCHIVED.tsv` says how to get them. `templates/raw/` and
`budget/raw/` belong to the first versions of X0.2 and X0.5, which were corrected.

## The corpus

`corpus/make.sh DIR` builds it from the packages in `corpus/packages.txt` (Ubuntu 24.04: libstdc++ 13.3, LLVM and clang
23.1.8 at `8bd1f7f0e771`) and from released sources: nlohmann/json 3.11.3, fmt 11.0.2, pugixml 1.14 and ten of LLVM's own
`.cpp` files at the same revision. It has 7,290 files, and the SHA-256 of its `SHA256SUMS` starts with
`32f1e9c9d7f9de8d`. `corpus/units.tsv` lists the 17 units with their standard. Every compiler reads the same files, with
the flags that `corpus/flags.sh` prints (`-nostdinc` and the frozen directories in clang's own order).

## The counts

`X0=DIR census/run.sh` writes `census/counts.tsv` in about 25 seconds on four cores. `census/census.py` says what each kind
of row is made from. They are counts from clang's output, not timings.

- **Token classes are approximate.** A small tokenizer sorts braces into namespaces, classes and functions by the words in
  front of them.
- **Function tokens** come from line tables: a function's first line to the last line with code.
- **"By headers alone"** (`trace-headers`) compiles a unit's `#include` lines and nothing else.
- **`debug`** counts classes that clang's debug information describes in full, and **`debug-complete`** only those that the
  emitted code needs complete. Neither is a bound: the first has classes that are only mentioned, and both miss traits and
  rejected overload candidates.
