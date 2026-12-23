| Row | Basis | Containers, default | `--unchecked` | LLVM headers, default | `--unchecked` |
| --- | --- | ---: | ---: | ---: | ---: |
| Text to tape | measured | 12.9 | 12.9 | 21.7 | 21.7 |
| Files and start-up | measured | 4.7 | 4.7 | 6.5 | 6.5 |
| Index | estimate | 0 | 0.6 | 0 | 0.7 |
| Declarations | measured | 14.5 | 2.6 | 24.1 | 3.5 |
| Template definitions | measured | 8.3 | 0.7 | 9.8 | 0.2 |
| Plain bodies | measured | 0.8 | 0.1 | 5.8 | 0.1 |
| Instances copied from the template tape | measured | 1.6 | 0.8 | 4.5 | 0.3 |
| Pauses | measured | 2.4 | 1.2 | 10.5 | 0.9 |
| Fresh memory for the tables | estimate | 0.6 | 0.4 | 1.1 | 0.7 |
| Arguments substituted into declarations | measured | 1.6 | 0.7 | 4.8 | 0.3 |
| Overloads chosen, conversions | estimate | 1.6 | 0.3 | 8.0 | 0.2 |
| Classes made: finding the specialization, setting up | estimate | 1.5 | 0.7 | 7.1 | 0.6 |
| Constraint checks | estimate | 5.1 | 1.0 | 0.7 | 0 |
| Constants evaluated | estimate | 0.6 | 0.3 | 2.4 | 0.3 |
| Emission | estimate | 0.7 | 0.7 | 0.1 | 0.1 |
| Object | estimate | 1.2 | 1.2 | 0.4 | 0.4 |
| **Measured rows** | | **46.9** (42 to 64) | **23.6** (19 to 29) | **87.6** (77 to 122) | **33.6** (27 to 39) |
| **Estimated rows** | | **11.3** (6 to 33) | **5.1** (3 to 14) | **19.8** (11 to 47) | **3.0** (2 to 9) |
| **Total** | | **58.1** (48 to 97) | **28.8** (22 to 43) | **107.4** (88 to 170) | **36.5** (29 to 48) |
| **Time** | | **10.6 ms** (8.8 to 17.7) | **5.3 ms** (4.1 to 7.9) | **19.7 ms** (16.0 to 31.1) | **6.7 ms** (5.3 to 8.8) |
| The plan's total | | 46.2 = 8.5 ms | 24.1 = 4.4 ms | 87.4 = 16.0 ms | 32.2 = 5.9 ms |
| Pauses, of the total | | 4.2% | 4.1% | 9.7% | 2.6% |

With a header image, only the unit's own work is left:

| Row | Basis | Containers | LLVM headers |
| --- | --- | ---: | ---: |
| Start-up | measured | 0.62 | 0.62 |
| Checking each header with statx | measured | 0.58 | 0.79 |
| Mapping the image | estimate | 0.20 | 0.20 |
| Instances copied from the template tape | measured | 1.07 | 0.19 |
| Pauses | measured | 1.00 | 0.13 |
| Arguments substituted into declarations | measured | 0.59 | 0.04 |
| Overloads chosen, conversions | estimate | 0.21 | 0.03 |
| Classes made: finding the specialization, setting up | estimate | 0.61 | 0.08 |
| Constraint checks | estimate | 0.84 | 0.00 |
| Constants evaluated | estimate | 0.22 | 0.04 |
| Emission | estimate | 0.70 | 0.10 |
| Object | estimate | 1.20 | 0.40 |
| **Total** | | **7.8 = 1.4 ms** (1.0 to 2.7) | **2.6 = 0.5 ms** (0.3 to 0.8) |
| The plan's total | | 7.2 = 1.3 ms (0.8 to 2.9) | 3.0 = 0.5 ms (0.4 to 1.0) |
