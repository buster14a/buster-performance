| Row | Shards | Longest shard (test step) | Mean | Imbalance | Row's span | Runner-minutes | Jobs' CPUs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| native-none-O3 | 4 | 492.7 s | 425.1 s | 1.16 | 767 s | 48 | 1: AMD EPYC 9V45 96-Core Processor; 2: AMD EPYC 9V74 80-Core Processor; 3: AMD EPYC 9V74 80-Core Processor; 4: INTEL(R) XEON(R) PLATINUM 8573C |
| vector-none-O3 | 4 | 350.9 s | 296.6 s | 1.18 | 662 s | 44 | 1: INTEL(R) XEON(R) PLATINUM 8573C; 2: INTEL(R) XEON(R) PLATINUM 8573C; 3: INTEL(R) XEON(R) PLATINUM 8573C; 4: Intel(R) Xeon(R) Platinum 8370C CPU @ 2.80GHz |
| vector-address-O3 | 4 | 617.9 s | 552.8 s | 1.12 | 1133 s | 73 | 1: Intel(R) Xeon(R) 6973P-C; 2: Intel(R) Xeon(R) 6973P-C; 3: Intel(R) Xeon(R) 6973P-C; 4: AMD EPYC 9V74 80-Core Processor |
| vector-thread-O3 | 4 | 874.8 s | 754.6 s | 1.16 | 1193 s | 74 | 1: AMD EPYC 9V74 80-Core Processor; 2: AMD EPYC 9V74 80-Core Processor; 3: Intel(R) Xeon(R) 6973P-C; 4: Intel(R) Xeon(R) 6973P-C |
| vector-memory-O3 | 4 | 558.1 s | 523.9 s | 1.07 | 970 s | 67 | 1: AMD EPYC 9V45 96-Core Processor; 2: AMD EPYC 9V45 96-Core Processor; 3: AMD EPYC 9V45 96-Core Processor; 4: AMD EPYC 9V45 96-Core Processor |

Runner-minutes, every job above rounded up to a minute: 306 (295.2 minutes unrounded).
