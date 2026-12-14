| route | input | entries | functions | gbase ticks an entry outside the tables | ghead3 / gbase | rounds |
|---|---|---|---:|---:|---:|---|
| tier1 | sqlite | 0 to 63 | 2892 | 25.08 | 1.011 | 0.976 to 1.013 |
| tier1 | sqlite | 64 to 255 | 1827 | 10.61 | 0.985 | 0.961 to 1.003 |
| tier1 | sqlite | 256 to 1023 | 539 | 7.13 | 1.009 | 0.955 to 1.046 |
| tier1 | sqlite | 1024 to 4095 | 68 | 6.97 | 0.995 | 0.982 to 1.044 |
| tier1 | sqlite | 4096 and more | 12 | 7.94 | 1.010 | 0.995 to 1.018 |
| tier1 | sqlite | all | 5338 | 10.11 | 1.003 | 0.975 to 1.012 |
| tier1 | lua | 0 to 63 | 1407 | 22.96 | 1.001 | 0.983 to 1.005 |
| tier1 | lua | 64 to 255 | 724 | 10.51 | 0.989 | 0.977 to 0.994 |
| tier1 | lua | 256 to 1023 | 56 | 7.45 | 1.013 | 0.992 to 1.024 |
| tier1 | lua | 1024 to 4095 | 2 | 12.22 | 1.018 | 1.011 to 1.044 |
| tier1 | lua | 4096 and more | 2 | 9.35 | 1.011 | 1.001 to 1.014 |
| tier1 | lua | all | 2191 | 13.01 | 0.998 | 0.985 to 1.001 |
| tier1 | musl | 0 to 63 | 4229 | 56.95 | 1.020 | 0.963 to 1.034 |
| tier1 | musl | 64 to 255 | 1099 | 11.78 | 1.016 | 0.996 to 1.027 |
| tier1 | musl | 256 to 1023 | 340 | 6.63 | 1.018 | 0.934 to 1.037 |
| tier1 | musl | 1024 to 4095 | 25 | 5.79 | 1.009 | 0.965 to 1.015 |
| tier1 | musl | all | 5693 | 17.20 | 1.016 | 0.982 to 1.021 |
| no-tape | sqlite | 0 to 63 | 1446 | 16.63 | 1.015 | 1.007 to 1.038 |
| no-tape | sqlite | 64 to 255 | 913 | 6.91 | 1.016 | 1.010 to 1.018 |
| no-tape | sqlite | 256 to 1023 | 269 | 5.23 | 1.004 | 0.998 to 1.040 |
| no-tape | sqlite | 1024 to 4095 | 34 | 5.77 | 0.992 | 0.882 to 0.997 |
| no-tape | sqlite | 4096 and more | 6 | 7.48 | 0.999 | 0.933 to 1.003 |
| no-tape | sqlite | all | 2668 | 7.31 | 1.003 | 0.998 to 1.017 |
| no-tape | lua | 0 to 63 | 704 | 18.79 | 1.008 | 0.998 to 1.020 |
| no-tape | lua | 64 to 255 | 362 | 8.57 | 1.003 | 1.000 to 1.459 |
| no-tape | lua | 256 to 1023 | 28 | 6.47 | 1.012 | 1.004 to 1.036 |
| no-tape | lua | 1024 to 4095 | 1 | 11.82 | 1.030 | 0.980 to 1.035 |
| no-tape | lua | 4096 and more | 1 | 11.58 | 0.999 | 0.979 to 1.015 |
| no-tape | lua | all | 1096 | 11.24 | 1.004 | 1.002 to 1.177 |
| no-tape | musl | 0 to 63 | 2067 | 62.44 | 1.021 | 1.015 to 1.084 |
| no-tape | musl | 64 to 255 | 518 | 12.49 | 1.014 | 0.845 to 1.035 |
| no-tape | musl | 256 to 1023 | 159 | 6.62 | 0.999 | 0.990 to 1.010 |
| no-tape | musl | 1024 to 4095 | 12 | 5.45 | 0.999 | 0.974 to 1.007 |
| no-tape | musl | all | 2756 | 18.47 | 1.017 | 0.968 to 1.057 |
