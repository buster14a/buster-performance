| route | input | entries | functions | gbase ticks an entry outside the tables | ghead5 / gbase | rounds |
|---|---|---|---:|---:|---:|---|
| tier1 | sqlite | 0 to 63 | 2892 | 24.95 | 0.975 | 0.963 to 1.005 |
| tier1 | sqlite | 64 to 255 | 1827 | 10.52 | 0.983 | 0.942 to 1.020 |
| tier1 | sqlite | 256 to 1023 | 539 | 7.03 | 1.002 | 0.954 to 1.069 |
| tier1 | sqlite | 1024 to 4095 | 68 | 7.00 | 1.015 | 0.964 to 1.043 |
| tier1 | sqlite | 4096 and more | 12 | 7.98 | 1.015 | 0.995 to 1.022 |
| tier1 | sqlite | all | 5338 | 10.00 | 0.991 | 0.958 to 1.022 |
| tier1 | lua | 0 to 63 | 1407 | 23.04 | 0.959 | 0.933 to 0.968 |
| tier1 | lua | 64 to 255 | 724 | 10.49 | 0.980 | 0.971 to 0.984 |
| tier1 | lua | 256 to 1023 | 56 | 7.39 | 0.998 | 0.990 to 1.007 |
| tier1 | lua | 1024 to 4095 | 2 | 12.49 | 0.987 | 0.970 to 1.002 |
| tier1 | lua | 4096 and more | 2 | 9.36 | 1.019 | 1.005 to 1.311 |
| tier1 | lua | all | 2191 | 13.01 | 0.976 | 0.969 to 1.000 |
| tier1 | musl | 0 to 63 | 4229 | 56.74 | 0.979 | 0.900 to 1.046 |
| tier1 | musl | 64 to 255 | 1099 | 11.80 | 0.982 | 0.976 to 1.044 |
| tier1 | musl | 256 to 1023 | 340 | 6.61 | 0.995 | 0.988 to 1.013 |
| tier1 | musl | 1024 to 4095 | 25 | 5.80 | 1.013 | 0.996 to 1.123 |
| tier1 | musl | all | 5693 | 17.11 | 0.983 | 0.935 to 1.026 |
| no-tape | sqlite | 0 to 63 | 1446 | 16.68 | 0.968 | 0.958 to 0.974 |
| no-tape | sqlite | 64 to 255 | 913 | 6.93 | 0.986 | 0.976 to 0.992 |
| no-tape | sqlite | 256 to 1023 | 269 | 5.23 | 0.997 | 0.962 to 1.006 |
| no-tape | sqlite | 1024 to 4095 | 34 | 5.76 | 1.001 | 0.994 to 1.007 |
| no-tape | sqlite | 4096 and more | 6 | 7.48 | 1.003 | 0.996 to 1.006 |
| no-tape | sqlite | all | 2668 | 7.29 | 0.985 | 0.980 to 0.993 |
| no-tape | lua | 0 to 63 | 704 | 18.81 | 0.979 | 0.964 to 0.986 |
| no-tape | lua | 64 to 255 | 362 | 8.57 | 0.981 | 0.967 to 0.997 |
| no-tape | lua | 256 to 1023 | 28 | 6.48 | 1.001 | 0.986 to 1.016 |
| no-tape | lua | 1024 to 4095 | 1 | 11.88 | 1.003 | 0.968 to 1.018 |
| no-tape | lua | 4096 and more | 1 | 11.56 | 1.006 | 0.991 to 1.028 |
| no-tape | lua | all | 1096 | 11.23 | 0.984 | 0.980 to 0.997 |
| no-tape | musl | 0 to 63 | 2067 | 62.35 | 0.981 | 0.978 to 1.056 |
| no-tape | musl | 64 to 255 | 518 | 12.45 | 0.981 | 0.972 to 1.004 |
| no-tape | musl | 256 to 1023 | 159 | 6.62 | 0.995 | 0.982 to 1.012 |
| no-tape | musl | 1024 to 4095 | 12 | 5.41 | 1.013 | 0.996 to 1.034 |
| no-tape | musl | all | 2756 | 18.44 | 0.985 | 0.980 to 1.027 |
