# The linker's list of names, and how it is made (#6269)

December 30, 2026. Mod 4a of [the structure](https://github.com/buster14a/buster/blob/main/docs/structure.md) brings
`src/buster/tools/ci/restructure.linker.names`: where each definition of the linker and of its tests goes when they become modules. It isn't
in force. These scripts made it, and Mod 4b makes it anew with them on the `main` that it merges into.

- **Tree:** buster's `0d4dbfb47`, on the branch of Mod 4a, on top of Mod 3c and `main`'s `8d166b8bf`.
- **Tools:** the pinned clang 23.1.4 and its library, in a container with 4 CPUs. `/buster` and `/work` stand for the checkout and a directory
  for what comes between.

- **Made again** on `9538a55a8`, with `main` at `0c50033cd`, which has #6997, and #6939's `31d0c1da7`. It is the same list, and the account has the same numbers. `table.py` also has the two fuzzing builds since `483052738`,
  whose entries use some of the names.

| Script | Does |
| --- | --- |
| `table.py` | Writes `table.txt` for `modules --table`: the 12 builds with the linker's code, the modules of `modules.txt`, and each other file as one of its own |
| `names.py` | Reads `modules raw` and `restructure cut`, decides who declares what, and writes the list with the first lines of each new file |
| `sizes.py` | Asks clang how many elements a table has whose declaration needs a size (`sizes.json`) |
| `system.py`, `sysuse.c` | Which of the system's headers each new file needs, by the names that it uses itself (`system.json`) |
| `make.sh` | Makes the list and the move in a worktree, with the few changes by hand (`hand.py`) that let each file compile alone |
| `alone.sh` | Compiles each new file alone |
| `account.sh` | `restructure account`, for `build/compiler` and `buster-ld` |

`relist.sh` runs all of it, in 70 s. `make.sh` runs three times there: `sizes.py` and `system.py` need the moved files.

## Results

| | |
| --- | --- |
| The move | 5,200 pieces of 75 files, into 160 files. 2,560 lines dropped: first lines, `#include` lines, conditions about units |
| Each file alone | 165 files, 0 fail. With `-Wall -Werror -Wmissing-prototypes`, with `-Wmissing-variable-declarations`, and with the headers of glibc 2.39 (the container), 2.43 (CI) and 2.44 (the 9700X) |
| The account | `restructure: 7352 definitions in 2 builds, 4321 texts, 37 objects that units share, 0 more that programs have given up: 0 differences` |

**The first run of the account, still without the three tools of `build/compiler`, had 51 differences.** One was a condition of `driver.c` that the tool couldn't decide, and is written in another
form now. The other 50 were none, and came from what the tool took for one: an assertion under the name of what stands before it, `inline` as clang
has it in one unit, a structure that a new header only names, and names that the C library has.

**It isn't shown here** that `buster-ld` made of these files has today's machine code.
[The trial of December 28](../linker-modules-trial-6269-2026-12-28/README.md) had shown that for its own list, and Mod 4b shows it for the
list that it merges.

**The pull request that brings the list** ([buster#7011](https://github.com/buster14a/buster/pull/7011)) changes one line of the shipped sources, a condition of `driver.c`. `same-code.txt` compares its head `0fbebb691` with
its base, `main` at `98cde024a`, on the 9700X with the pinned clang 23.1.4: all five programs are the same files.
