# The tape path writes debug information, and a compile without `-g` costs what it did (buster#3743)

The owner asked on 2026-11-30: "make tape be able to generate full debug info. Don't make it slower." This is the
evidence for both halves: that a compile without `-g` runs the machine code it ran before and takes the cycles it
took, what `-g` costs and where, and what reads the debug information. The design is in buster's
`docs/tape-path.md` ("Debug information"); the tests are `test-tape`'s (`docs/commands/tape.md`). It landed as
[buster#3810](https://github.com/buster14a/buster/pull/3810), merged on 2026-11-30 (`c3857365`).

Every timing is the 9700X's (`benchpress`), under the lock, one hold a script, from Release builds made there by
`./build.sh --config Release` (`scripts/build.sh`), whole processes on CPU 2 of the frozen `sqlite3.c` (9,507,037
bytes, `/var/lib/buster-9700x/corpora/preprocessor-391e729af658`) with the 9700X job's options.

## A compile without `-g` is the one before

**The machine code.** The path is compiled twice: `c_tape.c` as before, and `c_tape_g.c`, the same unit with
`BUSTER_TAPE_DWARF` set, which a `-g` compile enters. `scripts/plain-unchanged.sh BASE HEAD OUT` compiles
`c_tape.c` of two trees with the build's flags and compares the objects' disassembly with relocations, once
without the unit's tests (whose strings and callers differ) and once as built:

```text
without the tests: every function's instructions and relocations are the base's (220 functions, 82843 lines)
as built: 218 functions but the tests' and the entries'; 0 differ
```

(main `7764f117` against the branch with main merged. The second line leaves out the tests' functions and the
entries, and reads past what moves with the tests' strings: a string's relocation is compared by its section, a
function's static object without clang's number for it, and not the symbol objdump prints beside a jump's
unrelocated target.)

**The 9700X** (`scripts/measure.sh`, `results/results-final.txt`): twenty rounds, each `perf stat -r 10` of
main's compiler, the branch's, and the branch's with `-g`, the order rotating by round. Medians of the rounds:

| | main `7764f117` | the branch `dcedd31e` | the branch, `-g` |
| --- | ---: | ---: | ---: |
| a whole process | 12.38 ms | 12.33 ms | 14.10 ms |
| user cycles | 63.60 M | 63.32 M | 71.23 M |
| the kernel's cycles | 4.99 M | 4.96 M | 6.87 M |
| instructions | 157,672,206 | 157,672,222 | 175,929,961 |
| mispredicted branches | 758,098 | 759,832 | 827,030 |
| page faults | 915 | 915 | 1,160 |
| the object | 1,449,024 bytes | 1,449,024 bytes | 2,210,864 bytes |

Round by round the branch's plain compile is between 0.83 M user cycles under main's and 1.57 M over it (the
median 0.20 M under, the mean 0.15 M under), and between 264 instructions under and 297 over. `-g` is 18.26 M
instructions (11.6%), 7.84 M user cycles (12.4%), 1.9 M of the kernel's cycles and 1.76 ms (14%) more than the
plain compile of the same binary.

The two plain objects are the same file, and the `-g` object without its debug sections is that file
(`llvm-objcopy --strip-debug`, the script's last lines).

**After main's `long double` (buster#3807) was merged into the branch**, the same again, eight rounds
(`results/results-merged.txt`): main `357980f7` against the branch `86ea68bd`, whose plain unit is again
instruction for instruction main's (231 functions).

| | main `357980f7` | the branch `86ea68bd` | the branch, `-g` |
| --- | ---: | ---: | ---: |
| a whole process | 12.34 ms | 12.30 ms | 14.06 ms |
| user cycles | 63.42 M | 63.22 M | 71.00 M |
| the kernel's cycles | 4.99 M | 4.95 M | 6.96 M |
| instructions | 157,606,757 | 157,606,877 | 175,988,404 |
| page faults | 916 | 920 | 1,166 |

The plain objects are the same file again.

## What `-g` costs, and how it got there

The readings of the branch as it went (`results/results-*.txt`, six rounds each; main's and the branch's plain
compiles read the same in each):

| the branch at | instructions, `-g` | user cycles | the kernel's | page faults | a process |
| --- | ---: | ---: | ---: | ---: | ---: |
| `0f9c00ae`, the first that worked | 196.83 M | 76.5 M | 7.3 M | 1,347 | 15.1 ms |
| `7bb969e8`: a function's end looks for open blocks only where one is open | 182.14 M | 73.7 M | 7.1 M | 1,344 | 14.6 ms |
| `61d8ae80`: rows noted and encoded eight at a time; a block's newlines looked at once; a typedef's pointer remembered | 176.23 M | 70.9 M | 7.3 M | 1,362 | 14.1 ms |
| `0cad0d3f`: the types' entries in rows that are named; addresses of eight bytes; enum tags behind a bit | 176.41 M | 71.3 M | 6.9 M | 1,161 | 14.1 ms |
| `8239c738`: tokens' lines from their block's events | 175.92 M | 70.8 M | 6.9 M | 1,164 | 14.0 ms |

(the plain compile: 157.67 M instructions, 63.2 to 63.6 M user cycles, 4.9 to 5.0 M of the kernel's, 918 page
faults, 12.3 to 12.4 ms.)

Each step came from a profile:

- `results/profile-first.txt`, `results/profile2-a/` (`scripts/profile2.sh`, 300 compiles sampled every 100,000
  user instructions, by symbol, plain and `-g`): `tape_cc_function` had 15.4 M instructions more with `-g`, 11 M of
  them on two lines of `tape_dwarf_function_end`, which looked at all 1,024 scope depths for a block left open.
- `results/profile2-b/` (cycles): the rows' opcodes, chosen by four branches a row as each was made, were 1.7 M
  cycles (`tape_dwarf_row_write` and `_row_change`); the front's lines 1.8 M; a pointer to a typedef's name, found
  by hash each time, 0.6 M.
- `results/page-faults-a/` (`scripts/page-faults.sh`: every page fault of 20 compiles by source line): 206 of the
  440 more faults were on the lines that read and write a type's entry's offset, a table of sixteen slots a type
  of which `sqlite3.c` has some 13,000 and names 2,650. `results/page-faults-b/` is after.
- `results/profile2-c/`, `profile2-d/`: after each of those.

## What reads it

- **`test-tape`** (buster's `c_tape_debug_test.c`): every run program compiled with `-g` against its plain object
  and read by the test's own reader; four programs stopped at lines they mark, their frames read as a debugger
  would and compared with frozen texts. `scripts/gdb-frames.py` is how each frozen text was checked against gdb
  15.1: the program's object linked with `scripts/gdb-main.c`, which passes a `stop` function as the probe, a
  breakpoint there, and the caller's frame, arguments, locals and backtrace at each stop
  (`results/gdb-scopes.txt`, `gdb-types.txt`, `gdb-parameters.txt`, `gdb-lines.txt`). lldb 18.1 reads the same
  frames.
- **Faults planted** (`scripts/planted_faults.py`, `scripts/plant-faults.py`, `results/faults-planted.txt`):
  twenty-two faults put into the writer one at a time, the tree built and `test-tape` run. All twenty-two fail
  it; the file has the first message of each.
- **`scripts/gcheck.sh FILE [OPTIONS]`**: a unit's plain object and its `-g` object by the path: the `-g` one
  must be the path's, be the plain one once its debug sections are taken out, and pass `llvm-dwarfdump --verify`
  with no error and nothing it warns of. Over c-testsuite's 220 single-exec programs and the 4,954 C files of
  buster's `tests/` (`results/gcheck-summary.txt`): 213 and 1,180 are units the path takes, every one of them
  passes; the others are units the plain compile leaves. `sqlite3.c`'s object passes the same check in
  `scripts/measure.sh`.

- **The RAD Debugger's units** (`scripts/rad-units.sh`, `results/rad-units.txt`), the units `-g` was last
  refused for: `radbin_main.c`, `raddbg_server_main.c`, `linker/lnk.c` and `metagen/metagen_main.c` at
  [raddebugger `5b0d5f6`](https://github.com/EpicGamesExt/raddebugger/tree/5b0d5f67a46af5fffa52322e95a116dabf393103),
  with `build.sh`'s debug options, compile by the path with `-g`: each object is its plain one with debug sections
  added and passes `llvm-dwarfdump --verify` with no error and no warning (973 to 2,623 functions' entries, 93 to
  209 files in the line program).

## Not done here

`raddbg_main.c` was not compiled (it wants FreeType's headers, which the container this ran in did not have). The
RAD units were compiled, not linked or run: nothing of that checkout was built or executed in the session that did
this work, so its converter (`radbin --rdi`) has not read the path's DWARF yet. `docs/tape-path.md` says what the
debug information does not have.
