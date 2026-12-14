# Foreign ELF section groups and executable array priorities

Two independent Release builds change different linker paths. Each was compared with the same baseline on an AMD Ryzen 7 9700X running Linux 6.18.50-2-lts. Times below are medians in milliseconds over ten measured runs of each build. These generated inputs exercise the cost of section count and array priority count.

| Command and input | Wall, baseline | Wall, changed | Linker phase | Phase, baseline | Phase, changed |
| --- | ---: | ---: | --- | ---: | ---: |
| Foreign static link, 1 named section | 0.348 | 0.398 | Convert | 0.021 | 0.026 |
| Foreign static link, 4,096 named sections | 99.415 | 2.859 | Convert | 98.110 | 1.472 |
| C compile and link, 2 translation units | 6.227 | 6.267 | Write | 0.159 | 0.140 |
| C compile and link, 24 translation units | 33.235 | 27.186 | Write | 7.361 | 1.213 |

The 4,096-group foreign link was 34.8× faster end to end. The one-group control took 0.050 ms longer. In the 24-unit C build the ELF write was 6.1× faster, reducing compile-and-link wall time by 18.2%. The two-unit control took 0.041 ms longer end to end.

## Inputs and checks

The foreign fixture consists of two ELF objects. Each contributes an eight-byte pointer and a relocation to each named section. The second object lists the groups in reverse order. At startup the executable checks every pair of boundary symbols, the 16-byte section span, and both relocated pointers. The 4,096-group input also linked and ran with LLD 23.1.1.

The C fixture generates 256 functions per translation unit. Each has a constructor priority and a destructor priority. Two units contribute data to a named registry. The 24-unit input has 6,144 functions and 12,288 priority entries. The program checks the constructor count, registry bounds and contents, then exits through the normal destructor path.

All 88 warmup and measured outputs compared byte for byte with their fixture's baseline and exited successfully. Each TSV includes the ELF SHA-256, monotonic wall time and internal phase times for each invocation. Pair zero is the warmup. Odd pairs run the changed build first and even pairs run the baseline first. The timer starts immediately before fork and stops after waitpid. Validation and lock acquisition are outside the timed interval. Each command ran with one linker lane pinned to logical CPU 2 under a separate benchpress exclusive lock.

## Reproduction

Build each compiler revision separately with `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release`. Save an executable from each build. The checked-in files below are the fixture generator and wall timer. The generator uses the system C compiler and GNU assembler 2.47 was used for the foreign input.

| Build | Compiler commit | Executable SHA-256 |
| --- | --- | --- |
| Baseline | `5b29d9efe983af16dbaa6730c874aca13ba6e434` | `a0603f336a551ac48fcddb0df8b62297e84b80f78a9c2a0afcc89ca1abd5f01e` |
| Foreign section index | `961c42d69c2917f292e7c03ecb18683e7476b131` | `60b562105ec85b3cfa507d84a3b719d08118748262b3dbd08d9209db337a1313` |
| Array priority partition | `b1b60ee2889c069222caa124984fb2bf705597e7` | `ecc7a52e86943daf21b486b0db79ca722bf638c420c3509fc06d093abcf8ec03` |

Generate each size in a fresh directory. Set `record` to this record's absolute directory and `compiler` to the absolute path of the build under test. Run each timed command under the customary per-run host lock.

```sh
cc -O2 "$record/gen_link_inputs.c" -o gen
cc -O2 "$record/measure.c" -o measure
./gen 4096 24                 # use ./gen 1 2 for the small controls
as group0.s -o group0.o
as group1.s -o group1.o

taskset -c 2 ./measure "$compiler" link-foreign --time --lanes=1 -static -o out-foreign group0.o group1.o
./out-foreign

taskset -c 2 ./measure "$compiler" --time-stages --lanes=1 hooks*.c -o out-priorities
./out-priorities
```

The foreign build passed `test-foreign --cross-check`, including all 183 section-bound checks. The array-priority build passed `test-executable`, `test-dynamic --cross-check` and `test-static --cross-check`. The targeted executable regression checks the original atom and its priority across a layout permutation, including unprioritized atoms, duplicate values and a partial vector.
