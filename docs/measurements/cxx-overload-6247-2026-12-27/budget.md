## Prototype work in the X1 budget

Million cycles, excluding the cost of completing unsupported calls. The overload row includes the work done before declining a call. Its low and high values use the extremes of the eight placement medians.

| Row | Basis | Containers, default | `--unchecked` | LLVM headers, default | `--unchecked` |
| --- | --- | ---: | ---: | ---: | ---: |
| Text to tape | measured | 10.8 | 10.8 | 19.2 | 19.2 |
| Files and start-up | measured | 4.2 | 4.2 | 5.7 | 5.7 |
| Index | measured | 0 | 1.9 | 0 | 2.6 |
| Declarations | measured | 14.5 | 2.6 | 24.1 | 3.5 |
| Template definitions | measured | 8.3 | 0.7 | 9.8 | 0.2 |
| Plain bodies | measured | 0.8 | 0.1 | 5.8 | 0.1 |
| Instances copied from the template tape | measured | 1.6 | 0.8 | 4.5 | 0.3 |
| Pauses | measured | 2.4 | 1.2 | 10.5 | 0.9 |
| Fresh memory for the tables | estimate | 0.6 | 0.4 | 1.1 | 0.7 |
| Arguments substituted into declarations | measured | 1.6 | 0.7 | 4.8 | 0.3 |
| Overload attempts | measured | 0.6 | 0.1 | 2.5 | 0.1 |
| Classes made: finding the specialization, setting up | estimate | 1.5 | 0.7 | 7.1 | 0.6 |
| Constraint checks | estimate | 5.1 | 1.0 | 0.7 | 0 |
| Constants evaluated | estimate | 0.6 | 0.3 | 2.4 | 0.3 |
| Emission | estimate | 0.7 | 0.7 | 0.1 | 0.1 |
| Object | estimate | 1.2 | 1.2 | 0.4 | 0.4 |
| **Measured rows** | | **44.8** (43 to 62) | **23.0** (22 to 28) | **86.9** (82 to 121) | **33.0** (32 to 39) |
| **Estimated rows** | | **9.7** (5 to 29) | **4.3** (2 to 12) | **11.8** (6 to 31) | **2.0** (1 to 7) |
| **Subtotal** | | **54.5** (48 to 91) | **27.3** (24 to 40) | **98.7** (88 to 153) | **35.0** (33 to 46) |
| **Time** | | **10.0 ms** (8.8 to 16.7) | **5.0 ms** (4.5 to 7.4) | **18.1 ms** (16.0 to 28.0) | **6.4 ms** (6.1 to 8.4) |
| The plan's total | | 46.2 = 8.5 ms | 24.1 = 4.4 ms | 87.4 = 16.0 ms | 32.2 = 5.9 ms |
| Pauses, of the total | | 4.5% | 4.4% | 10.6% | 2.7% |

With a header image, only the unit's own work is left:

| Row | Basis | Containers | LLVM headers |
| --- | --- | ---: | ---: |
| Start-up | measured | 0.62 | 0.62 |
| Checking each header with statx | measured | 0.58 | 0.79 |
| Mapping the image | estimate | 0.20 | 0.20 |
| Instances copied from the template tape | measured | 1.07 | 0.19 |
| Pauses | measured | 1.00 | 0.13 |
| Arguments substituted into declarations | measured | 0.59 | 0.04 |
| Overload attempts | measured | 0.08 | 0.01 |
| Classes made: finding the specialization, setting up | estimate | 0.61 | 0.08 |
| Constraint checks | estimate | 0.84 | 0.00 |
| Constants evaluated | estimate | 0.22 | 0.04 |
| Emission | estimate | 0.70 | 0.10 |
| Object | estimate | 1.20 | 0.40 |
| **Subtotal** | | **7.7 = 1.4 ms** (0.9 to 2.7) | **2.6 = 0.5 ms** (0.3 to 0.8) |
| The plan's total | | 7.2 = 1.3 ms (0.8 to 2.9) | 3.0 = 0.5 ms (0.4 to 1.0) |

Measured rates account for 85.9% of these default subtotals.

## Sensitivity to the missing work

Additional cycles per unsupported call are denoted by F. The last column solves for the largest F consistent with 500 cycles per choice. All other entries after choices are in millions of cycles.

| Unit | Mode | Choices | Prototype | Extra if F = 1,000 | Total if F = 1,000 | F at budget |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| containers | checked | 3,134.0 | 0.566 | 0.679 | 55.166 | 1,476 |
| containers | unchecked | 511.5 | 0.092 | 0.111 | 27.363 | 1,476 |
| containers | image | 429.0 | 0.077 | 0.093 | 7.801 | 1,476 |
| llvm | checked | 15,962.0 | 2.527 | 3.892 | 102.599 | 1,401 |
| llvm | unchecked | 448.5 | 0.071 | 0.109 | 35.128 | 1,401 |
| llvm | image | 60.0 | 0.009 | 0.015 | 2.604 | 1,401 |

## Averages across the five units

Each unit's median gets a weight equal to its number of traversed calls in that group.

| Group | Stage | Calls | Cycles | Instructions | Branch misses |
| --- | --- | ---: | ---: | ---: | ---: |
| mask | deduce | 30,668 | 42.66 | 117.92 | 0.664 |
| mask | convert | 30,668 | 77.05 | 201.64 | 1.424 |
| mask | rank | 30,668 | 64.81 | 187.62 | 1.119 |
| mask | all | 30,668 | 135.73 | 482.17 | 1.931 |
| multi | all | 6,706 | 249.99 | 914.02 | 3.421 |
| deduction | all | 3,214 | 280.37 | 954.30 | 3.574 |
| attempt | all | 40,340 | 163.42 | 571.59 | 2.436 |
| warm | deduce | 30,668 | 28.19 | 117.92 | 0.263 |
| warm | convert | 30,668 | 55.41 | 201.64 | 0.725 |
| warm | rank | 30,668 | 46.77 | 187.62 | 0.497 |
| warm | all | 30,668 | 105.45 | 482.17 | 0.970 |

## Per input call, including the cost of attempts

The first numeric column is measured work spread across all calls. The next two add a hypothetical cost to finish each unsupported call. The last column is the extra cost per unsupported call that would use up the budget. All units are cycles.

| Unit | Prototype | F = 1,000 | F = 1,500 | F at budget |
| --- | ---: | ---: | ---: | ---: |
| containers | 180.49 | 397.01 | 505.28 | 1,475.62 |
| regex | 157.73 | 395.98 | 515.11 | 1,436.59 |
| ranges | 147.06 | 358.73 | 464.57 | 1,667.37 |
| llvm | 158.32 | 402.17 | 524.10 | 1,401.18 |
| json | 173.79 | 461.50 | 605.35 | 1,133.83 |
| Combined | 161.94 | 408.58 | 531.90 | 1,370.67 |
