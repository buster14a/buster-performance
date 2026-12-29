# One reader of declarators (buster#6202, T2), 2026-12-28

How the change was checked beside the repository's gates. The base is `df9fc2412`, `main` at `ae2a72ab9` with buster#6647. All of it ran
in a cloud container with clang 23.1.8 and gcc 13.3. Only the sweeps below are timings. The scripts have the paths of that container.

| Script | Does | Result |
| --- | --- | --- |
| `objects.sh DRIVER OUT` | compiles SQLite, Lua, musl, c-testsuite, three programs of RAD and the value fixtures, 2,217 objects | all equal to the base's with both drivers, but for `lnk.o`, which has the time of its compile |
| `trace.py TREE` | makes the engine print every local, member and file-scope name with its whole type, by structure | equal in 2,294 of 2,296 units. The two are fixes: a member's `const` behind an attribute, and a function that a statement expression declares |
| `sizes.py DRIVER...` | 15 type names with a variable size in 27 places: how often `f()` in them runs | 403 programs, none differs from clang and gcc. The base differs in 105 |
| `random.py SEED N DRIVER...` | random types in 17 places, once as a declarator and once as a chain of typedefs, and broken declarators | no valid one is refused and no type is wrong. Of the broken ones, some are accepted: see below |
| `defer.py DRIVER...` | sizes in 18 parameter lists and bodies, by how the function is defined and called | at `d5606d563`, 1,200 programs for each driver: `buster-cc` differs from clang and gcc in 74 and `buster-opt -O2` in 76, all the refusal in [#6695](https://github.com/buster14a/buster/issues/6695) |
| `places.py DRIVER...` | 37 forms of a declaration in 23 places, with a `vector_size` and with `V=` without one | 851 units each. Without it: 0 wrong at `7c38c6ef7`; it found `sizeof(({ int f(void); f; }))`, which was 4 up to `2e7713ef0`. With it: 0 wrong on a trial join with #6656 at `fcd28c4a9` |
| `extents.py` | 17 sizes, constant, folded, variable and invalid, in 32 places, against clang, gcc and main | 544 programs. At `a82726dab` it found two wrong sizes, one of them on main too. At `93a064b69` 6 are left, as on main: 4 negative sizes are refused that clang takes, 2 undeclared names are accepted |
| `casts.py` | casts of 15 operands to 17 types in 4 places, against clang and gcc | 1,020 units. At `24da106e5` 13 invalid ones are accepted, as on `main` before |
| `units.sh units.txt` | short units against clang, gcc and both drivers | what is left is named below |

**Invalid code that is still accepted,** each by its owner: negative sizes and mistakes in a size's expression, `int a[1 *]` (C3); `restrict` on
something that isn't a pointer and `int __extension__ x;` (T3); whatever stands in the parameter list of a prototype that nothing uses
(buster#5976); `vector_size` in a cast's type (buster#6656).

## Timing on the Ryzen 7 9700X

`wf_bench --sweep` of buster `5e109e423b` against `main` at `5752ce0abe`, with five corpora at eight placements. Each directory has the raw
samples, the manifest and the report.

- `sweep-buster-cc`: within the 1% gate. The means are 1.0012 to 1.0056 and the slowest of 40 cells reads 1.0090. One cell, ctest220 at
  p2112, read 1.0106 first and 1.0073 with twice the copies.
- `sweep-buster-opt`: `buster-opt -O2`, within the gate. The means are 0.9968 to 1.0021 and the slowest cell reads 1.0062.
- `counts.txt`: instructions in user mode of both drivers for SQLite and Lua, the first of two runs that agree to 700 instructions, for the sweeps' pair (`old-`), for `13db96268e`
  against `c9bc9002d` (`new-`) and for `4d7d836caa` against `43a1502876` (`now-`). The change costs the same in all three, to 0.011 percentage points, so
  the sweeps hold for the head that was queued.

## Joining buster#6656

`join-with-6656.patch` is what #6656 (`0c29ec9267`) adds to this change's `7eaa6cde40` in a tree where the two were joined, compiler sources only.
It is a reading aid: `main` has moved since, so it doesn't apply as it is.
