# Debug information for the wavefront compiler: the checks behind the design (2026-12-23)

The design is `docs/wavefront-debug-info.md` in buster, under [#4961](https://github.com/buster14a/buster/issues/4961).
Nothing of it is built. This record holds what the design rests on: a census of what clang writes, checks of the proposed
format in debuggers and other readers, two prototypes of the vector code, and the budget computed from them.

Everything ran in a cloud container, so **there are no timings here.** Instruction counts come from single-stepping. Cycle
prices are the 9700X's, from the earlier records that [`scripts/budget.py`](scripts/budget.py) names, and the rest of the
budget is estimated, as it says line by line. Tool versions, the CPU and buster's commit are in
[`results/provenance.txt`](results/provenance.txt).

## Results

| Question | Result | Script, output |
| --- | --- | --- |
| What does clang `-O0 -g` write for `sqlite3.c`? | 28,079 entries, 161,556 line rows, 14,740 debug relocations | [census.py](scripts/census.py), [census.txt](results/census.txt) |
| When does clang mark a row as a statement? | Four rules predict the mark of every one of the 161,556 rows | same |
| Do simpler rules stop debuggers in the same places? | "Marked when the line changes" does, on two programs. Marking every row changes gdb's `step` stops in both, and marking all but return addresses in one | [stepping.py](scripts/stepping.py), [stepping.txt](results/stepping.txt) |
| Can the vector code make the line table? | 160,748 rows of `sqlite3.c` in 3.63 M instructions and 563,711 bytes, read back exactly by `llvm-dwarfdump`. All but 19 of clang's 57,373 marks are there | [rows.c](scripts/rows.c), [rows.py](scripts/rows.py), [rows-design.txt](results/rows-design.txt) |
| Can it write functions, scopes, parameters and locals? | 25,247 events in 1.18 M instructions. All 20,406 entries and 9,167 location lists read back exactly | [entries.c](scripts/entries.c), [entries.py](scripts/entries.py), [entries.txt](results/entries.txt) |
| Do debuggers read variables and callers right at every instruction? | Yes, at 142 instructions in gdb and lldb. All 13 planted faults are caught | [every_instruction.py](scripts/every_instruction.py), [every-instruction.txt](results/every-instruction.txt) |
| Do they read structures passed in registers? | Yes, at every instruction: one whose first half is padding, one of 12 bytes, and one whose first register is reused before its second half is stored. That one needs a place for each half | [structures.py](scripts/structures.py), [structures.txt](results/structures.txt) |
| Do debuggers and linkers accept the object layout? | gdb gives the same answers for GNU ld, lld and `buster-ld`, with and without section garbage collection | [layout.py](scripts/layout.py), [layout.txt](results/layout.txt) |
| What do perf, valgrind, binutils and elfutils need? | See below | [readers.py](scripts/readers.py), [readers.txt](results/readers.txt) |
| Which layouts did a reader reject? | gdb can't say where a global is when its place is an address and an offset. lldb can't read a local through a frame base given as a list. readelf misreads a unit's bases when they come after its strings | [dropped.py](scripts/dropped.py), [dropped.txt](results/dropped.txt) |
| Which positions do macro tokens and `#line` have in clang, and which `-g` option wins? | Listed. `-dump-tokens` gives the place of all 88 tokens of a test file | [positions.py](scripts/positions.py), [positions.txt](results/positions.txt) |
| What do the drivers do with `-g` today? | `buster-wf-cc` ignores it. `buster-wf-opt` refuses `-g`, `-g1`, `-ggdb` and `-gdwarf-5` at `-O1` and above, and ignores `-ggdb3`, `-gline-tables-only` and everything at `-O0` | [engine.py](scripts/engine.py), [engine.txt](results/engine.txt) |
| How big is the engine's own object? | 1.168 times clang's instructions on `sqlite3.c`, with 8,864 callee-saved registers saved by 2,668 functions | same |
| What would `-g` cost? | An estimated 8.4% over an existing object and 9.5% into a new one, against a limit of 8% | [budget.py](scripts/budget.py), [budget.txt](results/budget.txt) |

## What the checks changed in the design

- **Inlined calls need an address of their own.** `addr2line`, `objdump --inlines` and `perf`, which runs `addr2line`, don't
  see one whose range is a numbered pair of offsets. Functions can stay numbered pairs in every reader tried.
- **`.debug_aranges` is worth its 48 bytes.** elfutils 0.190 finds no lines without it. clang leaves it out by default, and
  elfutils finds none in clang's objects either.
- **Functions past 2 MiB of text need four-byte offsets.** The usual three bytes don't reach, and `raddbg.o` has 4.2 MB.
  Lists that count from an address slot of their own are read everywhere too, but valgrind then stops naming variables.
- **Saved registers must be restored at `ret`.** `perf` found the caller's caller from none of 26 samples on a `ret`
  without those rows, and from all 49 with them.
- **A table without entries must be left out.** readelf warns about its header.
- **A row must start at every label and at the prologue's end,** even when the position doesn't change. Clang marks some of
  those rows, and without this they don't exist.
- **Looking lines up and packing them can't be one pass,** because marking jump targets needs the lines first.

## Limits

- The line-table prototype is fed clang's instructions, jumps and positions. The engine emits 17% more instructions, and
  how many rows its own positions give is not known.
- The entry prototype uses clang's names, scopes and lines, but its variables' homes are made up, in the engine's
  proportions, and every entry has the same type. It leaves out 13 scopes that clang splits into several ranges.
- The flags of a function's prologue and epilogue rows are given to the line-table prototype and aren't counted. Finding
  labels and jumps is counted, although the engine's encoder does that already.
- The debuggers and other readers saw hand-made objects, not the engine's.
- Not tried: the RAD Debugger's converter, gcc's choices, and anything on the 9700X.

## Running it

```bash
BUSTER_TOOLCHAIN=path ./build.sh --config Release     # in the buster checkout, for build/buster-ld
```

```bash
scripts/run_all.sh /path/to/buster
```

It downloads `sqlite3.c` 3.53.2, unless `WFDBG_SQLITE` names it, and checks its hash. The tools it needs are at the top of
[`run_all.sh`](scripts/run_all.sh).

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnsBqAMyvkAhhPZ5Uf6)
Model: Anthropic / claude-opus-5-6
