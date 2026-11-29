# Foreign object section names (#3453)

## Selecting the first plugin section in input order

GNU as put .llvm.lto at index 4 and .gnu.lto_.opts at index 5 in the mixed object. The preceding compiler named the GCC section in the default diagnostic and the LLVM section with its exact reader. A combined section mask reports the lowest matching index for either producer. The guarded differential exercised 48 section counts, fifteen name layouts and all 64 placements, including empty tables and names on protected ends. The previous reader chose the wrong section on 3,008 of 46,080 objects. The corrected reader matched the independently decoded expected section on all of them. The malformed-name fallback was reached on 30,720 inputs in this deliberately concentrated fixture. Full benchmarks are separate from these correctness checks.

[Counter samples, output comparisons, tests and measurement scripts](first-plugin-section.tar.xz)
