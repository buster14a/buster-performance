| Row | Basis | Containers, default | `--unchecked` | LLVM headers, default | `--unchecked` |
| --- | --- | ---: | ---: | ---: | ---: |
| Text to tape | measured | 12.9 | 12.9 | 21.7 | 21.7 |
| Files and start-up | measured | 4.7 | 4.7 | 6.5 | 6.5 |
| Index | estimate | 0 | 0.6 | 0 | 0.7 |
| Declarations | measured | 14.5 | 2.6 | 22.6 | 3.3 |
| Template definitions | measured | 7.5 | 0.6 | 10.1 | 0.2 |
| Plain bodies | measured | 0.8 | 0.1 | 5.6 | 0.1 |
| Instances copied from the template tape | measured | 1.3 | 0.6 | 3.7 | 0.3 |
| Pauses | measured | 2.0 | 1.0 | 8.8 | 0.8 |
| Fresh memory for the tables | measured | 0.6 | 0.4 | 1.1 | 0.7 |
| Arguments substituted into declarations | measured | 1.7 | 0.7 | 4.9 | 0.3 |
| Overloads chosen, conversions | estimate | 1.8 | 0.3 | 8.2 | 0.2 |
| Classes made: finding the specialization, setting up | estimate | 1.5 | 0.7 | 7.1 | 0.6 |
| Constraint checks | estimate | 5.1 | 1.0 | 0.7 | 0 |
| Constants evaluated | estimate | 0.6 | 0.3 | 2.4 | 0.3 |
| Emission | estimate | 0.7 | 0.7 | 0.1 | 0.1 |
| Object | estimate | 1.2 | 1.2 | 0.4 | 0.4 |
| **Measured rows** | | **46.1** (41 to 67) | **23.6** (19 to 31) | **84.8** (75 to 123) | **33.8** (27 to 43) |
| **Estimated rows** | | **10.9** (6 to 27) | **4.8** (3 to 11) | **19.0** (10 to 41) | **2.3** (1 to 5) |
| **Total** | | **57.0** (47 to 95) | **28.4** (22 to 42) | **103.8** (85 to 165) | **36.2** (29 to 48) |
| **Time** | | **10.4 ms** (8.6 to 17.4) | **5.2 ms** (4.0 to 7.7) | **19.0 ms** (15.5 to 30.1) | **6.6 ms** (5.2 to 8.7) |
| The plan's total | | 46.2 = 8.5 ms | 24.1 = 4.4 ms | 87.4 = 16.0 ms | 32.2 = 5.9 ms |
| Pauses, of the total | | 3.6% | 3.4% | 8.4% | 2.2% |

With a header image, only the unit's own work is left:

| Row | Basis | Containers | LLVM headers |
| --- | --- | ---: | ---: |
| Start-up | measured | 0.62 | 0.62 |
| Checking each header with statx | measured | 0.58 | 0.79 |
| Mapping the image | estimate | 0.20 | 0.20 |
| Instances copied from the template tape | measured | 0.52 | 0.04 |
| Pauses | measured | 0.81 | 0.11 |
| Arguments substituted into declarations | measured | 0.63 | 0.04 |
| Overloads chosen, conversions | estimate | 0.25 | 0.03 |
| Classes made: finding the specialization, setting up | estimate | 0.61 | 0.08 |
| Constraint checks | estimate | 0.84 | 0.00 |
| Constants evaluated | estimate | 0.22 | 0.04 |
| Emission | estimate | 0.70 | 0.10 |
| Object | estimate | 1.20 | 0.40 |
| **Total** | | **7.2 = 1.3 ms** (0.9 to 2.6) | **2.4 = 0.4 ms** (0.3 to 0.7) |
| The plan's total | | 7.2 = 1.3 ms (0.8 to 2.9) | 3.0 = 0.5 ms (0.4 to 1.0) |
