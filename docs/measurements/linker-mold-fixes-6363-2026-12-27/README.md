# buster-ld: the fixes from mold's benchmark suite, timed one by one (buster#6363)

From December 27, 2026, on the Ryzen 7 9700X, each hold under the host's lock.

Each pull request is timed against its own base with `wf_bench --linker` of buster `2d6985737`, the version that
[passed its qualification](../linker-sampling-6269-2026-12-25/README.md#13-the-fifth-qualification-everything-passes): 20 whole links and 15 relinks
through the daemon. A row passes if the upper end of its interval is at most 1.01, and undecided is no pass.

| Pull request | Head over base | Links, default lanes | Links, one lane | Relinks | Result | Report |
| --- | --- | ---: | ---: | ---: | --- | --- |
| [#6412](https://github.com/buster14a/buster/pull/6412), fixes that the suite showed | `c027263cb` over `4f7314b1d` | 0.999 | 1.000 | 1.000 | All 35 rows within 1% | [6412.md](6412.md) |
| [#6411](https://github.com/buster14a/buster/pull/6411), objects with CREL and with clang's profile | `5827fcec9` over `85c57e1a8` | 1.000 | 1.001 | 1.001 | All 35 rows within 1% | [6411.md](6411.md) |
| [#6462](https://github.com/buster14a/buster/pull/6462), lanes for links from archives | `ae4d833f5` over `5827fcec9` | 1.001 | 0.999 | 1.000 | All 35 rows within 1% | [6462.md](6462.md) |

The three numbers are geometric means of head over base. #6413, #6446 and #6545 follow in the same way.

## #6412

- **148 timings in 135 holds,** 95 minutes in all. 33 rows were decided after four, and two relinks after eight: the unwind record of `synth_o` and the string of
  its own of `synthcpp_g`.
- **Highest upper end:** 1.010 for the smallest program on one lane, 1.002 [0.994, 1.010]. All 20 links write the same file with both builds.
- **What was timed is what merges:** with `main` at `993597bed` merged in, `buster-ld` is byte for byte the same at all four places.

## #6411

- **What was timed:** `5827fcec9` is #6411's `0d1870c26` merged into `main` at `85c57e1a8`, which has #6412.
- **152 timings in 95 holds,** 102 minutes in all. 32 rows were decided after four, and three after eight: the 128 C++ objects at `-O2` on the default lanes,
  and the function's byte and the string of its own of `synthcpp_g`.
- **Highest upper end:** 1.010 for the unwind record of `synth_o`, 0.999 [0.989, 1.010]. All 20 links write the same file with both builds.
- **What was timed is what merges:** with #6414 in `main` as well, which changes tests alone, `buster-ld` is byte for byte the same at all four places.

## #6462

- **What was timed:** `ae4d833f5` is #6462's `48d38bd0e` merged into `5827fcec9`, which has #6412 and #6411.
- **148 timings in 81 holds,** 214 minutes in all, since others used the machine too. 33 rows were decided after four, and two relinks after eight: the
  function's byte and the string of its own of `synthcpp_g`.
- **Highest upper end:** 1.010 for the unwind record of `synth_o`, 1.000 [0.991, 1.010]. All 20 links write the same file with both builds.
- **What it doesn't show:** the change's own gain. No input has archives with indexes near its step of 5 MiB. That is in
  [linker-archive-lanes-6429-2026-12-25](../linker-archive-lanes-6429-2026-12-25/README.md).
- **What was timed is what merges:** with `main` at `ea4024eaa` merged in, `buster-ld` is byte for byte the same at all four places.

## Files

- `NUMBER.md`: the tool's report. `raw/NUMBER-manifest.txt` has the executables' hashes, and `raw/NUMBER-revisions.txt` the commits with their trees.
- `raw/NUMBER-samples.tar.xz`: every sample and the run's log. `ARCHIVED.tsv` says how to get them.
