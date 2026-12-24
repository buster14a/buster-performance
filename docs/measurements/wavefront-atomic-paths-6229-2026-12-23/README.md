# Atomic accesses in `buster-wf-opt`, whatever expression names the object

For [buster#6244](https://github.com/buster14a/buster/pull/6244), which fixes the `_Atomic` half of
[buster#6229](https://github.com/buster14a/buster/issues/6229) and
[buster#6186](https://github.com/buster14a/buster/issues/6186).

**Compile time.** `wf_bench --sweep` on the Ryzen 7 9700X: `buster-wf-opt -O2`, head `dc358a7e2` over `626b6db2c`, eight
placements, the order main, head, head, main, four fresh copies a build and 25 rounds. The slowest placement reads 1.0046, which
is within the 1% gate. `table.md` has the ratios, `manifest` the revisions and hashes, `run.log` the holds, and `raw.tar.xz`
(see `ARCHIVED.tsv`) every sample. The commits that followed on the pull request only change tests.

**Again on a later `main`.** The inliner (buster#6251) and the initializers' walk (buster#6233) were merged after that, so
`a4b4b48fd/` has a second sweep: head `83175b6ee` over `a4b4b48fd`, with the same placements, copies and rounds. The means are
0.9998 (`sqlite3.c`), 1.0000 (`shell.c`) and 0.9999 (`lnk.c`), and the slowest placement reads 1.0041.

**Locks and fences.** `matrix.py` compiles 2,964 functions: each kind of access to each kind of `_Atomic` object, through each
kind of expression. It reads from the object which of the 1,812 that need a `lock` or a fence have none.

| Without one | `main` | with the fix |
| --- | ---: | ---: |
| `buster-wf-opt -O1` | 1,066 | 450 |
| `buster-wf-opt -O2` | 747 | 416 |
| `buster-wf-cc` | 520 | 520 |

What is left are pointers, `__int128`, `long double` and structs, which are plain in both drivers
([buster#5754](https://github.com/buster14a/buster/issues/5754)).

**Updates of an `_Atomic _Bool`.** `i6186.c` has 15 updates through 6 expressions, from both values: 180 results with the byte that
is stored. `main`'s `buster-wf-opt` gets 44 of them wrong at every level but `-O0`, compared with gcc 13.3. The fix gets none wrong.
clang 23.1.8 can't be the reference here: it stores 255 for `--` on a false `_Atomic _Bool`.
