# Static rows' entries written in runs: the RAD Debugger's units on the 9700X

[buster#3929](https://github.com/buster14a/buster/pull/3929) writes a static struct's entries of one token, a number or an enumerator's name that the member takes as it is, in a run past the initializer's walk and the store's lookups (`tape_cc_init_run`). Zydis, which `raddbg_main.c` includes, is mostly such rows of bit-fields. Over eight code placements `raddbg_main.c` compiles in 67.04 ms where it took 68.38 (-2.0%) and the five units in 133.01 ms for 134.41 (-1.0%), every object the same bytes.

The units are the frozen bundle of [tape-rad-9700x-2026-12-01](../tape-rad-9700x-2026-12-01/) (raddebugger `5b0d5f6`), compiled from `raddebugger/build` with its `options.sh`. "Before" (`main`) is `main` at `18f6be70c`, after [buster#3914](https://github.com/buster14a/buster/pull/3914) ([its record](../tape-rad-idents-3743-2026-12-01/)); "after" (`rows`) is that tree with this change's compiler sources ([`rows-src.patch`](scripts/rows-src.patch)). Release builds for `znver5`, timed under the 9700X's lock on CPU 2.

## What the rows cost

A unit of Zydis alone (its two files with the RAD Debugger's flags) took 92.4 M user cycles, and `tape_cc_init_store` and `tape_cc_initializer` were 22% of them. A throwaway count ([`rows-count.patch`](scripts/rows-count.patch)) of its static entries: 586,794, of which 370,306 for bit-fields; 249,340 one token for a bit-field and 117,808 one token for an integer (23,711 of those enumerators); 85,507 braced; 134,139 other (operations such as `A | B`). `raddbg_main.c` has 611,966, `sqlite3.c` 12,247 with no bit-fields, `metagen_main.c` 700.

## On the 9700X

| unit | default placement, before | after | | eight placements, before | after | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 10.93 ms | 11.00 ms | +0.7% | 10.98 ms | 10.96 ms | -0.2% |
| `raddbg_server_main.c` | 12.41 ms | 12.43 ms | +0.2% | 12.49 ms | 12.47 ms | -0.2% |
| `radbin_main.c` | 19.53 ms | 19.62 ms | +0.5% | 19.63 ms | 19.60 ms | -0.1% |
| `lnk.c` | 22.77 ms | 22.92 ms | +0.7% | 22.93 ms | 22.94 ms | +0.0% |
| `raddbg_main.c` | 68.23 ms | 67.00 ms | -1.8% | 68.38 ms | 67.04 ms | -2.0% |
| the five | 133.85 ms | 132.96 ms | -0.7% | 134.41 ms | 133.01 ms | -1.0% |
| `sqlite3.c` | 13.43 ms | 13.50 ms | +0.5% | 13.51 ms | 13.53 ms | +0.1% |

Twelve rounds at the default placement ([readings](9700x/ab-rows/runs.tsv), [summed](9700x/ab-rows/summary.txt)); five rounds at each of eight placements, each figure the mean of the placements' medians ([readings](9700x/sweep-rows/runs.tsv), [summed](9700x/sweep-rows/summary.txt)).

- `raddbg_main.c`: 1,269.4 M instructions to 1,225.2 M (-3.5%); user cycles over the eight placements 342.37 M to 334.94 M (-2.2%), lower at every placement.
- Zydis alone: 92.4 M user cycles to 85.5 M (-7.5%), 446.1 M instructions to 400.9 M, 17.43 ms to 16.22 ms ([counters and profiles](9700x/tiny-rows/)). In its profile after, `tape_cc_initializer` (with the run inlined) is 12.4% and `tape_cc_init_store` 6.1%.
- The other units have few such rows: their instructions are the same within 0.05%, and their times within 0.2% over the eight placements. `sqlite3.c` runs 0.19 M more instructions (+0.11%), the run asked first of its struct entries, which are mostly pointers and strings it leaves to the walk; +0.15% user cycles over the eight placements.
- **The objects are the same**: every run compiles each unit by both builds first and hashes the objects (`objects.txt`). The five units' `-g` objects and `sqlite3.c`'s, plain and `-g`, were compared apart in a cloud container: the same.

## Tests

- `test-tape`'s "static rows whose entries are written in runs" ([its source](scripts/rows-program.c)): bit-fields of every unit size, signed and unsigned, a `_Bool`'s and an enum's, at their ranges' ends, and integer members; in the rows what stops a run and lets it go on (an operation, a designator, a negative number, an array and a record member with braces and without, a short row, a trailing comma, rows without braces), and a `_Bool` member given 2. Clang's result, the path's with `-w` and without, and `main`'s object agree.
- Two refusals: another enum's enumerator as an enum member's entry in a static row (`-Wimplicit-enum-enum-cast`), and a constant one past its member's range as an entry of one token (`-Wconstant-conversion`).
- **The fuzzer** ([`rows_fuzz.py`](scripts/rows_fuzz.py), #3900's table fuzzer with members that are arrays and records, and a `-g` compile): random units of static rows of bit-fields, integers, floating members, pointers, arrays and records, entries of one token and of operations, enumerators of two enums (one negative, one past 32 bits), packed structs, designators, rows with and without braces, in functions and in statement expressions. Each compiled by `main` and by the change, with `-w`, without and with `-g`: the reason for leaving, the status, what was printed and the object must be the same. 4,000 units ([outputs](fuzz/)), 1,989 written by the path: none differ.
- **Faults** ([first campaign](faults/first.txt), [`faults-rows.sh`](scripts/faults-rows.sh); [second](faults/second.txt), [`faults-rows2.sh`](scripts/faults-rows2.sh)): eleven planted. Caught by `test-tape`: an enum's bit-field not asked of another enum's value (the first form missed that check, and this refusal found it), a signed bit-field's sign bit taken, a 2-byte unit written as one byte, an enumerator not marked used for the debug information. Caught only by the fuzzer at first: an integer member's range one past its high. Survived the first campaign and caught once tests were added for them: an enum's member not asked of another enum's value, a `_Bool` member's value not made its truth, the range fault again. Changing nothing observable: an `unsigned long`'s enumerator taken (the store checks it and passes it), the comma left to the walk (it takes it), the last operation's shape not cleared (the next entry clears it); one, the frame's highest index, matched several lines and wasn't planted (only an array's frame reads it).
