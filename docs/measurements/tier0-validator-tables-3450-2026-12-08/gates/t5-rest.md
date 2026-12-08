| route | input | entries | functions | gbase ticks an entry outside the tables | ghead6 / gbase | rounds |
|---|---|---|---:|---:|---:|---|
| tier1 | sqlite | 0 to 63 | 2892 | 24.88 | 1.001 | 0.961 to 1.040 |
| tier1 | sqlite | 64 to 255 | 1827 | 10.58 | 0.996 | 0.930 to 1.044 |
| tier1 | sqlite | 256 to 1023 | 539 | 7.26 | 1.011 | 0.959 to 1.081 |
| tier1 | sqlite | 1024 to 4095 | 68 | 6.96 | 1.020 | 0.969 to 1.054 |
| tier1 | sqlite | 4096 and more | 12 | 7.99 | 1.007 | 0.995 to 1.030 |
| tier1 | sqlite | all | 5338 | 10.13 | 1.005 | 0.955 to 1.043 |
| tier1 | lua | 0 to 63 | 1407 | 22.89 | 0.977 | 0.970 to 0.997 |
| tier1 | lua | 64 to 255 | 724 | 10.45 | 0.989 | 0.982 to 0.996 |
| tier1 | lua | 256 to 1023 | 56 | 7.37 | 1.013 | 1.001 to 1.036 |
| tier1 | lua | 1024 to 4095 | 2 | 12.27 | 0.995 | 0.975 to 1.017 |
| tier1 | lua | 4096 and more | 2 | 9.35 | 1.004 | 0.983 to 1.009 |
| tier1 | lua | all | 2191 | 12.97 | 0.989 | 0.981 to 0.993 |
| tier1 | musl | 0 to 63 | 4229 | 57.12 | 0.993 | 0.989 to 1.007 |
| tier1 | musl | 64 to 255 | 1099 | 11.78 | 0.993 | 0.885 to 0.998 |
| tier1 | musl | 256 to 1023 | 340 | 6.62 | 1.010 | 0.990 to 1.018 |
| tier1 | musl | 1024 to 4095 | 25 | 5.79 | 1.011 | 1.001 to 1.040 |
| tier1 | musl | all | 5693 | 17.19 | 0.995 | 0.965 to 1.007 |
| no-tape | sqlite | 0 to 63 | 1446 | 16.67 | 0.958 | 0.947 to 0.964 |
| no-tape | sqlite | 64 to 255 | 913 | 6.96 | 0.984 | 0.972 to 1.007 |
| no-tape | sqlite | 256 to 1023 | 269 | 5.24 | 0.995 | 0.956 to 1.031 |
| no-tape | sqlite | 1024 to 4095 | 34 | 5.79 | 0.991 | 0.989 to 1.026 |
| no-tape | sqlite | 4096 and more | 6 | 7.47 | 1.000 | 0.996 to 1.008 |
| no-tape | sqlite | all | 2668 | 7.30 | 0.985 | 0.973 to 0.990 |
| no-tape | lua | 0 to 63 | 704 | 18.80 | 0.974 | 0.932 to 0.979 |
| no-tape | lua | 64 to 255 | 362 | 8.57 | 0.976 | 0.972 to 0.979 |
| no-tape | lua | 256 to 1023 | 28 | 6.48 | 1.003 | 0.987 to 1.026 |
| no-tape | lua | 1024 to 4095 | 1 | 11.94 | 1.005 | 0.956 to 1.042 |
| no-tape | lua | 4096 and more | 1 | 11.56 | 0.988 | 0.971 to 1.025 |
| no-tape | lua | all | 1096 | 11.25 | 0.980 | 0.960 to 0.986 |
| no-tape | musl | 0 to 63 | 2067 | 62.32 | 0.992 | 0.955 to 1.001 |
| no-tape | musl | 64 to 255 | 518 | 12.46 | 0.999 | 0.985 to 1.003 |
| no-tape | musl | 256 to 1023 | 159 | 6.62 | 1.000 | 0.978 to 1.006 |
| no-tape | musl | 1024 to 4095 | 12 | 5.43 | 0.998 | 0.983 to 1.015 |
| no-tape | musl | all | 2756 | 18.42 | 0.996 | 0.970 to 0.998 |
