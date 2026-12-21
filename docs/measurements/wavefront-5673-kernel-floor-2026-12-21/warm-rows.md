| kernel K cycles a warm compile | lvm | shell | sqlite | radbin | lnk | raddbg |
|---|---:|---:|---:|---:|---:|---:|
| write of the object over the old one | 5 | 100 | 249 | 161 | 287 | 3,546 |
| source of 64 KiB or more mapped again: mmap | 0 | 89 | 371 | 0 | 110 | 0 |
| source mapped again: its pages faulted in | 0 | 82 | 541 | 0 | 55 | 0 |
| 2 MiB page faulted by the first read of the source, then discarded | 0 | 0 | 105 | 0 | 0 | 0 |
| faccessat | 8 | 25 | 12 | 45 | 35 | 31 |
| everything else (source open, read, close; output open, fstat, close; ticks) | 26 | 29 | -7 | 137 | 179 | 394 |
| kernel, all (counted) | 39 | 324 | 1,271 | 344 | 666 | 3,971 |
