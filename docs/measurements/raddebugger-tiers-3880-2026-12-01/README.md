# The RAD Debugger by Tier 0 and `--tier1` (buster#3880)

buster#3880 asks CI to build the RAD Debugger's programs by clang, Tier 0, `--tier1` and the tape path, and to require
every buster build's outputs and exit statuses to be clang's. buster#3885's harness, `test-raddebugger`, runs clang
against the tape path. On `main` the full pipeline compiled none of the five units
([raddebugger-ci-3880-2026-12-01](../raddebugger-ci-3880-2026-12-01), `logs/probe-on-main.txt`). This is the evidence
for the branch `claude/stoic-pasteur-4zqs3j`, which makes Tier 0 and `--tier1` compile all five. Its PR has the design.

## Inputs and machine

- [EpicGamesExt/raddebugger `5b0d5f6`](https://github.com/EpicGamesExt/raddebugger/tree/5b0d5f67a46af5fffa52322e95a116dabf393103),
  fetched by buster#3885's `tools/ci/fetch-raddebugger.sh` and unmodified, but for the scratch tree below.
- **buster:** the branch merged with `main` `cda7be64` and with buster#3885's head `60778179` (the harness), built
  Release with CI's LLVM 23.1.4. The tests ran on its Develop build.
- **Machine:** a Claude Code cloud container with 4 CPUs of an Intel Xeon @ 2.10 GHz with AVX-512 (F, BW, VBMI, VL),
  15 GB, Ubuntu 24.04. The reference compiler and linker are CI's clang 23.1.4.
- **RAD's build packages:** `libx11-dev`, `libxext-dev` and `libfreetype-dev` were installed; Ubuntu 24.04's
  `libgl-dev`, `libegl-dev`, `libegl1`, `libglx-dev`, `libxfixes-dev`, `libxrandr-dev` and `libxrender-dev` `.deb`s
  were checked against the archive's signed index and extracted into a local directory. A `pkg-config` wrapper added
  that directory's headers, and `LD_LIBRARY_PATH` its libraries.

## What stopped the units

The first errors on `main` were AVX-512 intrinsics, a 16-byte atomic and an offsetof. To see what they hid, a scratch
copy of the tree worked around each (`logs/scratch-tree.patch`). The patch makes `OffsetOf(T, u_debugreg[n])` a
multiplication, `ins_atomic_u128_eval_cond_assign` an 8-byte CAS, and `memfun.h`'s target, like the AVX-512 headers'
targets in a copy of clang's resource directory, include `avx512vl`. With those, both tiers compiled all five units,
and `test-raddebugger --builds tier0,tier1` agreed with clang on all eight runs (`logs/scratch-tree-workarounds.txt`).
So these three were the only obstacles, and the branch fixes each in the compiler:

1. **AVX-512F without AVX512VL:** `memfun.h`'s `target("avx512f,avx512bw,avx512vbmi,bmi,bmi2")` and clang 23's
   512-bit intrinsics' `target("avx512bw")`. Rows of AVX-512F's own forms now run whole, Tier 0 has an EVEX transport
   of AVX-512F's forms alone, and a 64-byte operator is one zmm row.
2. **`__atomic_compare_exchange_n` of an `__int128`** under `-mcx16` (`lnk.c`): a `lock cmpxchg16b` leaf.
3. **`__builtin_offsetof` with an index that isn't a constant** (`linux_demon.c`): a runtime `size_t`.

## Results

- **Every unit at both tiers** (`logs/units-at-both-tiers.txt`): exit 0, no error.
- **`test-raddebugger --builds tier0,tier1,tape`** (`logs/test-raddebugger-timed-runs.txt`): three runs, each passed.
  All four builds were built, the five tape objects were the tape path's, and all eight runs agreed with clang -O0. The
  first run is `logs/test-raddebugger-all-builds.txt`.

  | builds | wall | CPU | peak |
  | --- | ---: | ---: | ---: |
  | clang, Tier 0, `--tier1`, tape (3 runs) | 30.9 to 31.8 s | 54.1 to 55.8 s | 3,943 to 4,130 MiB |
  | clang and tape (the default, 1 run) | 12.8 s | 19.8 s | 584 MiB |

- **Each unit's compile** (`logs/unit-compile-costs.txt`), the least of 3 runs, one process alone:

  | unit | clang -O0 | Tier 0 | `--tier1` | tape |
  | --- | ---: | ---: | ---: | ---: |
  | `metagen_main.c` | 0.51 s, 124 MiB | 0.33 s, 186 MiB | 0.46 s, 251 MiB | 0.05 s, 52 MiB |
  | `raddbg_server_main.c` | 0.64 s, 135 MiB | 0.38 s, 234 MiB | 0.55 s, 319 MiB | 0.05 s, 54 MiB |
  | `radbin_main.c` | 1.35 s, 185 MiB | 0.52 s, 308 MiB | 0.98 s, 611 MiB | 0.08 s, 62 MiB |
  | `lnk.c` | 2.45 s, 248 MiB | 0.63 s, 358 MiB | 1.44 s, 659 MiB | 0.08 s, 63 MiB |
  | `raddbg_main.c` | 6.53 s, 584 MiB | 4.91 s, 2,173 MiB | 7.48 s, 4,062 MiB | 0.26 s, 106 MiB |

  `raddbg_main.c` makes the tier builds' cost. At `--tier1` it took longer than clang -O0 and 4.0 GiB, about seven
  times clang's memory. The next section is why, and the one fix made so far.
- **No VL instruction** (`logs/evex-lengths.txt`): every EVEX instruction in `metagen`'s and `radbin`'s objects is
  512-bit at both tiers (343 and 459 at Tier 0, 198 and 267 at `--tier1`), none 128- or 256-bit.
- **The no-VL code runs** (`logs/gdb-memfun-avx512.txt`): both tier builds of `radbin --rdi` stop in `memfun.h`'s
  `MemIsEqual_avx512`, by its dispatch on this host.
- **Tests** (`logs/test-checker-parts.txt`, `logs/correctness-inventory.txt`):
  - `test-checker`'s eight parts passed: 840,525 checks.
  - `test-builtin-atomic-rmw-helpers` passed: 103,418 checks.
  - The whole correctness inventory: 162 of 171 headings passed and 2 were skipped. Seven failed here. With
    `build/predefines.h` and the staged `mold` on PATH, three of them pass, and the other four (the object writer,
    branch sizing, the assembler and streaming) fail with the same counts on the branch's base `33996a14`: this
    container's older binutils (2.42), GDB and `ld`, not the branch.

## Why `raddbg_main.c` costs so much

`raddbg_main.c` is one unity unit of 6.3 million tokens. That is nine times `sqlite3.c`'s 0.7 million, and most of it
is headers (X11, GL, FreeType) and RAD's and Zydis's tables. On `sqlite3.c` the same build is half clang -O0's time:
0.65 s at `--tier1` against clang's 1.26 s. The profiles (`perf record -e cpu-clock`: this container has no PMU, so
there are no cycles or instructions; `logs/profiles.txt`) and the drivers' stages (`--time-stages`,
`logs/time-stages-after-enum-fix.txt`) show:

