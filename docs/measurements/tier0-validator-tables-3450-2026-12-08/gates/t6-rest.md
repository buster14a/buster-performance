| route | input | entries | functions | gbase ticks an entry outside the tables | ghead7 / gbase | rounds |
|---|---|---|---:|---:|---:|---|
| tier1 | sqlite | 0 to 63 | 2892 | 24.84 | 0.992 | 0.949 to 1.026 |
| tier1 | sqlite | 64 to 255 | 1827 | 10.31 | 0.996 | 0.948 to 1.033 |
| tier1 | sqlite | 256 to 1023 | 539 | 6.93 | 1.021 | 0.952 to 1.067 |
| tier1 | sqlite | 1024 to 4095 | 68 | 6.88 | 1.011 | 0.976 to 1.049 |
| tier1 | sqlite | 4096 and more | 12 | 7.94 | 1.013 | 0.952 to 1.029 |
| tier1 | sqlite | all | 5338 | 9.91 | 1.008 | 0.958 to 1.035 |
| tier1 | lua | 0 to 63 | 1407 | 23.09 | 0.975 | 0.961 to 1.114 |
| tier1 | lua | 64 to 255 | 724 | 10.47 | 0.998 | 0.988 to 1.082 |
| tier1 | lua | 256 to 1023 | 56 | 7.39 | 1.000 | 0.963 to 1.058 |
| tier1 | lua | 1024 to 4095 | 2 | 12.37 | 0.988 | 0.969 to 1.015 |
| tier1 | lua | 4096 and more | 2 | 9.38 | 1.004 | 0.998 to 1.096 |
| tier1 | lua | all | 2191 | 13.01 | 0.989 | 0.978 to 1.085 |
| tier1 | musl | 0 to 63 | 4229 | 57.07 | 0.976 | 0.966 to 0.996 |
| tier1 | musl | 64 to 255 | 1099 | 11.77 | 0.988 | 0.982 to 1.006 |
| tier1 | musl | 256 to 1023 | 340 | 6.62 | 0.999 | 0.902 to 1.008 |
| tier1 | musl | 1024 to 4095 | 25 | 5.80 | 1.014 | 1.001 to 1.018 |
| tier1 | musl | all | 5693 | 17.21 | 0.983 | 0.971 to 0.999 |
| no-tape | sqlite | 0 to 63 | 1446 | 16.64 | 1.021 | 1.012 to 1.030 |
| no-tape | sqlite | 64 to 255 | 913 | 6.92 | 1.003 | 0.961 to 1.034 |
| no-tape | sqlite | 256 to 1023 | 269 | 5.24 | 1.003 | 0.994 to 1.008 |
| no-tape | sqlite | 1024 to 4095 | 34 | 5.79 | 1.001 | 0.997 to 1.005 |
| no-tape | sqlite | 4096 and more | 6 | 7.48 | 1.004 | 0.994 to 1.011 |
| no-tape | sqlite | all | 2668 | 7.27 | 1.007 | 0.996 to 1.014 |
| no-tape | lua | 0 to 63 | 704 | 18.79 | 1.004 | 0.950 to 1.022 |
| no-tape | lua | 64 to 255 | 362 | 8.57 | 0.996 | 0.932 to 1.564 |
| no-tape | lua | 256 to 1023 | 28 | 6.48 | 1.010 | 0.994 to 1.032 |
| no-tape | lua | 1024 to 4095 | 1 | 11.94 | 0.998 | 0.964 to 1.010 |
| no-tape | lua | 4096 and more | 1 | 11.60 | 0.996 | 0.984 to 1.013 |
| no-tape | lua | all | 1096 | 11.26 | 1.001 | 0.956 to 1.205 |
| no-tape | musl | 0 to 63 | 2067 | 62.45 | 0.983 | 0.975 to 0.998 |
| no-tape | musl | 64 to 255 | 518 | 12.45 | 0.986 | 0.973 to 0.993 |
| no-tape | musl | 256 to 1023 | 159 | 6.61 | 0.985 | 0.973 to 1.627 |
| no-tape | musl | 1024 to 4095 | 12 | 5.42 | 1.002 | 0.979 to 1.030 |
| no-tape | musl | all | 2756 | 18.45 | 0.985 | 0.977 to 1.072 |
