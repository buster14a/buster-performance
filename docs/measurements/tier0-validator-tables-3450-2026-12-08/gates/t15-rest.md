| route | input | entries | functions | gbase9 ticks an entry outside the tables | ghead11 / gbase9 | rounds |
|---|---|---|---:|---:|---:|---|
| tier1 | sqlite | 0 to 63 | 2892 | 23.88 | 0.979 | 0.957 to 1.019 |
| tier1 | sqlite | 64 to 255 | 1827 | 10.54 | 0.986 | 0.878 to 1.030 |
| tier1 | sqlite | 256 to 1023 | 539 | 7.34 | 1.005 | 0.859 to 1.025 |
| tier1 | sqlite | 1024 to 4095 | 68 | 7.15 | 1.035 | 0.851 to 1.053 |
| tier1 | sqlite | 4096 and more | 12 | 8.19 | 0.992 | 0.895 to 1.015 |
| tier1 | sqlite | all | 5338 | 10.00 | 0.999 | 0.890 to 1.024 |
| tier1 | lua | 0 to 63 | 1407 | 21.07 | 0.981 | 0.970 to 1.042 |
| tier1 | lua | 64 to 255 | 724 | 9.98 | 0.997 | 0.989 to 1.025 |
| tier1 | lua | 256 to 1023 | 56 | 7.20 | 1.026 | 1.013 to 1.139 |
| tier1 | lua | 1024 to 4095 | 2 | 12.27 | 1.011 | 1.006 to 1.027 |
| tier1 | lua | 4096 and more | 2 | 9.31 | 1.013 | 1.005 to 1.025 |
| tier1 | lua | all | 2191 | 12.26 | 0.994 | 0.990 to 1.032 |
| tier1 | musl | 0 to 63 | 4229 | 55.41 | 0.949 | 0.944 to 0.958 |
| tier1 | musl | 64 to 255 | 1099 | 11.55 | 0.963 | 0.958 to 0.969 |
| tier1 | musl | 256 to 1023 | 340 | 6.55 | 0.992 | 0.962 to 1.009 |
| tier1 | musl | 1024 to 4095 | 25 | 5.74 | 1.015 | 0.994 to 1.037 |
| tier1 | musl | all | 5693 | 16.76 | 0.963 | 0.957 to 0.968 |
| no-tape | sqlite | 0 to 63 | 1446 | 15.95 | 1.002 | 0.998 to 1.020 |
| no-tape | sqlite | 64 to 255 | 913 | 6.77 | 1.008 | 0.998 to 1.014 |
| no-tape | sqlite | 256 to 1023 | 269 | 5.19 | 1.008 | 1.002 to 1.011 |
| no-tape | sqlite | 1024 to 4095 | 34 | 5.75 | 1.007 | 1.002 to 1.012 |
| no-tape | sqlite | 4096 and more | 6 | 7.46 | 1.000 | 0.971 to 1.004 |
| no-tape | sqlite | all | 2668 | 7.16 | 1.006 | 1.000 to 1.012 |
| no-tape | lua | 0 to 63 | 704 | 18.08 | 0.994 | 0.974 to 0.999 |
| no-tape | lua | 64 to 255 | 362 | 8.40 | 0.995 | 0.989 to 1.005 |
| no-tape | lua | 256 to 1023 | 28 | 6.46 | 0.996 | 0.987 to 1.040 |
| no-tape | lua | 1024 to 4095 | 1 | 11.91 | 0.990 | 0.959 to 1.030 |
| no-tape | lua | 4096 and more | 1 | 11.57 | 1.005 | 0.980 to 1.032 |
| no-tape | lua | all | 1096 | 11.00 | 0.999 | 0.982 to 1.004 |
| no-tape | musl | 0 to 63 | 2067 | 63.53 | 0.942 | 0.929 to 0.953 |
| no-tape | musl | 64 to 255 | 518 | 12.56 | 0.966 | 0.963 to 0.975 |
| no-tape | musl | 256 to 1023 | 159 | 6.58 | 0.985 | 0.980 to 0.987 |
| no-tape | musl | 1024 to 4095 | 12 | 5.38 | 0.996 | 0.978 to 1.010 |
| no-tape | musl | all | 2756 | 18.68 | 0.954 | 0.949 to 0.963 |