- **A quadratic climb, fixed on the branch** (buster `2fd95c44`). `check_input_enum_operand` climbed an enum
  operand's operator's parents to the root, to ask whether an enumeration definition holds it. An initializer list's
  separators chain, so in Zydis's encoder and operand tables every element's climb passed every element after it:
  270 million steps for 270,000 operands, 28% of the Tier 0 compile's CPU. The definitions' brace ranges, found once,
  answer it by a binary search. `check-input` went from 2.86 s to 1.74 s, the Tier 0 compile from 4.91 s to 3.38 s,
  and the `--tier1` one from 7.48 s to 6.01 s, against clang -O0's 6.86 s (`logs/unit-compile-costs-after-enum-fix.txt`).
- **The target-feature check's columns, filled per declaration** (buster `39830af7`). The check of target features
  in code generation derived ten columns of the unit's tokens for its walks, twice, where it walks 324 bodies.
  Filling each walked body's declaration alone took check-program from 425 to 270 ms at Tier 0 and from 640 to
  465 ms at `--tier1`, and the peak by 290 to 400 MB. Both tiers' objects are byte-identical.
- **The debug stage's unread ranges** (buster `0270feea`, `logs/debug-location-ranges.txt`). Tier 1 recorded 13.0
  million location ranges, of which 12.4 million were the lowering's temporaries', which the debug stage never reads,
  held twice in 32 bytes. Leaving them out cut the `--tier1 -g` peak by about 550 MB and emit-setup from 320–450 to
  92–106 ms. The objects with `-g` of the five units and `sqlite3.c` are byte-identical at both tiers.
