# buster-ld --incremental's slack in link-order runs (buster#5843)

- **Date:** 2026-12-22. **Host:** Ryzen 7 9700X (`benchpress`), every run inside `exclusive.sh`.
- **main:** `c03ccb09c84aceaa3ea5f724cae41b9f562ce1c4`. **head:** its branch `claude/clever-albattani-401y5k` before main was
  merged into it (the change alone).
- **Binaries:** Release `buster-ld` and `buster-ldc`, `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0`, built in a cloud
  container with CI's Clang 23.1.4 (SHA-256 in `SHA256SUMS.txt`). `buster-ldc` is the same file in both arms.

## Inputs

The ten inputs of `link-foreign-4610-2026-12-10`, made again from their generators (`scripts/prep.sh`; that record's own
directory is gone from the host), by the host's Clang 23.1.1. So the times don't compare with that record's: SQLite is
3.53.2 rather than 3.50.4, and `buster_self` is the 10 objects of main's own Release link, which was 45 then.

## Daemon rows

`scripts/bench-daemon.py` is #4610's script with this directory's paths, without bald and without `llvm-dwarfdump`
inside the hold, and with two rows more: a link the daemon hasn't kept is seeded, one object grows by 16 bytes
(`mutate_obj.py --grow 16`), then shrinks back, 7 times after a warm-up. #4610's own `edit1_grow` alternates between
the two sizes in one link, so on main its first relink left the grown size as the slot and every later run patched:
that row reads the same with and without slack. Medians; `scripts/grow.py` prints this from `results/`.

**Default lanes**, ms

