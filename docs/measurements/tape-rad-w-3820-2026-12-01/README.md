# The RAD Debugger's units back on the tape path: what took them off, and the fix on the 9700X

On `main` at `7edaaff1a` none of the RAD Debugger's five Linux units compiles with `-c --tape -w`. Each leaves the tape path at one of [#3820](https://github.com/buster14a/buster/issues/3820)'s checks, and the full pipeline behind it stops at an error of its own, so the compile exits 1. With [buster#3883](https://github.com/buster14a/buster/pull/3883) all five are the path's again, and their objects are the ones the last revision that compiled them wrote.

Everything here is the frozen bundle of [tape-rad-9700x-2026-12-01](../tape-rad-9700x-2026-12-01/) (raddebugger `5b0d5f6`), compiled from `raddebugger/build` with its `options.sh`. The 9700X's readings were taken under its lock, on CPU 2, from Release builds for `znver5`.

## What took the units off the path

A scaffold build of `ee4b60cd0` logged every reason that names a `-W` flag and passed it ([the patch](scripts/scaffold-log-and-pass.patch), [the script](scripts/bp-discover.sh)). With those passed, every unit compiled by the path. The counts by reason ([per unit](discovery/)):

| reason | `metagen` | `raddbg_server` | `radbin` | `lnk` | `raddbg` |
| --- | ---: | ---: | ---: | ---: | ---: |
| a pointer's conversion between types that aren't compatible | 241 | 241 | 250 | 245 | 250 |
| a statement's value without an effect | 25 | 38 | 262 | 1,017 | 512 |
| a comma's left operand without an effect | 7 | 7 | 205 | 189 | 305 |
| a comparison of an object with itself | 2 | 3 | 2 | 2 | 12 |

The same scaffold in the `-g` unit printed each hit's file and line for three of the units ([places](discovery/)). Two separate causes:

- **The pointer conversions were a false positive.** They are `_mm_loadu_si128((const __m128i*)p)` and its like: 204 of `metagen`'s 241 in `third_party/martins_memfun/memfun.h`, the rest in `sha256.h`, `sha1.h`, `xxhash.h` and `base_core.c`. The parameter is `__m128i_u const*`, and `__m128i_u` is `__m128i` with `__aligned__(1)`. That is one type to clang and to the full pipeline, which print nothing, and two type handles to the path.
- **The other three are warnings, and `-w` turns warnings off.** `clang -w` and `--no-direct -w` print nothing for `x;`, `(x, x + 1);` and `if (x == x)`. The path read `CDirectRequest.quiet` nowhere and left for them all the same.

## The fix

[buster#3883](https://github.com/buster14a/buster/pull/3883): vectors of the same elements and size are compatible, and the three warning-only checks leave the unit only where `-w` is not given. A pointer's conversion still leaves under `-w`: its reason holds `-Wincompatible-pointer-types`, an error by default that `-w` keeps.

## On the 9700X

Base is `7edaaff1a`; head is the same tree with the fix applied ([`bp-fix-measure.sh`](scripts/bp-fix-measure.sh); the readings are in [`9700x/`](9700x/)).

| unit | base | head | head's time | user cycles | the kernel's | instructions |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| `metagen_main.c` | exits 1 | the tape path | 13.25 ms | 59.98 M | 13.38 M | 177.60 M |
| `raddbg_server_main.c` | exits 1 | the tape path | 14.40 ms | 66.68 M | 13.05 M | 196.83 M |
| `radbin_main.c` | exits 1 | the tape path | 22.09 ms | 102.90 M | 19.44 M | 320.21 M |
| `lnk.c` | exits 1 | the tape path | 25.15 ms | 120.33 M | 18.97 M | 351.10 M |
| `raddbg_main.c` | exits 1 | the tape path | 79.94 ms | 389.94 M | 52.99 M | 1,484.81 M |

The time is `perf stat`'s task clock, the mean of 15 whole processes. Base's bail reason for every unit is the pointer's conversion, the first check each reaches ([`rad.tsv`](9700x/rad.tsv)).

**`sqlite3.c` is unchanged.** The job's own step (`measure-compile --runs 3`, the corpus's frozen file and its four defines):

| | base | head | |
| --- | ---: | ---: | ---: |
| `--tape -c`, user instructions | 162,922,356 | 162,928,710 | +6,354 (+0.004%) |
| `-c` (the direct path), user instructions | 232,979,203 | 232,979,734 | +531 |

Each figure is the median of three runs. `tools/ci/compile-instructions-tape.txt` holds 162,920,467, and head is 0.005% above it, inside the gate's half percent. Both paths' objects of `sqlite3.c` are byte for byte base's ([hashes](9700x/sqlite-objects.txt)).

## The objects are the ones the units had

`40feac918` is the last revision that compiled the units, and the one [tape-rad-9700x-2026-12-01](../tape-rad-9700x-2026-12-01/) timed. Each unit was compiled by that revision's compiler and then by head's, one after the other ([`bp-objects.sh`](scripts/bp-objects.sh), [the output](9700x/objects.txt)):

| unit | symbols | differ |
| --- | ---: | --- |
| `metagen_main.c` | 1,280 | none: the same file |
| `radbin_main.c` | 2,231 | none: the same file |
| `lnk.c` | 3,006 | none: the same file |
| `raddbg_server_main.c` | 1,392 | one byte of `lnx_dmn_process_alloc`'s 1,615 |
| `raddbg_main.c` | 4,721 | one byte of `lnx_dmn_process_alloc`'s 1,615 |

That one byte is [buster#3821](https://github.com/buster14a/buster/pull/3821)'s fix, which merged after `40feac918`: the retry loop of `LNX_RETRY_ON_EINTR(open(...))` jumps back to after its spill. `metagen`'s and `radbin`'s hashes are also the ones that record lists.

## The checks

- **`test-tape`**: 79 programs and 96 refusals pass, with `--cross-check` too. The new program has the three warnings and the vector's two typedefs and is compiled with `-w`, as every program is. Three new refusals are compiled without `-w` and must also compile with it. Two more are pointers to vectors of other elements and of another size.
- **Eleven faults** planted in the change, one at a time, each fail `test-tape` ([`faults.sh`](scripts/faults.sh), [its output](faults.txt)).
- **The differential** (`test-tape --differential`, the correctness inventory's two rows, with the frozen corpus's predefines and headers) gives the same verdict for every file on base and on head: 163 differ, 4,411 leave and 486 are written of `tests/`'s 5,060, and 2, 20 and 198 of c-testsuite's 220 ([the lists](differential/)). It compiles without `-w`, so it could not have shown the regression. This run was in a cloud container, not on the 9700X.

## Files

- `9700x/`: `rad.tsv`, each unit's `perf stat` on head (`head-*.stat`), base's logs and bail reasons, `sqlite-*.txt` (the instruction step's output for both builds and both paths), `objects.txt`, and the busiest processes and load before and after the run.
- `discovery/`: `*.reasons.txt` are the scaffold's counts by reason; `*.places.txt` are the `-g` scaffold's hits by file and line.
- `differential/`: the sorted verdict lists, the same for base and head.
- `scripts/`: what ran. `bp-units.sh` reproduces the failure on any build; `fndiff.py` is the function comparison from [the long double record](../tape-path-3743-2026-11-29/small-units/long-double/).
