# Foreign object section names (#3453)

## Selecting the first plugin section in input order

GNU as put .llvm.lto at index 4 and .gnu.lto_.opts at index 5 in the mixed object. The preceding compiler named the GCC section in the default diagnostic and the LLVM section with its exact reader. A combined section mask reports the lowest matching index for either producer. The guarded differential exercised 48 section counts, fifteen name layouts and all 64 placements, including empty tables and names on protected ends. The previous reader chose the wrong section on 3,008 of 46,080 objects. The corrected reader matched the independently decoded expected section on all of them. The malformed-name fallback was reached on 30,720 inputs in this deliberately concentrated fixture. Full benchmarks are separate from these correctness checks.

[Counter samples, output comparisons, tests and measurement scripts](first-plugin-section.tar.xz)

## Driver diagnostics in the complete compiler

Release revision `b8bcd929d` names the first section in both GNU-assembled objects on the default and exact paths. The baked tables reproduced. The complete foreign cross-check passed after supplying GDB 16.3, including 10,517 driver checks and 1,187 DWARF checks. The GCC corpus with ld.lld passed all 110 checks. The initial run without GDB had thirty debugger failures. Both logs are included.

[Counter samples, output comparisons, tests and measurement scripts](compiler-first-plugin.tar.xz)

## Complete one-lane and eight-lane foreign links

The ordinary link inputs contained 33 Lua objects, two SQLite objects and six musl objects. All 41 had terminated section-name tables, and none needed an LTO plugin. Together they contained 848 section headers. With one lane and eight lanes, the exact main compiler and revision `b8bcd929d` wrote byte-identical executables and linker streams in all six comparisons. Each executable also reproduced the external reference program’s output. Measurements on the 9700X run separately.

[Counter samples, output comparisons, tests and measurement scripts](six-checked-links.tar.xz)

## Native section-name correctness and timing across 720 inputs

Three 9700X guard sweeps each checked 46,080 objects. The diagnostic correction recovered the earliest matching plugin on all 3,008 objects where the previous default reader chose a later section. The two broader candidate readers handled all 30,720 former section-name fallbacks in each sweep. Both were slower than the exact reader in all 720 per-size comparisons. The diagnostic-only row compares the change in #3731 with the preceding default reader. Each ratio is the median of three paired seeds.

| Change and reference | At parity or faster | Median cycle ratio | Largest cycle ratio |
| --- | ---: | ---: | ---: |
| Column gathers | 0/720 | 7.63496 | 9.94840 |
| Header rows | 0/720 | 7.83975 | 10.38995 |
| Diagnostic correction vs previous | 360/720 | 1.00002 | 1.10273 |

[Counter samples, output comparisons, tests and measurement scripts](native-section-name-layouts.tar.xz)
