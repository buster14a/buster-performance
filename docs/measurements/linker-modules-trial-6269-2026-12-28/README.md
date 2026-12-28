# A trial of Mod 4: the linker as modules (#6269)

December 28, 2026. Before Mod 4 of [the structure](https://github.com/buster14a/buster/blob/main/docs/structure.md) was planned, a trial
outside the repository made the linker's modules, built them in both ways, and timed that. It answers what the plan had to know. It is no
part of buster: Mod 4 makes the move again on its own `main`, with checks of its own.

- **Tree:** `a37aee0ea` of buster (3c of Mod 3, on `653676038`), which isn't on `main` yet. "Today" is that tree as it is.
- **Tools:** the pinned clang 23.1.4 in a container with 4 CPUs, and clang 23.1.1 on the 9700X, both with `--config` as named and
  `BUSTER_HOST_ARCH=znver5`.
- **Paths:** `/trial` stands for the trial's directory in the scripts.

## The move

`move/make-tree.sh` applies the list of names (`move/all.names`, written by `names2.py` from what `modules raw` prints) with
`restructure apply`, and then the changes by hand (`hand.py`). Three commits come before it, since the tool can't do these things yet.

| | |
| --- | --- |
| Files that compile alone | 28 of the linker, 8 of the base, 42 of the tests. Also with `-Wmissing-prototypes` and `-Wmissing-variable-declarations` |
| Interfaces, for other modules | 232 functions, 154 types, 175 macros, 29 inline functions, 4 tables |
| For a module's own files or the tests alone | 121 functions, 20 types, 39 macros, 8 tables |
| Uses of a later module | 1, which `modules.txt` has as a circle: `daemon_cache_map`. The objects' undefined names say the same |
| clangd 18.1.3 | No error in any of 175 files (`--check --check-lines=1-1`). `checks/jump.lua` in neovim 0.9.5 finds a definition in another module |

## The same code

`same-code --strict text`, today's one-file source against the same made of modules (`build/unity/`):

| Program | Result |
| --- | --- |
| `buster-ld` | The same: 438 functions and 1,010 other pieces |
| `benchmark-lanes` | The same: 12 and 53 |
| `benchmark-import` | The same: 61 and 373 |
| `benchmark-link` | The same: 48 and 443 |
| `benchmark-executable` | The same: 155 and 497 |
| `benchmark-foreign` | 3 of 611 pieces differ: today it reserves 1 TiB for the resolution, and the trial gave it `buster-ld`'s 64 GiB |

For the benchmarks this needs `os` to be shared with the rest of the process, and no `_GNU_SOURCE`, both as today. `benchmark-floors` wasn't
tried.

**Two steps give the same code as one.** `build/two-stage-same.sh` compiles each of the 36 files at `-O3` from C, and from C to LLVM's text
and from that to the object. 35 objects are identical files. In `driver.c`'s the name of one private constant differs.

`checks/two-steps.py` asks the same with the prototype's own Develop commands, for all 41 files that aren't tests, at `-O1`, which Mod 4 takes, and at
`-O3`. The results are in `checks/two-steps-O1.txt` and `checks/two-steps-O3.txt`, with both hashes of each file. At both levels 38 objects are identical
files. Those of `driver.c`, `tools.c` and `floors_benchmark.c` differ in the names of 1, 8 and 2 private constants, and every section, relocation and symbol
is otherwise the same. With one addition changed in the text between the two steps, the script reports both files that it was tried on. Its tree is
`a37aee0ea` with the move, the build and `checks/fix-bounds.py`, and the results name the hash of its sources.

## Build times on the 9700X

The linker's side alone, that is `build/compiler`, and in Release `buster-ld` too. `9700x/trial.py`, in holds of under two minutes, one or two
runs each: the differences are far beyond the noise. Seconds of wall and CPU time. All runs are in `9700x/results.txt`.

| | Today | Modules, `-O3` | Modules, `-O1` |
| --- | ---: | ---: | ---: |
| Develop, clean | 6.40 / 29.28 | 4.23 / 21.83 | 2.94 / 16.34 |
| The same, one step for each file | | 3.70 / 19.12 | 2.50 / 13.73 |
| `base.h`, a new declaration | 1.75 / 5.18 | 0.48 / 3.72 | 0.50 / 3.78 |
| `arena.h`, a new declaration | 1.75 / 5.21 | 0.49 / 3.75 | 0.48 / 3.73 |
| `import.c`, a changed function | 3.75 / 12.20 | 1.15 / 1.14 | 0.81 / 0.81 |
| `write_impl.c`, the same | 3.43 / 8.17 | 3.33 / 3.33 | 2.16 / 2.16 |
| `resolve.c`, the same | 3.59 / 6.61 | 1.68 / 1.67 | 1.15 / 1.14 |
| `convert.c`, the same | 3.99 / 9.89 | 1.03 / 1.04 | 0.73 / 0.73 |
| `tests/linker/driver.c`, the same | 2.51 / 3.32 | 0.26 / 0.26 | 0.26 / 0.27 |
| Release, clean, two runs | 21.45 / 91.49 | 17.46 / 60.59 | |

- **Today's clean builds** don't count CMake's 0.4 s. They have the splitters' compiles, which modules don't need.
- **`import.c` and the four below it** are the second build of each pair. The first one also reads again what the other scheme's edits had touched,
  since both share a tree.
- **The tests take as long:** `test-foreign` 15.05 s today, 14.79 s at `-O3` and at `-O1`.

In the container, through `./build.sh` with the prototype of the build (`build/BusterModules.cmake`, `build/CMakeLists.txt`):

| | Today | Modules |
| --- | ---: | ---: |
| Develop, clean | 20.2 / 51.7 | 9.2 / 32.3 (`-O3`) |
| Release, clean | 57.6 / 170.3 | 32.2 / 97.8 |
| ASan and UBSan, `-O1`, clean | 84.6 / 211.2 | 19.5 / 70.9 (at `-O3` 25.3 / 96.6) |
| TSan, `-O1`, clean | 18.4 / 45.5, without `buster-ld` | 7.2 / 25.4 |
| MSan, `-O1`, clean | | 18.1 / 64.8 |

With ASan `test-foreign` takes 52.2 s at `-O1` and 52.1 s at `-O3`, both at once with other work.

## What the unoptimized text changes with

Develop's second step runs only for a file whose text has changed. After a new line in a header, two things differed although no code did:

- **`!srcloc`** of inline assembly, which is an offset in all that clang has read. `build/irstep.c` writes 0 there.
- **The line of a called function's declaration,** in debug information that `-gno-call-site-info` leaves out.

Without them, neither the edit of `base.h` nor the one of `arena.h` changes any file's text: nothing is optimized or linked again. The edit of
`import.c` changes one.

## The tests

- **`link-foreign` can go.** With `buster-ld` in its place in 73 places, `test-foreign` passes but for nine checks that count the lanes' threads.
  With `checks/hooks.c` linked into `buster-ld` these pass too. `src/tests/arena_resources.c` passes with `buster-ld` as it is.
- **The call graph's check** reads the 81 files that Develop's first step writes: no cycle, the 6 allowed ones.
- **`checks/test.c`** keeps the tests in a process of their own. `checks/planted.c` has a test that crashes, one that aborts, one that calls
  `exit(7)` and one that calls `_exit(0)`: each costs that test alone. The first draft started the last one again for ever.

## Two faults of today's linker

| Fault | How it showed |
| --- | --- |
| `-r` reads the plan of the sections with `__start_` and `__stop_` after the conversion has given it back | ASan reports a use after return, as soon as `convert.c` and `relink.c` are objects of their own. In one unit the conversion is inlined. buster#6692 fixes it, and `checks/fix-bounds.py` is that change |
| The race of buster#6628 on the counts of `.eh_frame` | TSan reports it at `-O1`, with today's one-file build too, but not at `-O3`. TSan doesn't watch accesses of 64 bytes, and there clang makes them of the loop. With `race:executable_pool_frames` suppressed, nothing else is reported |

With both out of the way, `test-foreign`, `test-executable`, `test-import`, `test-lanes`, `test-link`, `test-inflate` and `test-zstd` pass with modules
under ASan with UBSan, TSan and MSan, but for the nine checks above and two that need a benchmark's stand-in, which the trial's build lacks. The suites
of the daemon and of its clients (1,702 and 458 checks) and `test-foreign-corpus` (1,318) pass with `buster-ld` and `build/compiler` from modules.
