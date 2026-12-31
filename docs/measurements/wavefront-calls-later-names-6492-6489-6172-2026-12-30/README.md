# Direct calls, `_Generic` and names declared later (buster#6492, #6489, #6172): generators (2026-12-30)

Each compares both drivers with clang (`SCRATCH` stands for a directory with the drivers). The numbers are of the branches that wait for buster#7000: `4b04fe55e` for the calls and
`_Generic`, `5895fe70a` with the later names. Objects of the eight corpora are main's (`5314f69e8`), 3,188 of 3,188, from both.

- `callfuzz.py`: direct calls, parameter types x arguments x positions x kinds of functions. main has another answer than clang for 123 of 300 units, these none but for the qualifiers of a
  transparent union's members.
- `aicall.py`: calls in `always_inline` bodies, in each other and in arguments, with string literals of three widths.
- `genfuzz2.py`: selections with faults in any association, as values, constants, initializers and in `sizeof`. `genscope.py`: names that the associations declare, by value.
- `latefuzz.py DRV BASE SEED N`: functions that use names declared in front of them or behind them. A valid unit has BASE's object. `latebatch.py`: the same in batches with common headers.
- `ailate.py`: `always_inline` bodies with such names, members and locals of the same names, nested, with up to 300 declarations in between.
- `heldorder.py`: held-back functions of seven kinds that name each other, at five tile sizes: one object at each, and clang's output. It finds 65 wrong units of 800 in `7b179a508`, which
  asked for an inline function's external definition while its name was hidden, and none in `5895fe70a`.
- `specdecl.py`: function specifiers and storage classes x declarators, 25,872 declarations.
- `dsrun.py DRV LIST`: runs a list of predictions, one program a line.

**What it cost, found with Pin on the RAD Debugger's programs:** each expansion of an `always_inline` body went through all names that were declared while functions waited, 3,400 for each of
360 expansions in radbin, 14.5% more instructions. sqlite3.c and shell.c have few such bodies and were at +0.3%. A body's rows are found once now.

The audit of buster#5564 with all branches together (buster `82226515b`, a merge that is only a checkpoint): 21 of its violations are accepted without a message, by either driver, where main
accepts 84 with `buster-cc` and 79 with `buster-opt`. Ten of the 21 are in a `static inline` function that nothing calls (buster#6501).

## PR #7175 on December 31

[Results for ac52e07e3a](7175-ac52e07e3a/README.md) include all three Ryzen 7 9700X comparisons, the five retests and the optimizer's 74 object pairs.
