| route | input | entries | functions | gbase ticks an entry outside the tables | ghead4 / gbase | rounds |
|---|---|---|---:|---:|---:|---|
| tier1 | sqlite | 0 to 63 | 2892 | 25.60 | 0.967 | 0.917 to 1.019 |
| tier1 | sqlite | 64 to 255 | 1827 | 10.69 | 1.001 | 0.923 to 1.054 |
| tier1 | sqlite | 256 to 1023 | 539 | 7.37 | 1.021 | 0.923 to 1.062 |
| tier1 | sqlite | 1024 to 4095 | 68 | 7.47 | 1.027 | 0.931 to 1.052 |
| tier1 | sqlite | 4096 and more | 12 | 8.20 | 1.016 | 0.971 to 1.060 |
| tier1 | sqlite | all | 5338 | 10.32 | 1.004 | 0.934 to 1.044 |
| tier1 | lua | 0 to 63 | 1407 | 22.99 | 0.947 | 0.919 to 0.974 |
| tier1 | lua | 64 to 255 | 724 | 10.48 | 0.971 | 0.959 to 1.031 |
| tier1 | lua | 256 to 1023 | 56 | 7.37 | 0.998 | 0.870 to 1.136 |
| tier1 | lua | 1024 to 4095 | 2 | 12.33 | 1.019 | 0.999 to 1.023 |
| tier1 | lua | 4096 and more | 2 | 9.35 | 1.010 | 0.989 to 1.113 |
| tier1 | lua | all | 2191 | 13.01 | 0.971 | 0.951 to 0.996 |
| tier1 | musl | 0 to 63 | 4229 | 56.82 | 0.995 | 0.984 to 1.006 |
| tier1 | musl | 64 to 255 | 1099 | 11.80 | 0.994 | 0.929 to 1.017 |
| tier1 | musl | 256 to 1023 | 340 | 6.61 | 1.016 | 1.002 to 1.029 |
| tier1 | musl | 1024 to 4095 | 25 | 5.82 | 1.011 | 0.973 to 1.024 |
| tier1 | musl | all | 5693 | 17.16 | 0.996 | 0.979 to 1.009 |
| no-tape | sqlite | 0 to 63 | 1446 | 16.75 | 0.954 | 0.948 to 0.964 |
| no-tape | sqlite | 64 to 255 | 913 | 6.94 | 0.982 | 0.968 to 0.999 |
| no-tape | sqlite | 256 to 1023 | 269 | 5.23 | 0.994 | 0.984 to 0.999 |
| no-tape | sqlite | 1024 to 4095 | 34 | 5.80 | 0.990 | 0.981 to 0.995 |
| no-tape | sqlite | 4096 and more | 6 | 7.48 | 1.001 | 0.986 to 1.007 |
| no-tape | sqlite | all | 2668 | 7.29 | 0.981 | 0.974 to 0.986 |
| no-tape | lua | 0 to 63 | 704 | 18.79 | 0.973 | 0.930 to 1.016 |
| no-tape | lua | 64 to 255 | 362 | 8.58 | 0.981 | 0.958 to 0.984 |
| no-tape | lua | 256 to 1023 | 28 | 6.45 | 1.009 | 0.966 to 1.024 |
| no-tape | lua | 1024 to 4095 | 1 | 11.97 | 1.002 | 0.985 to 1.015 |
| no-tape | lua | 4096 and more | 1 | 11.55 | 1.005 | 0.910 to 1.029 |
| no-tape | lua | all | 1096 | 11.25 | 0.984 | 0.944 to 0.996 |
| no-tape | musl | 0 to 63 | 2067 | 62.33 | 1.022 | 1.000 to 1.035 |
| no-tape | musl | 64 to 255 | 518 | 12.45 | 1.013 | 1.003 to 1.034 |
| no-tape | musl | 256 to 1023 | 159 | 6.63 | 1.006 | 0.726 to 1.019 |
| no-tape | musl | 1024 to 4095 | 12 | 5.42 | 1.012 | 0.997 to 1.016 |
| no-tape | musl | all | 2756 | 18.45 | 1.017 | 0.970 to 1.027 |
