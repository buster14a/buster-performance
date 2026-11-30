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

## The RAD Debugger's converter reads it

When the first part landed, RAD's units had been compiled with `-g` and nothing of RAD run, and the owner asked:
"i want it checked". So `radbin`, RAD's converter from DWARF to the format its debugger loads, was built by clang
as RAD's `build.sh` builds it, and run on programs the tape path built with `-g`; and what it made of each was
compared with what it makes of clang's `-g -O0` build of the same unit. What differed and was the path's is fixed
in [buster#3822](https://github.com/buster14a/buster/pull/3822), merged on 2026-11-30 (`8e0adc05`).

**The check** is `scripts/rad-rdi.sh RAD COMPILER OUT`: for each of RAD's four units that need no library's
headers, clang's program and the path's (its `-g` object linked by clang with the same libraries), `radbin --rdi`
of both, `radbin --dump` of both RDI files, and `scripts/rdi-compare.py` over the two dumps: the procedures with
their types and frame bases, their parameters and locals with types and locations, the unit's objects, the
records' and enums' members, and each procedure's lines. `results/rad-rdi/before/` is main `5665f48f` (the first
part as merged), `results/rad-rdi/after/` the fix; `summary.txt` in each has a line a unit, `UNIT-compare.txt` the
comparison and `UNIT-compare-all.txt` every difference.

The converter takes every one of the path's programs without a word (it prints nothing and exits 0, as for
clang's), and `llvm-dwarfdump --verify` has no error and no warning for the four objects.

| over the four units | before | after |
| --- | ---: | ---: |
| procedures of clang's that the path's conversion has | 2,742 of 2,742 | 2,742 of 2,742 |
| ... whose type is spelled otherwise | 3 | 2 |
| ... whose parameters and locals have the same names and types | 2,665 | 2,669 |
| objects of the unit's that clang has, with the same type | 261 of 261 | 261 of 261 |
| records and enums with a name in both | 2,360 | 2,463 |
| ... of which one of clang's has members no like-named one of the path's has | 62 | 0 |
| records without a name of clang's with members no nameless one of the path's has | 53 | 0 |
| names of records, enums and typedefs that clang's conversion alone has | 173 | 70 |

(By unit, `radbin`, `raddbg_server`, `radlink`, `metagen`: 553, 368, 1,616 and 205 procedures.)

**What differed and was the path's:**

- *An anonymous member's members.* The converter takes a record's members from every `DW_TAG_member` in its
  entry's whole subtree (`rdi_from_dwarf.c`). clang writes the entry of a record or an enum that a member's
  declaration defines without a tag as the record's entry's child, after that member's, so an anonymous union's
  members are under the record's entry too, and the converter lists them as the record's (`DateTime`'s `week_day`
  and `wday`). The path wrote every type as the unit's child: valid, and what gdb and lldb read the same, but those
  members were missing from the converted record. It writes them as clang does now (`results/gdb-nested-types.txt`
  is gdb's `ptype` of the test's program; lldb's `type lookup` shows the same).
- *A type only a cast names.* clang keeps the type of a cast it compiles (and of one in an initializer's
  constant), so that a debugger can cast to it: `MemUnalignedPtr16`, `ptrdiff_t`, the thirty-eight
  `RDI_SectionElementType_*`. The path wrote entries only for what a declaration named.
- *`__uint128_t`, `__int128_t`, `__builtin_va_list`* were their types, not typedefs' names.
- *A declaration's later declarators.* The spelled type of a declarator's base was "the last specifiers read", and
  an initializer that named a type (a cast, `sizeof`) or a bit-field's width came between: `T a = (char)x, b;`
  gave `b` the type `long`, not `T`. In a statement expression, `__typeof__(expression)`'s object took the name of
  whatever specifiers were read before it where their type was the expression's (`ssize_t` for a `long`). Found by
  the comparison's one procedure whose local had a typedef's name clang's had not.
- *Qualifiers' order.* `const` and `restrict` on one pointer were two entries in the other order than clang's.
- *Entries written twice.* A pointer or a typedef's name reached again under itself through a record that waited
  (`typedef struct S S; struct S { S* next; }`) had two entries. `sqlite3.c`'s `-g` object has 46 typedef entries
  fewer for it.

**What differs still, and whose it is** (`results/rad-rdi/after/`):

- The path's conversions hold more: it compiles the static functions nothing calls (1,136 more procedures in
  `radbin`), with their locals and the types they name.
- 56 procedures have a result object that clang returns in place: clang gives it a location list, and the
  converter lists such an object among the thread variables. The path's is a frame's local.
- One function a unit (`raddbg_vsprintfcb`) declares objects before a `switch`'s first label; clang writes no
  entry for those, the path does.
- 13 procedures have an object declared by `__typeof__(expression)`: the path spells its type without the
  typedef's name the expression's type has in clang's (`long` for `ssize_t`): the generator's values carry a
  type's handle, not its spelling. In `docs/tape-path.md`'s list of what the debug information does not have.
- 2 procedures of `radlink` are defined with another spelling of their type than their first declaration has
  (`MSCRT_FeatFlags` for `U32`): clang's entry has the declaration's, the path's the definition's.
- 70 names are clang's alone: its own name for an array's bound's type in each unit, and sixteen or seventeen a
  unit from the intrinsic headers, whose `nodebug` functions cast to them (`__m128i_u`, `__loadu_si128`). The path
  writes nothing for a body without debug information.