- **After the three** (`logs/unit-compile-costs-final.txt`, the least of 3 runs, alone):

  | unit | clang -O0 | Tier 0 | `--tier1` | tape |
  | --- | ---: | ---: | ---: | ---: |
  | `metagen_main.c` | 0.50 s, 124 MiB | 0.29 s, 185 MiB | 0.40 s, 248 MiB | 0.04 s, 46 MiB |
  | `raddbg_server_main.c` | 0.58 s, 135 MiB | 0.35 s, 208 MiB | 0.48 s, 291 MiB | 0.05 s, 48 MiB |
  | `radbin_main.c` | 1.21 s, 185 MiB | 0.54 s, 306 MiB | 0.90 s, 568 MiB | 0.07 s, 55 MiB |
  | `lnk.c` | 2.10 s, 248 MiB | 0.59 s, 357 MiB | 1.41 s, 624 MiB | 0.08 s, 57 MiB |
  | `raddbg_main.c` | 6.28 s, 584 MiB | 2.90 s, 1,888 MiB | 4.99 s, 3,184 MiB | 0.21 s, 100 MiB |

  `test-raddebugger --builds tier0,tier1,tape` passes in 23.5 s, from 31 s (`logs/test-raddebugger-final.txt`).
- **What remains is per-function and per-token cost and memory, not one fault.**
  - `check-input`'s 1.74 s is about twice `sqlite3.c`'s cost per token, and its 1.2 GB is 192 bytes per token,
    about `sqlite3.c`'s 178. A synthetic Zydis-like table scales linearly but is only 1.3 times faster than clang -O0.
  - Page faults and `memset` take a fifth to a third of the CPU at both tiers: the whole-unit columns, such as
    `check_target_feature_columns`' ten (25 MB each here), are written in full.
  - At `--tier1`, `-g` cost about 1.5 s and 1.2 GB before `0270feea`, most of it the temporaries' ranges above.
    Tier 1's precise variable locations make 7.1 MB of `.debug_loclists` and 3.3 MB of `.debug_rnglists`, of a
    25 MB object; clang -O0's is 10.4 MB and has neither (`logs/raddbg-object-sections.txt`).
  - Tier 1's lanes take 1.8 s and 1.3 GB beside that, and three of RAD's UI functions most of it
    (`logs/tier1-functions.txt`): `rd_frame`, `rd_window_frame` and `rd_view_ui` are 400 to 480 KB of code each and
    take 2.5, 2.3 and 1.1 s of the lanes' 12 s, half of it, about twice the unit's rate per byte. The slowest is the
    lanes' critical path, and each lane's arenas grow to the largest function it compiles. Their time goes to the
    SSA simplifier, the CFG's records, the allocator and the CFG's paths: no quadratic, but no cheap fix either.
  - Tier 1 still records the temporaries' ranges before the lanes drop them: their CPU, and up to 164 MB a lane
    for the largest body, remain.
  - The 2.46 million tokens of the fonts' byte arrays aren't the cost: a unit of such an array alone compiles in
    0.31 s and 276 MB, against clang's 0.86 s and 166 MB.

## Limitations

- The timings are a cloud container's under no lock, not the 9700X's.
- The harness ran with buster#3885 merged locally (it is on `main` since). CI's row still runs `--builds tape`: the
  owner found the tier builds' cost here unacceptable, so they don't join CI until it falls.
- The Xvfb window comparison of the manual check isn't part of the harness.