| Input | first growth: main | head | shrink back: main | head | alternating (#4610's row): main | head | equal size: main | head |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| hello_pie | 0.297 | 0.060 | 0.064 | 0.053 | 0.057 | 0.060 | 0.053 | 0.053 |
| hello_static | 1.686 | 0.078 | 0.091 | 0.072 | 0.066 | 0.062 | 0.060 | 0.056 |
| sqlite_o | 1.003 | 0.132 | 0.123 | 0.108 | 0.097 | 0.097 | 0.088 | 0.083 |
| sqlite_g | 1.442 | 0.203 | 0.221 | 0.123 | 0.117 | 0.110 | 0.101 | 0.099 |
| raddbg | 4.598 | 1.149 | 0.902 | 0.693 | 0.555 | 0.571 | 0.543 | 0.503 |
| synth_o | 25.843 | 0.554 | 0.564 | 0.440 | 0.188 | 0.189 | 0.181 | 0.192 |
| synth_g | 35.177 | 0.612 | 0.559 | 0.403 | 0.221 | 0.191 | 0.189 | 0.183 |
| buster_self | 7.973 | 0.995 | 0.902 | 0.467 | 0.265 | 0.337 | 0.236 | 0.201 |
| synthcpp_o | 22.824 | 0.470 | 0.453 | 0.287 | 0.167 | 0.169 | 0.139 | 0.139 |
| synthcpp_g | 63.449 | 1.018 | 1.039 | 0.443 | 0.441 | 0.336 | 0.263 | 0.244 |

**One lane, CPU 2**, ms

| Input | first growth: main | head | shrink back: main | head | alternating (#4610's row): main | head | equal size: main | head |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| hello_pie | 0.340 | 0.082 | 0.085 | 0.077 | 0.079 | 0.086 | 0.081 | 0.076 |
| hello_static | 1.623 | 0.117 | 0.117 | 0.124 | 0.102 | 0.104 | 0.085 | 0.086 |
| sqlite_o | 1.078 | 0.255 | 0.141 | 0.170 | 0.147 | 0.135 | 0.124 | 0.125 |
| sqlite_g | 2.379 | 0.301 | 0.316 | 0.274 | 0.153 | 0.195 | 0.143 | 0.142 |
| raddbg | 4.844 | 1.887 | 1.728 | 1.290 | 1.187 | 1.184 | 1.207 | 1.186 |
| synth_o | 59.659 | 0.675 | 0.709 | 0.387 | 0.345 | 0.343 | 0.331 | 0.333 |
| synth_g | 80.207 | 0.760 | 0.962 | 0.403 | 0.357 | 0.354 | 0.353 | 0.343 |
| buster_self | 9.561 | 1.376 | 1.365 | 1.034 | 0.619 | 0.844 | 0.597 | 0.436 |
| synthcpp_o | 41.401 | 0.743 | 0.703 | 0.371 | 0.255 | 0.259 | 0.229 | 0.235 |
| synthcpp_g | 135.319 | 1.559 | 1.478 | 1.029 | 0.858 | 0.886 | 0.817 | 0.809 |

`buster_self`'s alternating row read slower on head in that hold (0.337 against 0.265 ms). Four fresh daemons an arm in
alternating order (`results/self-repeat`, `logs/self-repeat.log`) give head 0.23-0.30 ms and main 0.31-0.42 on default
lanes, 0.82-0.94 and 0.87-0.91 on one: it was the one daemon's.

## Plain links

`linkbench` with both arms interleaved, warm output, one output path; eight configurations a round (four an arm); the
ratio is of the arms' means in a round, the row its median with a bootstrap's 95% interval (`scripts/ab.py`).

**One link of each arm, four copies of each file:**

| Input, mode | rounds | main ms | head ms | head/main | 95% interval |
| --- | ---: | ---: | ---: | ---: | --- |
| buster_self.1t | 200 | 6.712 | 6.725 | 1.0020 | +0.14% to +0.29% |
| buster_self.mt | 300 | 4.737 | 4.711 | 0.9971 | -0.97% to +0.34% |
| hello_pie.1t | 300 | 0.319 | 0.321 | 1.0068 | +0.51% to +0.82% |
| hello_pie.mt | 300 | 0.811 | 0.808 | 0.9946 | -1.68% to +0.61% |
| hello_static.1t | 300 | 1.497 | 1.502 | 1.0018 | +0.12% to +0.35% |
| hello_static.mt | 300 | 2.150 | 2.152 | 0.9983 | -0.95% to +0.66% |
| raddbg.1t | 200 | 2.395 | 2.399 | 1.0020 | +0.04% to +0.40% |
| raddbg.mt | 200 | 2.048 | 2.049 | 0.9974 | -1.17% to +0.63% |
| sqlite_g.1t | 200 | 1.401 | 1.404 | 1.0023 | -0.08% to +0.54% |
| sqlite_g.mt | 200 | 1.493 | 1.495 | 1.0019 | -1.04% to +1.15% |
| sqlite_o.1t | 200 | 0.857 | 0.858 | 1.0032 | -0.36% to +0.71% |
| sqlite_o.mt | 200 | 1.490 | 1.492 | 0.9926 | -1.41% to +0.02% |
| synth_g.1t | 40 | 89.977 | 90.266 | 1.0037 | +0.26% to +0.55% |
| synth_g.mt | 360 | 33.961 | 34.323 | 1.0108 | +0.52% to +1.63% |
| synth_o.1t | 50 | 62.865 | 63.203 | 1.0039 | +0.12% to +0.62% |
| synth_o.mt | 480 | 24.453 | 24.767 | 1.0163 | +0.68% to +2.05% |
| synthcpp_g.1t | 24 | 172.781 | 172.533 | 0.9990 | -0.17% to -0.04% |
| synthcpp_g.mt | 220 | 66.308 | 66.397 | 0.9995 | -0.47% to +0.52% |
| synthcpp_o.1t | 60 | 43.655 | 43.360 | 0.9932 | -0.94% to -0.47% |
| synthcpp_o.mt | 480 | 21.998 | 22.003 | 0.9996 | -0.61% to +0.54% |

The gate is an upper bound of +1%. The two 512-object inputs fail it on default lanes with this one link of each, the
same way in every copy and hold. The change moved every function after `foreign_driver_link` by 16 or 48 bytes modulo
64, so both arms were linked again behind `tools/wavefront/wf_pad.c` at 0, 16, 32 and 48 bytes.

**Four placements of each arm:**

| Input, mode | rounds | main ms | head ms | head/main | 95% interval |
| --- | ---: | ---: | ---: | ---: | --- |
| pad_hello_pie.1t | 300 | 0.354 | 0.354 | 1.0001 | -0.14% to +0.11% |
| pad_sqlite_g.mt | 1000 | 1.510 | 1.512 | 0.9980 | -0.77% to +0.37% |
| pad_synth_g.1t | 50 | 90.148 | 90.117 | 0.9996 | -0.25% to +0.12% |
| pad_synth_g.mt | 1120 | 33.992 | 34.041 | 1.0021 | -0.05% to +0.62% |
| pad_synth_o.1t | 50 | 62.839 | 62.917 | 0.9999 | -0.11% to +0.20% |
| pad_synth_o.mt | 400 | 24.416 | 24.400 | 0.9960 | -1.03% to +0.32% |

The first two holds of the padded `synth_g` had an upper bound of +1.05%, and `sqlite_g`'s single link one of +1.16%;
the rounds after them were fixed before they ran, and are pooled.

`results/perf-stat.txt`: user instructions on one lane, `perf stat -r 5`: hello +0.075% (1.04 thousand), 512 C objects
+0.005% (37 thousand of 673 million), with `-g` +0.005%.

## Files

`scripts/queue*.sh` are the holds in order. `logs/*.before` and `*.after` have the load and the busiest processes.