- Lines: each common procedure's rows share their file; clang has more lines where it expanded `always_inline`
  functions into the procedure (radsort.h's in `d2r_convert`), the path more where a statement spans lines.
- Not the path's and not clang's: the converter makes one type node of all the arrays of one element type, so a
  dump's count for an array is that of whichever it met first (`rdi-compare.py` spells arrays without counts); and
  at a change of file it gives the row before an empty range.

**The tests** (buster's `test-tape`): the reader checks that a record's other children are the types without a
tag that the members before them name; a sixth probe program has every shape above (the nested types through a
pointer, an array, a qualifier and a function's result, one asked for before its record, a record written through
its own member's type, an enum no member has, the cast's type, the compiler's typedefs, the later declarators),
and its frozen text has the unit's typedefs, records and enums as a tree. `results/gdb-nested.txt` is gdb's
reading at the probe's stop. `scripts/planted_faults_nested.py` has 27 faults for what the fix added,
planted one at a time by `scripts/plant-faults.py TREE planted_faults_nested`: each fails the test
(`results/faults-planted-nested.txt`). The first round's test missed eight of them; the probe program got the
shapes that were missing (a member declared first as an array, a `volatile` one, a pointer to a qualified one, a
function's result, bit-fields after a width that names a type, a typedef's entry's line), and the checks that back
one another are listed in the file, not planted. The last round's one miss was a mask left off a record's place:
a write past a table's end that happened to land on mapped memory and gave the line program a file twice. An
entry's file is now the sixteen bits of its place by construction, and the reader refuses a file listed twice. `results/gcheck-summary-nested.txt` is `scripts/gcheck.sh` again
over c-testsuite's programs and the 4,992 C files of buster's `tests/`: 213 and 1,181 units the path takes, each
`-g` object its plain one with debug sections added, and clean to `llvm-dwarfdump --verify`.

**What it cost.** A compile without `-g` is main's still: `scripts/plain-unchanged.sh` finds every function's
instructions and relocations main's (231 functions), and on the 9700X (`scripts/measure-g.sh`,
`results/results-nested3.txt`, twenty rounds, each `perf stat -r 10` of main's compiler and the branch's, plain and
`-g`, the order rotating):

| | main `5665f48f` | the branch `364d841f` | main, `-g` | the branch, `-g` |
| --- | ---: | ---: | ---: | ---: |
| a whole process | 12.33 ms | 12.30 ms | 14.11 ms | 14.08 ms |
| user cycles | 63.27 M | 63.17 M | 71.24 M | 71.17 M |
| the kernel's cycles | 4.99 M | 4.94 M | 6.95 M | 6.91 M |
| instructions | 157,606,755 | 157,606,753 | 175,988,311 | 176,296,238 |
| mispredicted branches | 757,744 | 757,473 | 826,333 | 827,275 |
| page faults | 920 | 916 | 1,164 | 1,172 |
| the object | 1,449,024 bytes | 1,449,024 bytes | 2,210,864 bytes | 2,211,200 bytes |

The two plain objects are the same file, and each `-g` object without its debug sections is that file. Round by
round the branch's plain compile is between 1.09 M user cycles under main's and 1.15 M over it (the median 0.06 M
under), and between 292 instructions under and 288 over. Its `-g` compile runs 307,900 instructions more than
main's `-g` (0.17%), in the same cycles (round by round from 3.5 M under to 2.3 M over, the median 0.001 M over)
and the same time (the median of the rounds' differences 0.00 ms): 71 more types have entries (the casts' ones),
46 typedefs' entries are no longer written twice, and `.debug_info` is 324 bytes larger.

The fix's first shape (`results/results-nested.txt`, the branch at `51bad4b4`) ran 350,800 instructions more than
main's `-g`. `scripts/variants.sh` built that shape four more times on the 9700X, each with one of
`scripts/variants/`'s patches (against `51bad4b4`) taking one thing out, and counted each
(`results/results-variants.txt`; a count repeats to a few hundred instructions): the cast's hook and the 71
entries it writes 126.0 K (`sqlite3.c` has 3,680 casts), the base type given back before every declarator 92.3 K,
a mark carried from a type's definition to its member through the specifiers' reader 53.2 K, and the walk's
question whether a type is a record's child 48.6 K. The two that were on every declaration's way were moved off
it: the base is given back at a comma, and a record's own place says that its body defined a type, so its entry
alone looks at its members' types (`results/results-nested2.txt`, `9a41590b`: 286,700 more than main's; the counts
don't add, the two together gave back 64 K and not 145 K, as the reader they are inlined into was laid out
again). The last change makes an entry's file the sixteen bits of its place that hold it, whatever mark is above
them, for 21 K more: before it, one forgotten mask would have been a write past a table's end that no test saw
(the last fault round found that).

**After main's type names that define a record (buster#3811) were merged into the branch**, the same again,
twelve rounds (`results/results-nested-merged.txt`): main `c4b00fb2` against the merged head (built as
`6cc41662`; the PR's merge commit `87eefd2e` is that tree with its message written), whose plain unit is again
instruction for instruction main's (235 functions).

| | main `c4b00fb2` | the merged head | main, `-g` | the merged head, `-g` |
| --- | ---: | ---: | ---: | ---: |
| a whole process | 12.51 ms | 12.50 ms | 14.15 ms | 14.18 ms |
| user cycles | 64.19 M | 64.08 M | 71.34 M | 71.46 M |
| instructions | 157,629,237 | 157,629,295 | 175,739,841 | 176,048,035 |
| page faults | 915 | 921 | 1,159 | 1,177 |

The plain objects are the same file again; `-g` runs 308,200 instructions more than main's, and round by round
between 2.1 M user cycles under it and 1.7 M over (the median 0.15 M over, the mean 0.09 M under). The comparison
of the converter's readings at the merged head is `results/rad-rdi/after/`'s to the byte.

## Not done here

`raddbg_main.c` was not compiled with `-g` here (it wants FreeType's and X11's headers, which the container this
ran in did not have), so the converter read four of RAD's five units. `docs/tape-path.md` says what the debug
information does not have.
