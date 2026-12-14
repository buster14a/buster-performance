| route | input | entries | functions | gbase ticks an entry outside the tables | ghead / gbase | rounds |
|---|---|---|---:|---:|---:|---|
| tier1 | sqlite | 0 to 63 | 2892 | 25.99 | 0.981 | 0.915 to 1.006 |
| tier1 | sqlite | 64 to 255 | 1827 | 10.96 | 1.005 | 0.931 to 1.029 |
| tier1 | sqlite | 256 to 1023 | 539 | 7.30 | 1.011 | 0.963 to 1.017 |
| tier1 | sqlite | 1024 to 4095 | 68 | 7.18 | 0.974 | 0.967 to 1.026 |
| tier1 | sqlite | 4096 and more | 12 | 8.46 | 1.017 | 0.949 to 1.025 |
| tier1 | sqlite | all | 5338 | 10.54 | 0.999 | 0.939 to 1.018 |
| tier1 | lua | 0 to 63 | 1407 | 22.93 | 0.953 | 0.949 to 0.965 |
| tier1 | lua | 64 to 255 | 724 | 10.49 | 0.991 | 0.976 to 0.995 |
| tier1 | lua | 256 to 1023 | 56 | 7.42 | 1.013 | 1.008 to 1.019 |
| tier1 | lua | 1024 to 4095 | 2 | 12.60 | 0.980 | 0.968 to 1.007 |
| tier1 | lua | 4096 and more | 2 | 9.39 | 1.001 | 0.997 to 1.009 |
| tier1 | lua | all | 2191 | 13.00 | 0.977 | 0.972 to 0.982 |
| tier1 | musl | 0 to 63 | 4229 | 57.08 | 0.972 | 0.971 to 0.980 |
| tier1 | musl | 64 to 255 | 1099 | 11.80 | 0.993 | 0.987 to 1.014 |
| tier1 | musl | 256 to 1023 | 340 | 6.65 | 0.993 | 0.990 to 1.001 |
| tier1 | musl | 1024 to 4095 | 25 | 5.81 | 1.002 | 0.994 to 1.049 |
| tier1 | musl | all | 5693 | 17.17 | 0.982 | 0.980 to 0.991 |
| no-tape | sqlite | 0 to 63 | 1446 | 16.66 | 0.962 | 0.955 to 0.968 |
| no-tape | sqlite | 64 to 255 | 913 | 6.94 | 0.968 | 0.961 to 0.976 |
| no-tape | sqlite | 256 to 1023 | 269 | 5.25 | 0.984 | 0.982 to 0.988 |
| no-tape | sqlite | 1024 to 4095 | 34 | 5.79 | 0.993 | 0.989 to 0.993 |
| no-tape | sqlite | 4096 and more | 6 | 7.48 | 1.125 | 0.999 to 1.180 |
| no-tape | sqlite | all | 2668 | 7.29 | 0.993 | 0.981 to 0.996 |
| no-tape | lua | 0 to 63 | 704 | 18.67 | 1.011 | 0.981 to 1.021 |
| no-tape | lua | 64 to 255 | 362 | 8.59 | 0.968 | 0.959 to 0.974 |
| no-tape | lua | 256 to 1023 | 28 | 6.53 | 0.983 | 0.806 to 0.989 |
| no-tape | lua | 1024 to 4095 | 1 | 11.88 | 0.978 | 0.960 to 1.018 |
| no-tape | lua | 4096 and more | 1 | 11.56 | 1.014 | 1.006 to 1.140 |
| no-tape | lua | all | 1096 | 11.23 | 0.983 | 0.982 to 1.008 |
| no-tape | musl | 0 to 63 | 2067 | 62.59 | 1.034 | 0.952 to 1.040 |
| no-tape | musl | 64 to 255 | 518 | 12.44 | 1.009 | 0.991 to 1.036 |
| no-tape | musl | 256 to 1023 | 159 | 6.69 | 0.986 | 0.979 to 0.991 |
| no-tape | musl | 1024 to 4095 | 12 | 5.41 | 0.981 | 0.975 to 0.996 |
| no-tape | musl | all | 2756 | 18.49 | 1.021 | 0.965 to 1.030 |
