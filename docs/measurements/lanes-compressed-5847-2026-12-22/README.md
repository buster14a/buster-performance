# Default lanes for compressed inputs ([buster#5847](https://github.com/buster14a/buster/issues/5847)), Ryzen 7 9700X, 22 December 2026

`link-foreign` chose its default lanes from the objects' bytes as stored (one, and one more per 3 MB, at most 8), so
objects with compressed debug sections got fewer lanes for more work. This record has the lane sweep that decided the
change, the gate of [buster#5911](https://github.com/buster14a/buster/pull/5911), which counts compressed sections at
their decompressed size, and the first 9700X times of the zstd decoder.

| Build | Commit | Executable SHA-256 |
| --- | --- | --- |
| main | `c03ccb09c84aceaa3ea5f724cae41b9f562ce1c4` | `122168ff36ee5b8895c83a085a457289ab7a9d95536ea221c608b89a24449dfa` |
| first head (`gate-*`) | `208fd4ebc3f5a842abc7247edd305ec0a504adf9` | `25d82634df8cb4cf6d912d5b684e3b695458afc46685739cadf8bd8da9b0fbf3` |
| head (`final-*`, `finalz-*`) | `8b3082a4be1f36cc452260596ef65fd8bb38b34b` | `4036b37d8da368890f7378381ac846178fb675b157429c28d15d3595d456e5be` |

All are `./build.sh --config Release` with CI's Clang 23.1.4. Times are of whole processes (`posix_spawn` to `waitpid`),
unpinned, under the machine's lock, each link over its own last output on tmpfs, all arms shuffled anew every round by
`scripts/sweep.c`. Changes are medians of the ratios within a round, with 95% bootstrap intervals; `--time`'s own
milliseconds are in the tables under `results/table-*.txt`.

## Inputs

The `sqlite` (2 objects) and `self` (buster's 10 Release objects at `6929515dc`) inputs of the
[#5730 record](../inflate-threshold-5730-2026-12-21), made again by its steps since its directory on the machine was
gone. The debug sections are plain (`none`), zlib (`zl`) or zstd (`zs`), both by `llvm-objcopy` 23.1.4. The other inputs
have no compressed sections: `hello`, `cpp` (13 C++ objects, 28.6 MB, about 1,000 sections in each of 12) and `cppmid`
(8 of them). Hashes are in `results/inputs.sha256`.

| Input | Stored | At `ch_size` | Streams | Longest stream (output) | It decodes in | All decode in | Decoder |
| --- | ---: | ---: | ---: | --- | ---: | ---: | ---: |
| `sqlite`, zlib | 4,876,856 | 6,876,910 | 18 | `sqlite3.o` `.debug_loclists` (981,476) | 0.757 ms | 2.930 ms | 1,248 MB/s |
| `sqlite`, zstd | 4,965,448 | 6,876,896 | 18 | the same | 2.542 ms | 9.400 ms | 389 MB/s |
| `self`, zlib | 15,798,288 | 22,277,447 | 90 | `native.o` `.debug_loclists` (1,983,175) | 1.455 ms | 9.178 ms | 1,278 MB/s |
| `self`, zstd | 15,948,760 | 22,277,396 | 90 | the same | 4.918 ms | 27.863 ms | 421 MB/s |

Decode times are medians of 15 on CPU 2 by buster's own decoders, output bytes a second (`scripts/streams.c`). In
`sqlite` with zstd, `.debug_info` is slower than the longest stream: 2.825 ms for 981,029 bytes. zstd decodes at about a
third of zlib's speed here.

## The sweep: main, `--lanes 2` to `8` against its default

Process ms, 600 links an arm of `sqlite` and 360 of `self` (`results/table-sweep-*.txt`):

| Input | Default | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite`, none | 1.680 (3 lanes) | 1.784 | 1.710 | 1.695 | 1.666 | 1.525 | 1.581 | 1.598 |
| `sqlite`, zlib | 3.989 (2) | 4.060 | 3.242 | 2.929 | 2.882 | 2.686 | 2.728 | 2.746 |
| `sqlite`, zstd | 6.994 (2) | 7.037 | 5.276 | 4.816 | 4.791 | 4.577 | 4.626 | 4.651 |
| `self`, none | 5.089 (8) | 7.024 | 6.337 | 6.047 | 5.830 | 5.118 | 5.069 | 5.056 |
| `self`, zlib | 7.677 (6) | 14.183 | 11.256 | 9.860 | 8.963 | 7.545 | 7.347 | 7.319 |
| `self`, zstd | 10.621 (6) | 22.526 | 16.997 | 14.160 | 12.408 | 10.526 | 10.447 | 10.489 |

The issue's bar was 1%: with zlib, 3 lanes beat `sqlite`'s default by 18.9% (18.3 to 19.6) and 8 beat `self`'s by 4.8%
(3.7 to 5.6), of which 1.4% is `--lanes 6` against the default's 6 lanes, which starts its lanes differently.

## The gate: main against the head, default lanes

| Input | Lanes | Pairs | Main ms | Head ms | Change | 95% interval |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| `sqlite`, zlib | 2 → 3 | 1,200 | 3.986 | 3.118 | −21.58% | −21.85 to −21.29 |
| `sqlite`, zstd | 2 → 3 | 1,200 | 6.997 | 5.145 | −26.32% | −26.55 to −26.12 |
| `self`, zlib | 6 → 8 | 1,200 | 7.561 | 7.330 | −3.06% | −3.46 to −2.65 |
| `self`, zstd | 6 → 8 | 1,200 | 10.601 | 10.498 | −0.58% | −0.99 to −0.24 |
| `hello`, none | 1 → 1 | 12,000 | 0.525 | 0.523 | −0.13% | −0.36 to +0.04 |
| `sqlite`, none | 3 → 3 | 9,000 | 1.462 | 1.462 | −0.03% | −0.13 to +0.07 |
| `cppmid`, none | 6 → 6 | 4,500 | 2.619 | 2.620 | −0.13% | −0.37 to +0.15 |
| `cpp`, none | 8 → 8 | 4,500 | 3.354 | 3.353 | +0.26% | −0.01 to +0.44 |
| `self`, none | 8 → 8 | 4,500 | 4.775 | 4.775 | −0.11% | −0.30 to +0.07 |

No upper bound of a link without compressed sections exceeds +1%. The three sets of holds were fixed before the first.

**The first head** read the section headers of every object it opened. On `cpp` that made `--time`'s `open` stage 93 µs
against main's 61, of which the resolution got about 16 back (`results/stages1/`), and its change after 750 pairs was +0.18%
(−0.89 to +1.21), over the bar; with one more hold, 2,250 pairs, +0.59%, clearly above zero from +0.20
(`results/table-gate-*.txt`). Its other queued holds were cancelled. The head reads headers only where the stored bytes
don't already pay for the most lanes: `cpp`'s `open` is main's 61 µs again, and `cppmid`, whose headers are read, has 106
against 89 with 17 less in the resolution (`results/stages2-*.log`). The first head's `--lanes 1` row on `cpp`, which
runs none of the new code, read +0.47% (+0.03 to +1.04): differences of that size can be the executable's placement.

Every output of an input is the same bytes, whatever its compression, build and lanes (hashes at each hold's end, in
`results/*.log`): 132 files each of `sqlite` and `self`, 20 of `cpp`, 18 of `hello`, 6 of `cppmid`.

## Limits

- `llvm-objcopy` made the compressed sections of both kinds; GCC's and GNU as's streams weren't timed.
- 3 lanes aren't `sqlite`'s fastest: 6 are, by a further 13% to 17%. A decompressed byte is more work than a stored one,
  and the 3 MB a lane counts both alike.
- The shared CI runner's `Runner.Worker` was alive during some holds, at most 2.6% of a CPU by `ps`; each hold's log has
  the busiest processes and the load before and after.

## Files

`scripts/setup.sh`, `prep.sh`, `gate-prep.sh` and `final.sh` make the builds and inputs; `measure.sh`, `gate-all.sh`,
`more.sh` and `final.sh` queue the holds of `sweep.sh`, `gate.sh`, `streams.sh` and `stages.sh`. `results/*.tsv` has a line
a link: round, input variant, lanes asked (0: the default), process ns, `--time`'s ms, lanes it ran on.
