| a warm compile | hello | lvm | shell | sqlite | radbin | lnk | raddbg |
|---|---:|---:|---:|---:|---:|---:|---:|
| source bytes (m: mapped) | 60 | 59,115 | 1,182,638 m | 9,507,037 m | 2,597 | 324,871 m | 44,272 |
| object bytes | 1,264 | 66,544 | 581,704 | 1,428,240 | 1,052,024 | 1,590,192 | 7,569,608 |
| system calls today | 7 | 9 | 13 | 15 | 18 | 21 | 18 |
| page faults today | -0 | 0 | 35 | 147 | 0 | 21 | 4 |
| user K cycles today | 396 | 6,483 | 15,084 | 44,488 | 42,559 | 54,941 | 149,475 |
| kernel K cycles today | 6.5 | 38.6 | 323.8 | 1,270.8 | 343.6 | 666.2 | 3,971.4 |
| kernel K cycles at the floor, the source changed | 5.8 | 5.8 | 119.4 | 918.4 | 5.8 | 37.3 | 5.8 |
| kernel K cycles at the floor, one small header changed | 5.8 | 5.8 | 5.8 | 5.8 | 5.8 | 5.8 | 5.8 |
| without inotify: fstatat of every file, K cycles more | 26.7 | 111.4 | 145.3 | 140.8 | 455.5 | 493.8 | 681.8 |
| as a server: one request and reply, K cycles more | 15.5 | 15.5 | 15.5 | 15.5 | 15.5 | 15.5 | 15.5 |
| with a spawned client a request, K cycles more | 137 | 137 | 137 | 137 | 137 | 137 | 137 |

copy into a kept mapping / write() over the file, 4 MiB: 0.48; inotify read 393; open+fstat+read+close 3501; file page mapped 393; fstatat 891; kept mapping + utimensat, kernel 1025
