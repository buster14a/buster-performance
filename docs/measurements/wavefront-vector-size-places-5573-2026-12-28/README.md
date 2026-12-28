# `vector_size` in every declarator and type name

For [buster#5573](https://github.com/buster14a/buster/issues/5573): what the change does against clang 23.1.8 and gcc 13, and what it
costs `buster-cc` and `buster-opt`. Base is `7ea5acc44`, head is `6970ebb63`.

## Against clang and gcc

Each row is one small program that all four drivers compile. It counts as right if ours gives what clang gives, or what gcc gives
where the two differ. `checks/all.sh` runs them all, with `BASECC`, `BCC` and `BOPT` for main's `buster-cc`, the head's and the
head's `buster-opt`; `checks/all.txt` is its output.

| Matrix | Rows | Not as clang or gcc | What these are |
| --- | ---: | ---: | --- |
| `positions` | 126 | 5 (main: 116) | `_Alignof` of an object, #6063, 4 times; `__builtin_types_compatible_p`, unsupported |
| `alignment` | 71 | 10 | `_Alignof` of an object, #6063, 4 times; refused with a message: alignment above 4,096, 3 times, an `enum`, `_Atomic` and `[[gnu::...]]` |
| `operands` | 3,568 | 23 (main: 1,354) | structures in casts (#5564), subscripts of vectors by vectors (#6062), shift counts beyond the lane's width |
| `conversions` | 44 | 13 | two structures of different types, a vector where an integer of its size is wanted, subscripts (#5564, #6062) |
| `conditional`, `alias` | 40 | 0 | |
| `unevaluated` | 30 | 2 | `sizeof(v && v)` and `sizeof(~f)` are accepted |
| `members` | 468 | 9 (main: 295) | an attribute at each place of a member's declaration, in a `struct`, a `union` and a packed one: gcc refuses 3 too, and 6 have `_Alignas` where C has none (#6619) |

`members.txt` counts what clang does alone. On main 243 valid layouts of the 468 were refused and 52 had another layout without a message.

`cross.py` calls functions with vectors of 4 to 256 bytes between our drivers and clang in both directions, `fuzz.py` compares random
expressions of vectors and scalars with clang's results. Seeds 0 to 2,500 gave no difference on the commit before the change to members, and seeds 3,000 to 3,150 none on the head.

## Objects and memory

`wf_gates --only build,objcheck` with main's drivers as `--parent-cc` and `--parent-opt`: all 1,839 objects are the same, byte for byte,
at `-O0` and at `-O2`, RAD's three units included. The run used the head's tree without the two new fixtures and with main's
`record_layout`, since main can't compile the new forms. The smallest peak memory of three runs over SQLite, its shell and Lua's 34 files
adds up to 340,384 KiB for main's `buster-cc` and 340,376 KiB for the head's.

## Compile time on the 9700X

Not finished: both sweeps, `buster-cc` and `buster-opt -O2` over all eight corpora, wait for the machine. The results follow here.
