# String literals of `const` objects have one address (buster#7010)

[The pull request](https://github.com/buster14a/buster/pull/7052), head `abc27eb5cc` over `main` at `5314f69e88`.

## Compile times on the 9700X

Head against `main`, whole comparisons by `wf_bench --sweep` at eight placements. `sweep-cc/`, `sweep-opt/` and `sweep-cxx/` have the reports, the
manifests and the samples.

| | `buster-cc` | slowest place | `buster-opt` | slowest place |
| --- | ---: | ---: | ---: | ---: |
| sqlite3 | **1.0003** | 1.0036 | **1.0004** | 1.0034 |
| shell | **1.0002** | 1.0040 | **1.0017** | 1.0045 |
| lua33 | **1.0010** | 1.0042 | **1.0014** | 1.0054 |
| musl1336 | **1.0018** | 1.0069 | **0.9989** | 1.0041 |
| ctest220 | **1.0018** | 1.0070 | **0.9997** | 1.0020 |
| raddbg | **1.0007** | 1.0042 | **0.9985** | 1.0015 |
| radbin | **1.0014** | 1.0043 | **0.9997** | 1.0038 |
| lnk | **1.0023** | 1.0044 | **0.9998** | 1.0033 |

`buster-cxx` over the headers: **1.0004**, slowest place 1.0071.

## Run times of what `buster-opt` makes

`runtime/same-objects.txt`: the programs of the `runtime` profile compile to the same 74 objects with the drivers `buster-opt+0` of the sweep above, whose
hashes it names. So there is nothing to time.

## Scripts

- `litgen.py SEED COUNT DIR...`: functions with `const` objects that point into string literals, and `static` ones that get these pointers, with the
  `buster-cc` and `buster-opt` of each DIR against clang. `FNS` is the number of functions in a program. `main` crashes on nearly every program.
- `relocs.py N ga|gp`: a unit in which a pointer is found behind N others. `main` makes a null pointer of it for `gp` and N = 63, 127, 191 and 255, without a message.
- `decls.py N [plain]`: one declaration of N `const` pointers. The first version of the fix refused it from 181 on.
- `plant.py`: the 19 faults that were planted in the fix, one at a time, in builds with `BUSTER_WF_CHECK_TABLES`.
- `bz.h`: with `-include` it reports each count above 255 that `_bzhi_u32` and `_bzhi_u64` get, once for a line, to `/dev/shm/bz/log`. Over all corpora and samples
  four lines report one, and none of them uses the result.
