# Four-placement instruction counts for definition hints

The allocator in [PR 3631](https://github.com/buster14a/buster/pull/3631) lets a late definition reuse the register that an earlier block chose for its value. The [original single-placement measurement](https://github.com/buster14a/buster-performance/tree/b83b7186bf91d981dba4b786b66b2b95136a5db6/docs/measurements/tier1-dispatch-latch-2553-2026-11-26/experiments/definition-v2) contains the tagged compiler source, the candidate patch and the frozen SQLite and Lua inputs. This experiment links the exact input objects with 0, 16, 32 and 48 bytes of text padding. At each placement it counts both versions of SQLite's size-five mix1 and the same five Lua scripts.

## Executed allocation instructions

| Workload | Edge register moves | Edge stores | Edge reloads | Spill stores and reloads | Call saves and restores |
| --- | ---: | ---: | ---: | ---: | ---: |
| SQLite mix1 | −869,434 | −741 | −741 | 0 | 0 |
| Five Lua scripts together | −12,742,604 | 0 | 0 | 0 | 0 |

The deltas above held at **all four placements** in 48 independent cloud Callgrind captures. In each captured program every counted instruction mapped to its executable. Every function had equal or lower spill, reload, edge-store, edge-reload, call-save and call-restore counts. The tagged cloud and uninstrumented native compiler products emitted identical object bytes for all 34 units on both sides. Separate native recompiles of the instrumented candidate's SQLite unity unit and Lua's lapi.c reproduced the cloud objects and their tag sidecars byte for byte.

The sum of all mapped program instructions fell by 979,258 to 979,314 in SQLite and by 12,742,604 in Lua. The five Lua outputs matched the frozen Clang references and each SQLite verification reproduced hash `1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739`. These are executed counts. The separate Ryzen run uses Valgrind 3.25.1 and the exact same linked images. Its four-placement capture is in progress.

## Reproduction

Use the original record's baseline `8e4d32879e17b7d9548cad54257a2f8461328366`, instrumentation and definition-v2 patches, frozen inputs, GCC-compatible user headers and Clang 23 resource headers from the Ryzen host. `compile.sh` supplies their original absolute source paths inside a local mount namespace and compares all resulting objects against the uninstrumented controls. `link.sh` creates the 16 fixed-address ELF images and disassemblies. Each image's SHA-256 appears in `images.sha256`.

The cloud capture used Debian Valgrind 3.24.0 and GNU objdump. `qualify.sh` runs each image at a stable filename, checks the workload output and joins instruction addresses to origin tags with the original record's GAP program, using image rebase zero. Extract `traces.tar.gz` and run `python3 summarize.py captures` to reproduce the total and per-function checks. `cloud-counts.tsv` contains each family at each placement. `cloud-increases.tsv` lists every observed per-function spill or save regression. The archive includes raw profiles, joined function tables, outputs, tag sidecars, placement addresses and compiler logs.
